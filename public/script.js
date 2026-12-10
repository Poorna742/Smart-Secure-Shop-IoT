
import { initializeApp } from "https://www.gstatic.com/firebasejs/13.3.0/firebase-app.js";

import {
    getDatabase,
    ref,
    onValue,
    get
} from "https://www.gstatic.com/firebasejs/13.3.0/firebase-database.js";

import {
    getAuth,
    signInWithEmailAndPassword,
    signOut,
    onAuthStateChanged
} from "https://www.gstatic.com/firebasejs/13.3.0/firebase-auth.js";


// ==========================================
// FIREBASE CONFIGURATION
// ==========================================

const firebaseConfig = {
    apiKey: "YOUR_API_KEY",
    authDomain: "YOUR_AUTH_DOMAIN",
    databaseURL: "YOUR_DATABASE_U_R_L",
    projectId: "YOUR_PROJECT_ID",
    storageBucket: "YOUR_STORAGE_BUCKET",
    messagingSenderId: "YOUR_MESSAGING_SENDER_ID",
    appId: "YOUR_APP_ID",
    measurementId: "YOUR_MEASUREMENT_ID"
};


// Initialize Firebase
const app = initializeApp(firebaseConfig);
const database = getDatabase(app);
const auth = getAuth(app);


// ==========================================
// HTML ELEMENTS
// ==========================================

const loginScreen = document.getElementById("loginScreen");
const loginForm = document.getElementById("loginForm");
const loginButton = document.getElementById("loginButton");
const loginMessage = document.getElementById("loginMessage");

const dashboard = document.getElementById("dashboard");
const logoutButton = document.getElementById("logoutButton");
const loggedInUser = document.getElementById("loggedInUser");

const connectionStatus = document.getElementById("connectionStatus");
const lastUpdated = document.getElementById("lastUpdated");

const temperatureElement = document.getElementById("temperature");
const humidityElement = document.getElementById("humidity");
const gasElement = document.getElementById("gasLevel");
const flameElement = document.getElementById("flameStatus");

const historyDate = document.getElementById("historyDate");
const loadHistoryButton = document.getElementById("loadHistory");
const historyTable = document.getElementById("historyTable");
const historyMessage = document.getElementById("historyMessage");


// ==========================================
// DATE FUNCTIONS
// ==========================================

function getLocalDateString(date) {
    const year = date.getFullYear();
    const month = String(date.getMonth() + 1).padStart(2, "0");
    const day = String(date.getDate()).padStart(2, "0");

    return `${year}-${month}-${day}`;
}

historyDate.value = getLocalDateString(new Date());


function formatTimestamp(timestamp) {
    const date = new Date(Number(timestamp) * 1000);

    if (Number.isNaN(date.getTime())) {
        return "Invalid date";
    }

    return date.toLocaleString();
}


// ==========================================
// STATUS FUNCTIONS
// ==========================================

function setConnectionStatus(message, statusClass) {
    connectionStatus.textContent = message;
    connectionStatus.className = `status ${statusClass}`;
}


// ==========================================
// HISTORY TABLE FUNCTIONS
// ==========================================

function createCell(value) {
    const cell = document.createElement("td");
    cell.textContent = String(value);
    return cell;
}


function showTableMessage(message) {
    historyTable.replaceChildren();

    const row = document.createElement("tr");
    const cell = document.createElement("td");

    cell.colSpan = 5;
    cell.textContent = message;

    row.appendChild(cell);
    historyTable.appendChild(row);
}


// ==========================================
// LOGIN SYSTEM
// ==========================================

loginForm.addEventListener("submit", async (event) => {

    event.preventDefault();

    const email = document.getElementById("email").value.trim();
    const password = document.getElementById("password").value;

    loginButton.disabled = true;
    loginButton.textContent = "Logging in...";
    loginMessage.textContent = "";

    try {

        await signInWithEmailAndPassword(
            auth,
            email,
            password
        );

        loginForm.reset();

    } catch (error) {

        console.error("Login error:", error);

        const messages = {
            "auth/invalid-credential": "Incorrect email or password.",
            "auth/invalid-email": "Please enter a valid email address.",
            "auth/user-disabled": "This account has been disabled.",
            "auth/too-many-requests": "Too many attempts. Please try again later.",
            "auth/network-request-failed": "Check your internet connection."
        };

        loginMessage.textContent =
            messages[error.code] || "Login failed. Please try again.";

    } finally {

        loginButton.disabled = false;
        loginButton.textContent = "Login";
    }
});


// ==========================================
// LOGOUT SYSTEM
// ==========================================

logoutButton.addEventListener("click", async () => {

    logoutButton.disabled = true;

    try {

        await signOut(auth);

    } catch (error) {

        console.error("Logout error:", error);
        alert("Unable to logout. Please try again.");

    } finally {

        logoutButton.disabled = false;
    }
});


// ==========================================
// LIVE SENSOR MONITORING
// ==========================================

let stopLatestListener = null;


function startLiveReadings() {

    const latestReference = ref(
        database,
        "SmartSecureShop/latest"
    );

    stopLatestListener = onValue(

        latestReference,

        (snapshot) => {

            if (!snapshot.exists()) {

                setConnectionStatus(
                    "Connected - Waiting for latest data",
                    "connecting"
                );

                lastUpdated.textContent =
                    "No latest sensor reading found.";

                return;
            }

            const data = snapshot.val();

            temperatureElement.textContent =
                data.temperature ?? "--";

            humidityElement.textContent =
                data.humidity ?? "--";

            gasElement.textContent =
                data.gasLevel ?? "--";


            // Flame status

            if (data.flameDetected === true) {

                flameElement.textContent = "FLAME DETECTED";
                flameElement.className = "danger";

            } else if (data.flameDetected === false) {

                flameElement.textContent = "No Flame";
                flameElement.className = "safe";

            } else {

                flameElement.textContent = "--";
                flameElement.className = "";
            }


            setConnectionStatus(
                "Firebase Connected",
                "connected"
            );


            if (data.timestamp) {

                lastUpdated.textContent =
                    `Last sensor update: ${formatTimestamp(data.timestamp)}`;

            } else {

                lastUpdated.textContent =
                    "Latest sensor data received.";
            }
        },


        (error) => {

            console.error("Live data error:", error);

            setConnectionStatus(
                "Connection Error - Check Database Rules",
                "error"
            );

            lastUpdated.textContent = error.message;
        }
    );
}


// ==========================================
// HISTORICAL SENSOR READINGS
// ==========================================

async function loadHistoricalReadings() {

    const selectedDate = historyDate.value;

    if (!selectedDate) {

        alert("Please select a date.");
        return;
    }

    loadHistoryButton.disabled = true;
    loadHistoryButton.textContent = "Loading...";

    historyMessage.textContent = "";

    showTableMessage("Loading sensor readings...");


    try {

        const readingsReference = ref(
            database,
            "SmartSecureShop/readings"
        );

        const snapshot = await get(readingsReference);


        if (!snapshot.exists()) {

            showTableMessage("No historical readings found.");
            historyMessage.textContent = "No data available.";

            return;
        }


        const readings = [];

        snapshot.forEach((childSnapshot) => {

            const reading = childSnapshot.val();

            if (
                !reading ||
                reading.timestamp === undefined ||
                reading.timestamp === null
            ) {
                return;
            }

            const timestamp = Number(reading.timestamp);

            if (!Number.isFinite(timestamp)) {
                return;
            }

            const readingDate = new Date(timestamp * 1000);

            if (getLocalDateString(readingDate) === selectedDate) {

                readings.push({
                    ...reading,
                    timestamp
                });
            }
        });


        // Sort from newest to oldest

        readings.sort(
              (a, b) => b.timestamp - a.timestamp
        );


        if (readings.length === 0) {

            showTableMessage(
                "No readings found for this date."
            );

            historyMessage.textContent = "0 readings found.";

            return;
        }


        historyTable.replaceChildren();


        readings.forEach((reading) => {

            const row = document.createElement("tr");


            // Date and time

            row.appendChild(
                createCell(
                    formatTimestamp(reading.timestamp)
                )
            );


            // Temperature

            row.appendChild(
                createCell(
                    reading.temperature !== undefined
                        ? `${reading.temperature} °C`
                        : "--"
                )
            );


            // Humidity

            row.appendChild(
                createCell(
                    reading.humidity !== undefined
                        ? `${reading.humidity} %`
                        : "--"
                )
            );


            // Gas level

            row.appendChild(
                createCell(
                    reading.gasLevel ?? "--"
                )
            );


            // Flame status

            row.appendChild(
                createCell(
                    reading.flameDetected === true
                        ? "Flame Detected"
                        : reading.flameDetected === false
                            ? "No Flame"
                            : "Unknown"
                )
            );


            historyTable.appendChild(row);
        });


        historyMessage.textContent =
            `${readings.length} historical reading(s) found for ${selectedDate}.`;


    } catch (error) {

        console.error("History loading error:", error);

        showTableMessage(
            "Unable to load readings. Check your internet connection and Firebase Database Rules."
        );

        historyMessage.textContent = error.message;


    } finally {

        loadHistoryButton.disabled = false;
        loadHistoryButton.textContent = "Load History";
    }
}


// History button event

loadHistoryButton.addEventListener(
    "click",
    loadHistoricalReadings
);


// ==========================================
// FIREBASE AUTHENTICATION STATE
// ==========================================

onAuthStateChanged(auth, (user) => {

    if (user) {

        // User logged in

        loginScreen.hidden = true;
        dashboard.hidden = false;

        loggedInUser.textContent =
            `Logged in as: ${user.email}`;


        // Start live monitoring only once

        if (!stopLatestListener) {
            startLiveReadings();
        }


        // Load today's history

        loadHistoricalReadings();


    } else {

        // User logged out

        if (stopLatestListener) {

            stopLatestListener();
            stopLatestListener = null;
        }


        loginScreen.hidden = false;
        dashboard.hidden = true;

        loggedInUser.textContent = "";


        setConnectionStatus(
            "Please login to access dashboard",
            "connecting"
        );


        // Clear previous login message

        loginMessage.textContent = "";
    }
});
