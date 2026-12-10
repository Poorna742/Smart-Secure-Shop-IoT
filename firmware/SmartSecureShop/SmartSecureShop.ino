#include "secrets.h"  // Copy secrets.example.h to secrets.h before compiling.
#define BLYNK_PRINT Serial

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <DHT.h>
#include <WiFiClientSecure.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>











const char* notifyURL =
  "https://app.notify.lk/api/v1/send";





const char* telegramURL =
  "https://api.telegram.org/bot";










String firebaseIdToken = "";
String firebaseRefreshToken = "";

unsigned long firebaseTokenExpiresAt = 0;



const unsigned long SENSOR_INTERVAL = 2000UL;

const unsigned long FIREBASE_SAVE_INTERVAL =
  60000UL;

const unsigned long FIREBASE_CLEANUP_INTERVAL =
  21600000UL;  // 6 hours

const unsigned long WIFI_RECONNECT_INTERVAL =
  10000UL;

const unsigned long BLYNK_RECONNECT_INTERVAL =
  5000UL;

const unsigned long FLAME_STABLE_TIME =
  1000UL;

const unsigned long ALERT_RETRY_INTERVAL =
  60000UL;



#define DHTPIN D4
#define DHTTYPE DHT11

#define MQ2_PIN A0
#define FLAME_PIN D5

DHT dht(DHTPIN, DHTTYPE);

// ============================================================
// 4. GLOBAL VARIABLES
// ============================================================

unsigned long lastSensorUpdate = 0;
unsigned long lastFirebaseSave = 0;
unsigned long lastFirebaseCleanup = 0;

unsigned long lastWiFiAttempt = 0;
unsigned long lastBlynkAttempt = 0;

unsigned long lastSMSAttempt = 0;
unsigned long lastTelegramAttempt = 0;

unsigned long flameCandidateTime = 0;

bool flameDetected = false;
bool candidateFlameState = false;
bool flameInitialized = false;
bool previousFlameState = false;

bool blynkFlameEventPending = false;

bool smsAttemptedForCurrentFire = false;
bool telegramAttemptedForCurrentFire = false;

// ============================================================
// 5. FUNCTION DECLARATIONS
// ============================================================

String urlEncode(const String& value);

bool getCurrentUnixTime(time_t &nowTime);

bool firebaseSignIn();
bool firebaseRefreshIdToken();
bool ensureFirebaseAuth();

String firebaseDatabaseURL(const String& path);

bool saveFirebaseReading(
  float temperature,
  float humidity,
  int gasValue,
  bool flameState
);

void deleteFirebaseRecordsOlderThanFiveDays(
  uint32_t currentUnixTime
);

bool sendSMS();
bool sendTelegramMessage();

void updateFlameSensor();
void handleBlynkEvent();
void handleSMSAlert();
void handleTelegramAlert();
void handleFlameAlert();

void connectWiFi();

// ============================================================
// 6. URL ENCODING
// ============================================================

String urlEncode(const String& value) {

  String encoded = "";

  const char hex[] = "0123456789ABCDEF";

  for (unsigned int i = 0; i < value.length(); i++) {

    unsigned char c =
      (unsigned char)value.charAt(i);

    if (isalnum(c) || c == '-' || c == '_' ||
        c == '.' || c == '~') {

      encoded += (char)c;

    } else if (c == ' ') {

      encoded += '+';

    } else {

      encoded += '%';
      encoded += hex[(c >> 4) & 0x0F];
      encoded += hex[c & 0x0F];
    }
  }

  return encoded;
}

// ============================================================
// 7. TIME SYNCHRONIZATION
// ============================================================

bool getCurrentUnixTime(time_t &nowTime) {

  nowTime = time(nullptr);

  return nowTime > 1700000000;
}

// ============================================================
// 8. FIREBASE SIGN IN
// ============================================================

bool firebaseSignIn() {

  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;
  https.setTimeout(15000);

  String url =
    "https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=" +
    String(FIREBASE_API_KEY);

  if (!https.begin(client, url)) {
    Serial.println("Firebase sign-in connection failed");
    return false;
  }

  https.addHeader(
    "Content-Type",
    "application/json"
  );

  JsonDocument requestDoc;

  requestDoc["email"] = FIREBASE_DEVICE_EMAIL;
  requestDoc["password"] = FIREBASE_DEVICE_PASSWORD;
  requestDoc["returnSecureToken"] = true;

  String requestBody;
  serializeJson(requestDoc, requestBody);

  int code = https.POST(requestBody);

  String response = https.getString();

  https.end();

  if (code < 200 || code >= 300) {

    Serial.print("Firebase sign-in failed: ");
    Serial.println(code);

    Serial.println(response);

    return false;
  }

  JsonDocument responseDoc;

  DeserializationError error =
    deserializeJson(responseDoc, response);

  if (error) {

    Serial.println("Firebase authentication JSON error");

    return false;
  }

  firebaseIdToken =
    responseDoc["idToken"].as<String>();

  firebaseRefreshToken =
    responseDoc["refreshToken"].as<String>();

  unsigned long expiresIn =
    String(responseDoc["expiresIn"] | "3600").toInt();

  if (firebaseIdToken.length() == 0 ||
      firebaseRefreshToken.length() == 0) {

    Serial.println("Firebase token missing");

    return false;
  }

  if (expiresIn > 300) {
    expiresIn -= 300;
  }

  firebaseTokenExpiresAt =
    millis() + expiresIn * 1000UL;

  Serial.println("Firebase device login successful!");

  return true;
}

// ============================================================
// 9. REFRESH FIREBASE TOKEN
// ============================================================

bool firebaseRefreshIdToken() {

  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  if (firebaseRefreshToken.length() == 0) {
    return firebaseSignIn();
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;
  https.setTimeout(15000);

  String url =
    "https://securetoken.googleapis.com/v1/token?key=" +
    String(FIREBASE_API_KEY);

  if (!https.begin(client, url)) {
    Serial.println("Firebase refresh connection failed");
    return false;
  }

  https.addHeader(
    "Content-Type",
    "application/x-www-form-urlencoded"
  );

  String body =
    "grant_type=refresh_token&refresh_token=" +
    urlEncode(firebaseRefreshToken);

  int code = https.POST(body);

  String response = https.getString();

  https.end();

  if (code < 200 || code >= 300) {

    Serial.print("Firebase token refresh failed: ");
    Serial.println(code);

    Serial.println(response);

    firebaseIdToken = "";
    firebaseRefreshToken = "";

    return firebaseSignIn();
  }

  JsonDocument responseDoc;

  DeserializationError error =
    deserializeJson(responseDoc, response);

  if (error) {

    Serial.println("Token refresh JSON error");

    return false;
  }

  firebaseIdToken =
    responseDoc["id_token"].as<String>();

  firebaseRefreshToken =
    responseDoc["refresh_token"].as<String>();

  unsigned long expiresIn =
    String(responseDoc["expires_in"] | "3600").toInt();

  if (firebaseIdToken.length() == 0) {
    return false;
  }

  if (expiresIn > 300) {
    expiresIn -= 300;
  }

  firebaseTokenExpiresAt =
    millis() + expiresIn * 1000UL;

  Serial.println("Firebase token refreshed!");

  return true;
}

// ============================================================
// 10. CHECK FIREBASE AUTHENTICATION
// ============================================================

bool ensureFirebaseAuth() {

  if (firebaseIdToken.length() == 0) {
    return firebaseSignIn();
  }

  if ((long)(millis() - firebaseTokenExpiresAt) >= 0) {
    return firebaseRefreshIdToken();
  }

  return true;
}

// ============================================================
// 11. FIREBASE DATABASE URL
// ============================================================

String firebaseDatabaseURL(const String& path) {

  return String(FIREBASE_URL) +
         path +
         ".json?auth=" +
         urlEncode(firebaseIdToken);
}

// ============================================================
// 12. SAVE FIREBASE SENSOR DATA
// ============================================================

bool saveFirebaseReading(
  float temperature,
  float humidity,
  int gasValue,
  bool flameState
) {

  if (WiFi.status() != WL_CONNECTED) {

    Serial.println("Firebase skipped: WiFi disconnected");

    return false;
  }

  if (!ensureFirebaseAuth()) {

    Serial.println("Firebase authentication unavailable");

    return false;
  }

  time_t nowTime;

  if (!getCurrentUnixTime(nowTime)) {

    Serial.println("Waiting for NTP time");

    return false;
  }

  JsonDocument doc;

  if (isnan(temperature)) {
    doc["temperature"] = nullptr;
  } else {
    doc["temperature"] = temperature;
  }

  if (isnan(humidity)) {
    doc["humidity"] = nullptr;
  } else {
    doc["humidity"] = humidity;
  }

  doc["gasLevel"] = gasValue;
  doc["flameDetected"] = flameState;
  doc["timestamp"] = (uint32_t)nowTime;

  String jsonData;
  serializeJson(doc, jsonData);

  Serial.println();
  Serial.println("Uploading Firebase sensor data...");

  // Use one secure client for both database requests.
  // This reduces repeated TLS client allocation.

  WiFiClientSecure firebaseClient;
  firebaseClient.setInsecure();

  // ---------------- SAVE HISTORY ----------------

  HTTPClient historyHttp;
  historyHttp.setTimeout(15000);

  String historyUrl =
    firebaseDatabaseURL("/SmartSecureShop/readings");

  if (!historyHttp.begin(firebaseClient, historyUrl)) {

    Serial.println("Firebase history connection failed");

    return false;
  }

  historyHttp.addHeader(
    "Content-Type",
    "application/json"
  );

  int historyCode =
    historyHttp.POST(jsonData);

  String historyResponse =
    historyHttp.getString();

  historyHttp.end();

  Serial.print("Firebase history HTTP: ");
  Serial.println(historyCode);

  if (historyCode < 200 || historyCode >= 300) {

    Serial.println("Firebase history save FAILED!");

    Serial.println(historyResponse);

    return false;
  }

  Serial.println("Historical reading saved!");

  yield();

  // ---------------- UPDATE LATEST ----------------

  HTTPClient latestHttp;
  latestHttp.setTimeout(15000);

  String latestUrl =
    firebaseDatabaseURL("/SmartSecureShop/latest");

  if (!latestHttp.begin(firebaseClient, latestUrl)) {

    Serial.println("Firebase latest connection failed");

  } else {

    latestHttp.addHeader(
      "Content-Type",
      "application/json"
    );

    int latestCode =
      latestHttp.PUT(jsonData);

    String latestResponse =
      latestHttp.getString();

    Serial.print("Firebase latest HTTP: ");
    Serial.println(latestCode);

    if (latestCode >= 200 && latestCode < 300) {

      Serial.println("Latest reading updated!");

    } else {

      Serial.println("Latest update FAILED!");

      Serial.println(
        HTTPClient::errorToString(latestCode)
      );

      Serial.println(latestResponse);
    }

    latestHttp.end();
  }

  yield();

  // ---------------- CLEANUP ----------------

  if (lastFirebaseCleanup == 0 ||
      millis() - lastFirebaseCleanup >=
      FIREBASE_CLEANUP_INTERVAL) {

    lastFirebaseCleanup = millis();

    deleteFirebaseRecordsOlderThanFiveDays(
      (uint32_t)nowTime
    );
  }

  return true;
}

// ============================================================
// 13. DELETE RECORDS OLDER THAN FIVE DAYS
// ============================================================

void deleteFirebaseRecordsOlderThanFiveDays(
  uint32_t currentUnixTime
) {

  if (WiFi.status() != WL_CONNECTED) {

    Serial.println("Cleanup skipped: WiFi disconnected");

    return;
  }

  if (!ensureFirebaseAuth()) {

    Serial.println("Cleanup skipped: authentication failed");

    return;
  }

  const uint32_t fiveDaysSeconds =
    5UL * 24UL * 60UL * 60UL;

  uint32_t cutoffTime =
    currentUnixTime - fiveDaysSeconds;

  WiFiClientSecure queryClient;
  queryClient.setInsecure();

  HTTPClient queryHttp;
  queryHttp.setTimeout(15000);

  String queryUrl =
    String(FIREBASE_URL) +
    "/SmartSecureShop/readings.json" +
    "?orderBy=%22timestamp%22" +
    "&endAt=" + String(cutoffTime) +
    "&auth=" + urlEncode(firebaseIdToken);

  if (!queryHttp.begin(queryClient, queryUrl)) {

    Serial.println("Cleanup query connection failed");

    return;
  }

  int queryCode = queryHttp.GET();

  String response = queryHttp.getString();

  queryHttp.end();

  if (queryCode != 200) {

    Serial.print("Cleanup query failed: ");
    Serial.println(queryCode);

    Serial.println(response);

    return;
  }

  JsonDocument oldRecords;

  DeserializationError error =
    deserializeJson(oldRecords, response);

  if (error) {

    Serial.println("Cleanup JSON error");

    return;
  }

  if (!oldRecords.is<JsonObject>()) {

    Serial.println("No old records found");

    return;
  }

  int deletedCount = 0;

  for (JsonPair record :
       oldRecords.as<JsonObject>()) {

    String recordKey =
      record.key().c_str();

    WiFiClientSecure deleteClient;
    deleteClient.setInsecure();

    HTTPClient deleteHttp;
    deleteHttp.setTimeout(10000);

    String deleteUrl =
      String(FIREBASE_URL) +
      "/SmartSecureShop/readings/" +
      recordKey +
      ".json?auth=" +
      urlEncode(firebaseIdToken);

    if (deleteHttp.begin(deleteClient, deleteUrl)) {

      int deleteCode =
        deleteHttp.sendRequest("DELETE");

      if (deleteCode >= 200 &&
          deleteCode < 300) {

        deletedCount++;

      } else {

        Serial.print("Delete failed: ");
        Serial.println(recordKey);

        Serial.print("HTTP: ");
        Serial.println(deleteCode);
      }

      deleteHttp.end();
    }

    yield();
  }

  Serial.print("Old records deleted: ");
  Serial.println(deletedCount);
}

// ============================================================
// 14. SEND NOTIFY.LK SMS
// ============================================================

bool sendSMS() {

  if (WiFi.status() != WL_CONNECTED) {

    Serial.println("SMS failed: WiFi disconnected");

    return false;
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;
  https.setTimeout(10000);

  if (!https.begin(client, notifyURL)) {

    Serial.println("SMS HTTPS connection failed");

    return false;
  }

  https.addHeader(
    "Content-Type",
    "application/x-www-form-urlencoded"
  );

  String message =
    "WARNING! Fire detected at Smart Secure Shop. "
    "Please check immediately!";

  String postData =
    "user_id=" + urlEncode(String(notifyUserID)) +
    "&api_key=" + urlEncode(String(notifyAPIKey)) +
    "&sender_id=" + urlEncode(String(senderID)) +
    "&to=" + urlEncode(String(phoneNumber)) +
    "&message=" + urlEncode(message);

  Serial.println("Sending Notify.lk SMS...");

  int httpCode = https.POST(postData);

  String response = https.getString();

  Serial.print("Notify.lk HTTP: ");
  Serial.println(httpCode);

  Serial.println(response);

  https.end();

  if (httpCode >= 200 && httpCode < 300) {

    Serial.println("SMS request accepted!");

    return true;
  }

  Serial.println("SMS request failed!");

  return false;
}

// ============================================================
// 15. SEND TELEGRAM MESSAGE
// ============================================================

bool sendTelegramMessage() {

  if (WiFi.status() != WL_CONNECTED) {

    Serial.println("Telegram failed: WiFi disconnected");

    return false;
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;
  https.setTimeout(10000);

  String url =
    String(telegramURL) +
    String(telegramBotToken) +
    "/sendMessage";

  if (!https.begin(client, url)) {

    Serial.println("Telegram connection failed");

    return false;
  }

  https.addHeader(
    "Content-Type",
    "application/x-www-form-urlencoded"
  );

  String message =
    "WARNING! FIRE DETECTED!\n"
    "Location: Smart Secure Shop\n"
    "Please check immediately!";

  String postData =
    "chat_id=" + urlEncode(String(telegramChatID)) +
    "&text=" + urlEncode(message);

  Serial.println("Sending Telegram alert...");

  int httpCode = https.POST(postData);

  String response = https.getString();

  Serial.print("Telegram HTTP: ");
  Serial.println(httpCode);

  Serial.println(response);

  https.end();

  if (httpCode == 200 &&
      response.indexOf("\"ok\":true") >= 0) {

    Serial.println("Telegram message sent!");

    return true;
  }

  Serial.println("Telegram message failed!");

  return false;
}

// ============================================================
// 16. UPDATE FLAME SENSOR
// ============================================================

void updateFlameSensor() {

  // LOW = Flame detected
  // HIGH = No flame

  bool rawFlame =
    (digitalRead(FLAME_PIN) == LOW);

  if (!flameInitialized) {

    candidateFlameState = rawFlame;

    flameCandidateTime = millis();

    flameInitialized = true;
  }

  if (rawFlame != candidateFlameState) {

    candidateFlameState = rawFlame;

    flameCandidateTime = millis();
  }

  if (millis() - flameCandidateTime >=
      FLAME_STABLE_TIME) {

    flameDetected = candidateFlameState;
  }
}

// ============================================================
// 17. HANDLE BLYNK FLAME EVENT
// ============================================================

void handleBlynkEvent() {

  if (flameDetected && blynkFlameEventPending) {

    if (Blynk.connected()) {

      Serial.println("Sending Blynk Flame Alert...");

      Blynk.logEvent(
        "flame_alert",
        "WARNING! Flame detected in Smart Secure Shop!"
      );

      blynkFlameEventPending = false;

      Serial.println("Blynk Flame Event Submitted!");

    } else {

      Serial.println("Waiting for Blynk connection...");
    }
  }
}

// ============================================================
// 18. HANDLE SMS ALERT
// ============================================================

void handleSMSAlert() {

  if (!flameDetected) {
    return;
  }

  if (!smsAttemptedForCurrentFire ||
      millis() - lastSMSAttempt >=
      ALERT_RETRY_INTERVAL) {

    lastSMSAttempt = millis();

    smsAttemptedForCurrentFire = true;

    if (sendSMS()) {

      Serial.println("SMS alert accepted!");

    } else {

      Serial.println("SMS failed - will retry");
    }
  }
}

// ============================================================
// 19. HANDLE TELEGRAM ALERT
// ============================================================

void handleTelegramAlert() {

  if (!flameDetected) {
    return;
  }

  if (!telegramAttemptedForCurrentFire ||
      millis() - lastTelegramAttempt >=
      ALERT_RETRY_INTERVAL) {

    lastTelegramAttempt = millis();

    telegramAttemptedForCurrentFire = true;

    if (sendTelegramMessage()) {

      Serial.println("Telegram alert successful!");

    } else {

      Serial.println("Telegram failed - will retry");
    }
  }
}

// ============================================================
// 20. HANDLE ALL FLAME ALERTS
// ============================================================

void handleFlameAlert() {

  if (flameDetected && !previousFlameState) {

    Serial.println();
    Serial.println("==============================");
    Serial.println("FIRE ALERT STARTED!");
    Serial.println("==============================");

    blynkFlameEventPending = true;

    smsAttemptedForCurrentFire = false;
    telegramAttemptedForCurrentFire = false;

    lastSMSAttempt = 0;
    lastTelegramAttempt = 0;
  }

  handleBlynkEvent();

  handleSMSAlert();

  handleTelegramAlert();

  if (!flameDetected && previousFlameState) {

    Serial.println();
    Serial.println("FIRE CONDITION CLEARED");

    blynkFlameEventPending = false;

    smsAttemptedForCurrentFire = false;
    telegramAttemptedForCurrentFire = false;

    lastSMSAttempt = 0;
    lastTelegramAttempt = 0;
  }

  previousFlameState = flameDetected;
}

// ============================================================
// 21. CONNECT TO WIFI
// ============================================================

void connectWiFi() {

  WiFi.mode(WIFI_STA);

  WiFi.begin(ssid, pass);

  Serial.print("Connecting to WiFi");

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - startTime < 20000UL) {

    delay(500);

    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println("WiFi Connected!");

    Serial.print("IP Address: ");

    Serial.println(WiFi.localIP());

  } else {

    Serial.println("WiFi connection pending...");
  }
}

// ============================================================
// 22. SETUP
// ============================================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  dht.begin();

  pinMode(FLAME_PIN, INPUT);

  Serial.println();

  Serial.println("==============================");
  Serial.println("   SMART SECURE SHOP SYSTEM");
  Serial.println("==============================");

  // Connect WiFi

  connectWiFi();

  // Synchronize time

  configTime(
    0,
    0,
    "pool.ntp.org",
    "time.nist.gov"
  );

  Serial.print("Synchronizing time");

  time_t startupTime = time(nullptr);

  unsigned long timeWaitStart = millis();

  while (startupTime < 1700000000 &&
         millis() - timeWaitStart < 10000UL) {

    delay(250);

    yield();

    startupTime = time(nullptr);

    Serial.print(".");
  }

  Serial.println();

  if (startupTime >= 1700000000) {

    Serial.println("NTP time synchronized.");

  } else {

    Serial.println("NTP time not ready.");
  }

  // Firebase authentication

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println("Connecting to Firebase...");

    if (firebaseSignIn()) {

      Serial.println("Firebase authenticated!");

    } else {

      Serial.println("Firebase authentication failed!");
    }
  }

  // Blynk connection

  Blynk.config(BLYNK_AUTH_TOKEN);

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println("Connecting to Blynk...");

    if (Blynk.connect(10000)) {

      Serial.println("BLYNK CONNECTED SUCCESSFULLY!");

    } else {

      Serial.println("BLYNK CONNECTION FAILED!");
    }
  }

  Serial.println("System Initialized!");
}

// ============================================================
// 23. MAIN LOOP
// ============================================================

void loop() {

  // ---------------- WIFI RECONNECTION ----------------

  if (WiFi.status() != WL_CONNECTED) {

    if (millis() - lastWiFiAttempt >=
        WIFI_RECONNECT_INTERVAL) {

      lastWiFiAttempt = millis();

      Serial.println("Reconnecting to WiFi...");

      WiFi.disconnect();

      WiFi.begin(ssid, pass);
    }
  }

  // ---------------- BLYNK RECONNECTION ----------------

  if (WiFi.status() == WL_CONNECTED) {

    if (!Blynk.connected()) {

      if (millis() - lastBlynkAttempt >=
          BLYNK_RECONNECT_INTERVAL) {

        lastBlynkAttempt = millis();

        Serial.println("Reconnecting to Blynk...");

        Blynk.connect(1000);
      }
    }

    if (Blynk.connected()) {

      Blynk.run();
    }
  }

  // ---------------- FLAME SENSOR ----------------

  updateFlameSensor();

  // ---------------- ALERTS ----------------

  handleFlameAlert();

  // ---------------- SENSOR READINGS ----------------

  if (millis() - lastSensorUpdate >=
      SENSOR_INTERVAL) {

    lastSensorUpdate = millis();

    float temperature = dht.readTemperature();

    float humidity = dht.readHumidity();

    int gasValue = analogRead(MQ2_PIN);

    Serial.println();

    Serial.println("------ SENSOR READINGS ------");

    // Temperature

    if (!isnan(temperature)) {

      Serial.print("Temperature: ");

      Serial.print(temperature);

      Serial.println(" C");

      if (Blynk.connected()) {

        Blynk.virtualWrite(V0, temperature);
      }

    } else {

      Serial.println("Temperature Sensor Error");
    }

    // Humidity

    if (!isnan(humidity)) {

      Serial.print("Humidity: ");

      Serial.print(humidity);

      Serial.println(" %");

      if (Blynk.connected()) {

        Blynk.virtualWrite(V1, humidity);
      }

    } else {

      Serial.println("Humidity Sensor Error");
    }

    // MQ-2 gas level

    Serial.print("MQ-2 Gas Level: ");

    Serial.println(gasValue);

    if (Blynk.connected()) {

      Blynk.virtualWrite(V2, gasValue);
    }

    // Flame status

    Serial.print("Flame Status: ");

    if (flameDetected) {

      Serial.println("FLAME DETECTED!");

    } else {

      Serial.println("NO FLAME");
    }

    if (Blynk.connected()) {

      Blynk.virtualWrite(
        V3,
        flameDetected ? 1 : 0
      );
    }

    // ---------------- FIREBASE SAVE ----------------

    if (millis() - lastFirebaseSave >=
        FIREBASE_SAVE_INTERVAL) {

      lastFirebaseSave = millis();

      saveFirebaseReading(
        temperature,
        humidity,
        gasValue,
        flameDetected
      );
    }

    // ---------------- CONNECTION STATUS ----------------

    Serial.print("WiFi Status: ");

    Serial.println(
      WiFi.status() == WL_CONNECTED
        ? "CONNECTED"
        : "DISCONNECTED"
    );

    Serial.print("Blynk Status: ");

    Serial.println(
      Blynk.connected()
        ? "CONNECTED"
        : "DISCONNECTED"
    );

    Serial.print("Firebase Auth: ");

    Serial.println(
      firebaseIdToken.length() > 0
        ? "TOKEN AVAILABLE"
        : "NOT AUTHENTICATED"
    );

    Serial.println("-----------------------------");
  }

  yield();
}