/*
 * IoT Smart Pet Feeder — Final Integrated Version
 * ─────────────────────────────────────────────────────────────
 * Hardware:  ESP32 Dev Module
 * Features:  WiFi Web Server  ·  Servo Gate Control
 *            Physical Push Button  ·  RGB Status LEDs
 *            Feed Counter  ·  Non-blocking web handling
 *
 * PlatformIO: espressif32 platform, arduino framework
 * Library:    ESP32Servo (madhephaestus)
 *
 * Author:  Andrés Forero
 * Repo:    https://github.com/Electronics-AndresForero/iot-pet-feeder.git
 * License: MIT
 */

// ─── 1. Included Libraries ────────────────────────────────────────
#include <Arduino.h>      // REQUIRED in PlatformIO .cpp files
#include <WiFi.h>         // ESP32 WiFi — part of Arduino core
#include <WebServer.h>    // HTTP web server — part of Arduino core
#include <ESP32Servo.h>   // Servo control for ESP32
#include "secrets.h"      // WiFi credentials (see Section 5.1)

// ─── 2. Web Server ────────────────────────────────────────────────
WebServer server(80);     // Listen on standard HTTP port 80

// ─── 3. Hardware Pin Definitions ─────────────────────────────────
Servo    feedServo;

const int SERVO_PIN   = 13;   // Servo signal wire → GPIO 13
const int BUTTON_PIN  =  4;   // Manual feed button → GPIO 4
const int LED_GREEN   = 25;   // Ready status LED   → GPIO 25
const int LED_YELLOW  = 26;   // Dispensing LED     → GPIO 26
const int LED_RED     = 27;   // Error/Offline LED  → GPIO 27

// ─── 4. Mechanical Calibration ───────────────────────────────────
// Adjust these to match your physical build!
const int CLOSED_POS     =    0;  // Servo angle when gate is shut
const int OPEN_POS       =   90;  // Servo angle when gate is open
const int DISPENSE_TIME  = 1000;  // Gate open duration in ms

// ─── 5. State Variables ──────────────────────────────────────────
int    lastButtonState = HIGH;
int    feedCount       = 0;
String lastFeedTime    = "Never (system just started)";

// ─── Function Prototypes (required in .cpp) ───────────────────────
void setLED(bool green, bool yellow, bool red);
void dispenseFood(String source);
void handlePhysicalButton();
void handleRoot();
void handleDispense();
String buildWebPage();

// ─── SETUP ────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  Serial.println("\n🐾 IoT Pet Feeder booting...");

  // Status LEDs
  pinMode(LED_GREEN,  OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_RED,    OUTPUT);
  setLED(false, false, true);    // Red on = not connected yet

  // Physical button (INPUT_PULLUP: no external resistor needed)
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Servo — ensure gate starts CLOSED
  feedServo.attach(SERVO_PIN);
  feedServo.write(CLOSED_POS);
  delay(500);                    // Give servo time to reach position

  // Connect to WiFi
  Serial.printf("Connecting to %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi connected!");
    Serial.print("   Control panel → http://");
    Serial.println(WiFi.localIP());
    setLED(true, false, false);  // Green on = ready
  } else {
    Serial.println("\n❌ WiFi failed — running in manual-only mode");
    // Red LED stays on
  }

  // Register web server routes
  server.on("/",        handleRoot);
  server.on("/dispense", handleDispense);
  server.begin();
  Serial.println("   Web server started.");
}

// ─── LOOP ─────────────────────────────────────────────────────────
void loop() {
  server.handleClient();     // Handle incoming web requests
  handlePhysicalButton();    // Poll the manual button
}

// ─── LED Helper ───────────────────────────────────────────────────
// Centralizes LED state management — avoids scattered digitalWrite calls
void setLED(bool green, bool yellow, bool red) {
  digitalWrite(LED_GREEN,  green  ? HIGH : LOW);
  digitalWrite(LED_YELLOW, yellow ? HIGH : LOW);
  digitalWrite(LED_RED,    red    ? HIGH : LOW);
}

// ─── Physical Button Handler ──────────────────────────────────────
void handlePhysicalButton() {
  int state = digitalRead(BUTTON_PIN);
  // Detect rising edge: button just pressed (HIGH→LOW with INPUT_PULLUP)
  if (state == LOW && lastButtonState == HIGH) {
    Serial.println("Button pressed — manual dispense");
    dispenseFood("Manual Button");
    delay(500);  // Debounce: ignore rapid re-triggers
  }
  lastButtonState = state;
}

// ─── Core Dispense Logic ──────────────────────────────────────────
void dispenseFood(String source) {
  Serial.printf("Dispensing — triggered by: %s\n", source.c_str());

  setLED(false, true, false);    // Yellow = dispensing in progress

  feedServo.write(OPEN_POS);     // Open gate
  delay(DISPENSE_TIME);          // Hold open for portion duration
  feedServo.write(CLOSED_POS);   // Close gate

  feedCount++;
  lastFeedTime = "Feed #" + String(feedCount) + " via " + source;

  // Restore LED to correct state
  bool online = (WiFi.status() == WL_CONNECTED);
  setLED(online, false, !online);

  Serial.printf("Dispense complete. Total feeds: %d\n", feedCount);
}

// ─── Web Page Builder ─────────────────────────────────────────────
String buildWebPage() {
  String html = "<!DOCTYPE html><html lang='en'>";
  html += "<head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<title>🐾 Pet Feeder</title>";
  html += "<style>";
  html += "  body { font-family: 'Segoe UI', sans-serif; background:#f0f4f0; margin:0; padding:20px; }";
  html += "  .card { background:#fff; border-radius:16px; padding:32px; max-width:400px;";
  html += "          margin:0 auto; box-shadow:0 4px 20px rgba(0,0,0,.1); }";
  html += "  h1 { color:#2E7D32; margin-top:0; }";
  html += "  .stats { background:#f1f8e9; border-radius:10px; padding:16px; margin-bottom:20px; }";
  html += "  .stat-label { font-weight:bold; color:#555; font-size:13px; }";
  html += "  .stat-value { font-size:18px; color:#2E7D32; font-weight:bold; }";
  html += "  .btn { display:block; background:#2E7D32; color:#fff; border:none;";
  html += "         padding:18px; border-radius:10px; font-size:18px; font-weight:bold;";
  html += "         cursor:pointer; text-decoration:none; text-align:center;";
  html += "         transition:background .2s; }";
  html += "  .btn:hover { background:#1B5E20; }";
  html += "  .footer { text-align:center; color:#aaa; font-size:12px; margin-top:20px; }";
  html += "</style></head><body>";
  html += "<div class='card'>";
  html += "<h1>🐾 Smart Pet Feeder</h1>";
  html += "<div class='stats'>";
  html += "  <div class='stat-label'>LAST FED</div>";
  html += "  <div class='stat-value'>" + lastFeedTime + "</div>";
  html += "  <br><div class='stat-label'>TOTAL FEEDS THIS SESSION</div>";
  html += "  <div class='stat-value'>" + String(feedCount) + "</div>";
  html += "</div>";
  html += "<a href='/dispense' class='btn'>🍖 DISPENSE FOOD NOW</a>";
  html += "<div class='footer'>IoT Pet Feeder · " + WiFi.localIP().toString() + "</div>";
  html += "</div></body></html>";
  return html;
}

// ─── Web Route: Main Page ─────────────────────────────────────────
void handleRoot() {
  server.send(200, "text/html", buildWebPage());
}

// ─── Web Route: Dispense ──────────────────────────────────────────
void handleDispense() {
  dispenseFood("Web Interface");
  server.sendHeader("Location", "/");
  server.send(303);            // Redirect back to home page
}
