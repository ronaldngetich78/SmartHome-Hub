//Testing 1
//Testing 2
//Testing 3
//Testing 4
#include <WiFi.h>
#include <ArduinoWebsockets.h>
#include <ArduinoOTA.h>

using namespace websockets;

// WiFi credentials
const char* ssid = "ADYYU00tQTcxMEY";
const char* password = "fifa1234";

WebsocketsClient client;

// OUTPUT pins
#define LIVING_OUT 2
#define BED_OUT    5
#define SEC_OUT    18

// INPUT pins (existing)
#define LIVING_IN  4
#define BED_IN     15
#define SEC_IN     27

// NEW: power status inputs
#define SOLAR_IN    32   // change if you want another pin
#define UTILITY_IN  33   // change if you want another pin

unsigned long lastSend = 0;

// ---------------- WiFi ----------------
void connectToWiFi() {
  Serial.println("Connecting to WiFi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(400);
  }

  Serial.println("\nWiFi Connected!");
  Serial.println(WiFi.localIP());
}

// ---------------- WebSocket ----------------
void connectWebSocket() {
  Serial.println("Connecting to WebSocket...");

  if (client.connect("ws://192.168.43.115:3000")) {
    Serial.println("WS connected");
    client.send("ESP32_HELLO");
  } else {
    Serial.println("WS connection failed!");
  }
}

// ---------------- OTA Setup ----------------
void setupOTA() {
  ArduinoOTA
    .onStart([]() {
      Serial.println("OTA Update Started...");
    })
    .onEnd([]() {
      Serial.println("\nOTA Update Completed!");
    })
    .onProgress([](unsigned int progress, unsigned int total) {
      Serial.printf("Progress: %u%%\r", (progress * 100) / total);
    })
    .onError([](ota_error_t error) {
      Serial.printf("Error[%u]\n", error);
    });

  ArduinoOTA.begin();
  Serial.println("OTA Ready");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  // outputs
  pinMode(LIVING_OUT, OUTPUT);
  pinMode(BED_OUT, OUTPUT);
  pinMode(SEC_OUT, OUTPUT);

  // inputs (use pull-ups to avoid floating if input is open)
  pinMode(LIVING_IN, INPUT_PULLUP);
  pinMode(BED_IN, INPUT_PULLUP);
  pinMode(SEC_IN, INPUT_PULLUP);

  // new power pins
  pinMode(SOLAR_IN, INPUT_PULLUP);
  pinMode(UTILITY_IN, INPUT_PULLUP);

  connectToWiFi();
  setupOTA();
  connectWebSocket();

  // WebSocket incoming messages (browser toggles forwarded by server)
  client.onMessage([](WebsocketsMessage msg) {
    String m = msg.data();
    Serial.println("Received: " + m);

    if (m == "TOGGLE_LIVING") digitalWrite(LIVING_OUT, !digitalRead(LIVING_OUT));
    if (m == "TOGGLE_BED")    digitalWrite(BED_OUT, !digitalRead(BED_OUT));
    if (m == "TOGGLE_SEC")    digitalWrite(SEC_OUT, !digitalRead(SEC_OUT));
  });
}

// ---------------- LOOP ----------------
void loop() {
  ArduinoOTA.handle();  // allow OTA updates
  client.poll();

  // Send input pin state every 1s (includes new SOLAR/UTILITY messages)
  if (millis() - lastSend > 1000) {
    lastSend = millis();

    // existing bulb feedback (these read the feedback inputs)
    client.send(digitalRead(LIVING_IN) == LOW ? "STATE_LIVING_ON" : "STATE_LIVING_OFF");
    client.send(digitalRead(BED_IN)    == LOW  ? "STATE_BED_ON"    : "STATE_BED_OFF");
    client.send(digitalRead(SEC_IN)    == LOW ? "STATE_SEC_ON"    : "STATE_SEC_OFF");

    // new power status messages
    client.send(digitalRead(SOLAR_IN) ==   LOW ? "SOLAR_ON"   : "SOLAR_OFF");
    client.send(digitalRead(UTILITY_IN) == LOW ? "UTILITY_ON" : "UTILITY_OFF");
  }

  // Auto reconnect WiFi
  if (WiFi.status() != WL_CONNECTED) {
    connectToWiFi();
  }

  // Auto reconnect WebSocket (with rate limit)
  if (!client.available()) {
     static unsigned long lastTry = 0;
      if (millis() - lastTry > 5000) {
        lastTry = millis();
        connectWebSocket();
     }
  }
}
