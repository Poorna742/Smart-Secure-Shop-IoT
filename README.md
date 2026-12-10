# 🛡️ Smart Secure Shop

## IoT-Based Environmental Monitoring and Fire Alert System

A final year project developed for the BEng (Hons) in Computer Networking and Cloud Security degree programme at London Metropolitan University.

**Project status:** Completed – December 2026

## 📌 Project Overview

Smart Secure Shop integrates IoT hardware, wireless networking, cloud computing, web development and authentication mechanisms to support shop safety through remote environmental monitoring and automated fire alerts.

![Actual Smart Secure Shop hardware prototype](screenshots/hardware-prototype.jpg)

## 🌡️ Key Features

- Temperature and humidity monitoring
- Raw analog gas and smoke monitoring
- Automatic infrared flame detection
- Sensor readings scheduled every 2 seconds
- Cloud data upload attempts every 60 seconds when connected
- Web-based and Blynk mobile monitoring dashboards
- Date-based historical data filtering, with newest readings first
- Five-day historical data cleanup mechanism
- NTP-based timestamps
- Wi-Fi and Blynk reconnection logic
- Firebase user and device authentication
- Multi-channel flame alert notifications

## 🏗️ System Architecture

The ESP8266 processes sensor readings and communicates with Firebase, Blynk and external notification services over Wi-Fi. Firebase stores current and historical data for the web dashboard, while Blynk provides mobile monitoring and push/email alerts. Telegram and Notify.lk provide additional notification channels.

![System architecture](docs/system-architecture.png)

## 🔧 Hardware Components

| Component | Function | Connection |
|---|---|---|
| NodeMCU ESP8266 | Processing and Wi-Fi communication | Main controller |
| DHT11 | Temperature and humidity monitoring | D4 |
| MQ-2 | Gas and smoke monitoring (raw analog readings) | A0 |
| Infrared Flame Sensor | Flame detection | D5 (active LOW) |
| Breadboard | Hardware integration | — |
| Jumper Wires | Component connections | — |

![Hardware components](screenshots/hardware-components.jpg)

### 3D Prototype Visualization

AI-generated conceptual visualization based on the physical shop prototype, not a photograph of the completed hardware.

![3D prototype visualization](screenshots/prototype-visualization.jpg)

## 💻 Technologies Used

| Category | Technologies |
|---|---|
| Embedded development | ESP8266, C/C++, Arduino IDE |
| Web development | HTML5, CSS3, JavaScript, Visual Studio Code |
| Cloud services | Firebase Realtime Database, Authentication, Hosting |
| Mobile IoT | Blynk IoT |
| Notifications | Blynk push and email, Telegram Bot API, Notify.lk SMS API |
| Networking | Wi-Fi, HTTPS, REST APIs, NTP |

## 💻 Web Monitoring Dashboard

The custom web dashboard was developed using HTML5, CSS3 and JavaScript and deployed through Firebase Hosting. It displays the latest stored temperature, humidity, gas readings and flame status, together with date-based historical records sorted newest first. Users sign in using Firebase Authentication.

![Web dashboard and historical records](screenshots/web-dashboard.jpg)

## 📱 Blynk Mobile Dashboard

The mobile dashboard displays temperature, humidity, gas readings and flame status using Blynk virtual pins V0, V1, V2 and V3 respectively.

<img src="screenshots/blynk-dashboard.png" width="300" alt="Blynk mobile dashboard">

## ☁️ Cloud Computing and Data Management

### Firebase Realtime Database

The firmware uses Firebase REST requests to append historical readings and update the latest reading. NTP provides Unix timestamps. A cleanup routine is designed to remove records older than five days; successful cleanup depends on connectivity, database permissions and the required timestamp index.

| Database path | Purpose |
|---|---|
| `SmartSecureShop/latest` | Most recently stored sensor reading |
| `SmartSecureShop/readings` | Historical sensor records |

![Firebase Realtime Database](screenshots/firebase-database.png)

### Firebase Authentication

Email/password sign-in is used for the dashboard. The ESP8266 obtains Firebase ID and refresh tokens using a configured device account. Database access must also be restricted through appropriate Firebase Database Rules.

![Firebase Authentication configuration](screenshots/firebase-authentication.png)

## 🔔 Multi-Channel Fire Alert Notification System

When the flame sensor reports a stable detected state for one second, the firmware initiates alerts. The four notification channels reduce reliance on any single service, but all require working internet connectivity. The screenshots below document received alerts during prototype testing, not guaranteed delivery under all conditions.

### 1. Blynk Push Notification

<img src="screenshots/blynk-alert.png" width="450" alt="Received Blynk push fire alert">

### 2. Email Notification

<img src="screenshots/email-alert.png" width="400" alt="Received Blynk email fire alert">

### 3. Telegram Bot Notification

<img src="screenshots/telegram-alert.png" width="300" alt="Received Telegram fire alerts">

### 4. Notify.lk SMS Notification

<img src="screenshots/sms-alert.png" width="300" alt="Received SMS fire alerts">

### Blynk Event Configuration

The firmware submits the `flame_alert` event through Blynk, which is configured for push and email alerts. SMS and Telegram attempts repeat at 60-second intervals while flame detection persists, subject to processing and network delays.

![Blynk event configuration](screenshots/blynk-event-configuration.png)

## 👨‍💻 Firmware and Dashboard Development

The ESP8266 firmware was developed using C/C++ and Arduino IDE. It integrates sensor readings, Wi-Fi reconnection, time synchronization, Firebase authentication and data uploads, Blynk updates and external notification APIs. The dashboard uses HTML for structure, CSS for styling and JavaScript for authentication, data retrieval and display.

![ESP8266 firmware development with credentials redacted](screenshots/firmware-redacted.png)

### Source Code

| File | Purpose |
|---|---|
| [SmartSecureShop.ino](firmware/SmartSecureShop/SmartSecureShop.ino) | ESP8266 firmware |
| [secrets.example.h](firmware/SmartSecureShop/secrets.example.h) | Example credentials configuration |
| [index.html](public/index.html) | Dashboard and login structure |
| [style.css](public/style.css) | Dashboard styling and responsive layout |
| [script.js](public/script.js) | Authentication, live readings and history filtering |
| [firebase.json](firebase.json) | Firebase Hosting configuration |
| [.gitignore](.gitignore) | Local configuration exclusions |

## 🧪 System Testing

### Initial DHT11 Sensor Testing

The interim-stage DHT11 test recorded temperatures of approximately 29.1–29.4°C.

![Initial sensor testing](screenshots/sensor-testing.png)

### Final Serial Monitor Testing

The Serial Monitor shows temperature, humidity, raw MQ-2 readings, flame status, Wi-Fi and Blynk connectivity, and Firebase token availability. The notification screenshots above provide additional evidence of received test alerts.

<img src="screenshots/serial-monitor.png" width="400" alt="Final serial monitor test">

## 🔐 Security Implementation

- Firebase email/password authentication
- Device authentication using Firebase ID tokens and token refresh
- HTTPS-based requests to Firebase, Telegram and Notify.lk
- JavaScript `textContent` for rendering sensor values as text
- Example configuration files and redacted screenshots for repository sharing

**Security limitations:** The prototype firmware uses `setInsecure()` for HTTPS requests, which disables server certificate verification. HTTPS alone therefore does not provide authenticated TLS in the firmware. Stronger credential storage and restrictive database access rules are required before production use. Do not commit real passwords, private API tokens or personal contact information. Rotate previously exposed credentials before deployment.

## ⚙️ Installation and Configuration

See [Setup Instructions](docs/SETUP.md) for the hardware, firmware, Firebase, Blynk and dashboard configuration steps. Repository copies use placeholders for deployment-specific configuration; supply your own values locally. The sanitized copy has not been independently hardware-tested.

## ⚠️ System Limitations

- Requires power and internet connectivity for remote monitoring and notifications.
- MQ-2 readings are raw analog values, not calibrated PPM measurements.
- Emergency notifications are triggered by flame detection, not a gas or temperature threshold.
- Offline persistent storage is not implemented.
- Network requests may delay scheduled readings and notifications.
- This educational prototype is not a replacement for certified fire detection and safety equipment.

## 🚀 Future Improvements

- Battery backup and offline data storage
- Gas sensor calibration and validated alert thresholds
- Local audible alarms
- Full TLS certificate verification
- Secure credential management and stronger database access controls
- Further reliability, response time and notification delivery testing

## 👨‍💻 Developer

**Poorna Madhusara Withanage**

BEng (Hons) in Computer Networking and Cloud Security  
London Metropolitan University

## 🎓 Project Supervisor

Mr. Pasan Vithanage

## 📅 Project Status

Completed – December 2026
