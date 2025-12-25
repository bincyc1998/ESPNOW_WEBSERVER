#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include "ESPAsyncWebServer.h"
// connects to webserver, receives on off message from webserver
// turn on output according to webserver input
// send data to another esp through esp now communication (webserver input )
// ------------------- WiFi Credentials -------------------
const char* ssid = "AGHPH2-WIFI";
const char* password = "ace@phase2";

// --------------- ESP-NOW Peer MAC Address ----------------
uint8_t peerMac[] = {0x40, 0x22, 0xD8, 0x39, 0x73, 0xC8};
String state;
// ------------------- Output Pin --------------------------

// Structure for ESP-NOW messaging
typedef struct {
  char command[10];  // "ON" or "OFF"
} esp_now_message;

esp_now_message sendMsg;

// ------------------- Webserver ---------------------------
AsyncWebServer server(80);

// ------------------- HTML Page ---------------------------
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>PLC Control</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    body { font-family: Arial; text-align: center; margin-top: 40px; }
    button {
      width: 200px; height: 60px; font-size: 25px; margin: 20px;
      border: none; border-radius: 10px; cursor: pointer;
    }
    .onBtn { background: #4CAF50; color: white; }
    .offBtn { background: #f44336; color: white; }
  </style>
</head>
<body>
  <h2>PLC OUTPUT CONTROL</h2>
  <button class="onBtn" onclick="sendCommand('on')">TURN ON</button><br>
  <button class="offBtn" onclick="sendCommand('off')">TURN OFF</button>

  <script>
    function sendCommand(cmd){
      var xhr = new XMLHttpRequest();
      xhr.open("GET", "/cmd?state=" + cmd, true);
      xhr.send();
    }
  </script>
</body>
</html>
)rawliteral";

// ---------------- ESP-NOW Send Callback -------------------
void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("ESP-NOW Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

// --------------- ESP-NOW Receive Callback ----------------
void onDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
  esp_now_message incomingMsg;
  memcpy(&incomingMsg, incomingData, sizeof(incomingMsg));

  Serial.print("Received ESP-NOW Command: ");
  Serial.println(incomingMsg.command);
}

// ----------------------- SETUP ---------------------------
void setup() {
  Serial.begin(115200);
  pinMode(Q0_0, OUTPUT);
  digitalWrite(Q0_0, LOW);

  // WiFi Station mode
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed");
    return;
  }

  esp_now_register_send_cb(onDataSent);
  esp_now_register_recv_cb(onDataRecv);

  // Add peer
  esp_now_peer_info_t peerInfo{};
  memcpy(peerInfo.peer_addr, peerMac, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add ESP-NOW peer");
  }

  // ---------------- WEB ROUTES ----------------
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });

  server.on("/cmd", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("state")) {
      state = request->getParam("state")->value();
    }

    //request->send(200, "text/plain", "OK");
  });

  server.begin();
  Serial.println("Webserver started.");
}

// ------------------------ LOOP ---------------------------
void loop() {

  if (state.equalsIgnoreCase("on")) {
        digitalWrite(Q0_0, HIGH);
        strcpy(sendMsg.command, "ON");
        esp_now_send(peerMac, (uint8_t *) &sendMsg, sizeof(sendMsg));
        Serial.println("Command: ON");
      }
      else if (state.equalsIgnoreCase("off")) {
        digitalWrite(Q0_0, LOW);
        strcpy(sendMsg.command, "OFF");
        esp_now_send(peerMac, (uint8_t *) &sendMsg, sizeof(sendMsg));
        Serial.println("Command: OFF");
      }
  // Nothing required. Everything runs under callbacks.
}


