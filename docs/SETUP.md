# Smart Secure Shop — setup and security notes

This repository copy is based on the supplied project source. Live project identifiers and private credentials have been replaced with placeholders. The existing firmware and dashboard behavior is retained. The original local working project is not modified.

## Firmware

1. Install Arduino IDE and ESP8266 board support; select NodeMCU 1.0 (ESP-12E Module).
2. Install Blynk, DHT sensor library (and its dependencies), and ArduinoJson 7. ESP8266 Wi-Fi and HTTP libraries come with the board package.
3. Open `firmware/SmartSecureShop/SmartSecureShop.ino`. Copy `secrets.example.h` to `secrets.h` in the same folder and fill in your own configuration. Do not commit `secrets.h`.
4. DHT11: D4; MQ-2 analog output: A0; flame sensor digital output: D5 (active LOW). Verify sensor voltage compatibility, especially the analog input, before connecting hardware.
5. Configure Blynk virtual pins V0 (temperature), V1 (humidity), V2 (raw gas value), V3 (flame status) and the `flame_alert` event with push/email notifications. Set up your own Telegram bot and Notify.lk account.

## Web dashboard

1. Create your own Firebase project with a web app, Realtime Database, and Email/Password Authentication. Create authorized user and device accounts.
2. Configure database rules to deny unauthorized access, allow only intended viewers and writers, and index `timestamp` under `SmartSecureShop/readings` for cleanup queries. Do not use public test-mode rules.
3. Replace placeholders in `public/script.js` with your own Firebase web app configuration. Firebase web configuration is normally public client configuration, not a substitute for access controls. Never place device passwords, notification tokens, or service-account keys in browser code.
4. Use Firebase CLI from the repository root. Authenticate, select your own project, and deploy with `firebase deploy --only hosting` when ready. The included `firebase.json` is hosting configuration only; it does not deploy database rules.

## Security and limitations

- Rotate previously exposed Wi-Fi credentials, Blynk token, Telegram bot token, Notify.lk API credentials and Firebase device password before further use. Update the working device configuration with the rotated values.
- The supplied firmware uses `setInsecure()` for HTTPS requests, so server certificate verification is disabled. This is a known prototype limitation; implement validated TLS before production use. The repository copy does not silently change this behavior.
- Firebase cleanup is designed to retain five days of history, subject to network, authentication, indexing and database permissions. Actual deployed rules and cleanup success are not verified here.
- MQ-2 readings are raw ADC values, not calibrated PPM. Alerts are triggered by flame detection. SMS and Telegram attempts repeat every 60 seconds while the flame condition persists; Blynk submits an event for each new flame episode when connected.
- Timing intervals are targets; blocking network operations can delay execution. This is an educational prototype and not a certified fire alarm.
- No physical hardware test or live deployment was performed on this sanitized copy. It requires your own credentials and service configuration before use.
