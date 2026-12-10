# 🛡️ Smart Secure Shop

## IoT-Based Environmental Monitoring and Fire Alert System

A final year project developed for the BEng (Hons) in Computer Networking and Cloud Security degree programme at London Metropolitan University.

## 📌 Project Overview

Smart Secure Shop integrates IoT hardware, wireless networking, cloud computing, web development and authentication mechanisms to support shop safety through remote environmental monitoring and automated fire alerts.

## 🌡️ Key Features

- Temperature and humidity monitoring
- Gas and smoke monitoring
- Automatic flame detection
- Sensor readings collected every 2 seconds
- Cloud data upload attempts every 60 seconds
- Web-based monitoring dashboard
- Blynk mobile dashboard
- Historical data filtering
- Five-day data retention mechanism
- NTP-based timestamps
- Multi-channel fire alert notifications

## 🔧 Hardware Components

| Component | Function |
|---|---|
| NodeMCU ESP8266 | Processing and Wi-Fi communication |
| DHT11 | Temperature and humidity monitoring |
| MQ-2 | Gas and smoke monitoring |
| Infrared Flame Sensor | Flame detection |
| Breadboard | Hardware integration |
| Jumper Wires | Component connections |

## 💻 Technologies Used

- C/C++
- HTML5
- CSS3
- JavaScript
- Arduino IDE
- Visual Studio Code
- Firebase Realtime Database
- Firebase Authentication
- Firebase Hosting
- Blynk IoT
- Telegram Bot API
- Notify.lk SMS API
- REST APIs
- Wi-Fi, HTTPS and NTP

## 🔔 Multi-Channel Notification System

When a flame is detected, the system initiates emergency alerts through:

- Blynk Push Notifications
- Email Notifications
- Telegram Bot Notifications
- Notify.lk SMS Notifications

Multiple notification channels reduce reliance on a single service and improve the likelihood of alert delivery.

## ☁️ Cloud and Dashboard

Firebase Realtime Database is used to store current and historical sensor readings.

The custom web dashboard was developed using HTML5, CSS3 and JavaScript and deployed using Firebase Hosting.

The Blynk mobile dashboard provides additional remote monitoring capabilities.

## 🔐 Security Implementation

- Firebase email/password authentication
- Device authentication using Firebase ID tokens
- Authentication token refresh
- HTTPS-based communication
- Safe JavaScript data rendering using textContent

## ⚠️ System Limitations

- Requires power and internet connectivity.
- MQ-2 readings are raw analog values, not calibrated PPM measurements.
- Emergency notifications are triggered by flame detection.
- Offline data storage is not implemented.
- This educational prototype is not a replacement for certified fire safety equipment.

## 🚀 Future Improvements

- Battery backup
- Offline data storage
- Gas sensor calibration
- Local audible alarms
- Full TLS certificate verification
- Secure credential management
- Stronger database access controls

## 👨‍💻 Developer

**Poorna Madhusara Withanage**

BEng (Hons) in Computer Networking and Cloud Security

London Metropolitan University

## 🎓 Project Supervisor

Mr. Pasan Vithanage

## 📅 Project Status

Completed – December 2026
