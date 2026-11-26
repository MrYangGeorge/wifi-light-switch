#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ESP32Servo.h>
#include "secrets.h"   // WIFI_SSID and WIFI_PASS (not committed to GitHub)

// ---------------- Servo settings ----------------
const int SERVO_PIN    = 14;    // GPIO14
const int ON_ANGLE     = 10;    // pushes the switch ON
const int MIDDLE_ANGLE = 90;    // rest position, clear of the switch
const int OFF_ANGLE    = 170;   // pushes the switch OFF
const unsigned long PRESS_MS = 400;   // how long to hold the switch before returning to rest

// ---------------- Wi-Fi settings ----------------
const char* HOSTNAME = "lightswitch";          // open http://lightswitch.local
const unsigned long WIFI_TIMEOUT_MS = 20000;   // restart if Wi-Fi doesn't connect in 20 s

Servo lightServo;
WebServer server(80);

unsigned long returnAt = 0;   // when to move back to MIDDLE (0 = nothing pending)

// ---------------- Web page ----------------
const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Smart Light Switch</title>
  <style>
    body {
      font-family: Arial, sans-serif;
      background: #141821;
      color: white;
      text-align: center;
      padding: 60px 20px;
    }
    h1 { font-size: 28px; }
    button {
      color: white;
      border: none;
      border-radius: 15px;
      padding: 20px 25px;
      font-size: 20px;
      font-weight: bold;
      cursor: pointer;
      margin: 10px;
      min-width: 180px;
    }
    button:disabled { opacity: 0.5; }
    .on  { background: #198754; }
    .off { background: #e63946; }
    #status { margin-top: 25px; color: #b4c2d3; }
  </style>
</head>
<body>
  <h1>Smart Light Switch</h1>
  <p>ESP32 Servo Controller</p>

  <button class="on"  onclick="moveServo('/on', 'ON')">TURN ON</button>
  <button class="off" onclick="moveServo('/off', 'OFF')">TURN OFF</button>

  <p id="status">Ready</p>

  <script>
    async function moveServo(url, label) {
      const status = document.getElementById("status");
      const buttons = document.querySelectorAll("button");

      buttons.forEach(b => b.disabled = true);
      status.innerText = "Turning light " + label + "...";

      try {
        const response = await fetch(url, { method: "POST" });
        if (!response.ok) throw new Error("Request failed");
        status.innerText = "Light turned " + label;
      } catch (error) {
        status.innerText = "Connection error";
      }

      // Wait for the servo to return to rest before allowing another press
      setTimeout(() => buttons.forEach(b => b.disabled = false), 600);
    }
  </script>
</body>
</html>
)rawliteral";

// ---------------- Servo control ----------------
// Push the switch, then loop() returns the arm to MIDDLE after PRESS_MS.
// Non-blocking, so the web server keeps responding while the servo moves.
void press(int angle, const char* label) {
  Serial.printf("Pressing %s (angle %d)\n", label, angle);
  lightServo.write(angle);
  returnAt = millis() + PRESS_MS;
}

void updateServo() {
  if (returnAt != 0 && (long)(millis() - returnAt) >= 0) {
    lightServo.write(MIDDLE_ANGLE);
    returnAt = 0;
    Serial.println("Returned to MIDDLE");
  }
}

// ---------------- Web handlers ----------------
void handleRoot() {
  server.send(200, "text/html", webpage);
}

void handleOn() {
  press(ON_ANGLE, "ON");
  server.send(200, "text/plain", "ON");
}

void handleOff() {
  press(OFF_ANGLE, "OFF");
  server.send(200, "text/plain", "OFF");
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

// ---------------- Wi-Fi ----------------
void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting to Wi-Fi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start > WIFI_TIMEOUT_MS) {
      Serial.println("\nWi-Fi timeout, restarting...");
      ESP.restart();
    }
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWi-Fi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  if (MDNS.begin(HOSTNAME)) {
    Serial.printf("Or open: http://%s.local\n", HOSTNAME);
  }
}

// ---------------- Setup / loop ----------------
void setup() {
  Serial.begin(115200);

  // 1000-2000 us is the range the angles above were calibrated with.
  // If you need more travel, try 500-2400 us and recalibrate the angles.
  lightServo.setPeriodHertz(50);
  lightServo.attach(SERVO_PIN, 1000, 2000);
  lightServo.write(MIDDLE_ANGLE);

  connectWiFi();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/on", HTTP_POST, handleOn);
  server.on("/off", HTTP_POST, handleOff);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("Web server started!");
}

void loop() {
  server.handleClient();
  updateServo();
}