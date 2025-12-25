#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>


// receives input from another esp32 via esp now communication 
//  turn on or off output according to the input
// Structure must match the sender
typedef struct {
  char command[10];   // "ON" or "OFF"
} esp_now_message;

esp_now_message incomingMsg;

// ---------------- ESP-NOW Receive Callback ----------------
void onDataRecv(const uint8_t * mac_addr, const uint8_t *incomingData, int len) {
  memcpy(&incomingMsg, incomingData, sizeof(incomingMsg));

  Serial.print("Received ESP-NOW command: ");
  Serial.println(incomingMsg.command);

  // Execute the command
  if (strcmp(incomingMsg.command, "ON") == 0) {
    digitalWrite(Q0_0, HIGH);
    Serial.println("OUTPUT TURNED ON");
  }
  else if (strcmp(incomingMsg.command, "OFF") == 0) {
    digitalWrite(Q0_0, LOW);
    Serial.println("OUTPUT TURNED OFF");
  }
}

// ------------------------- SETUP -------------------------
void setup() {
  Serial.begin(115200);

  pinMode(Q0_0, OUTPUT);
  digitalWrite(Q0_0, LOW); // Default OFF

  // Must be in station mode for ESP-NOW
  WiFi.mode(WIFI_STA);

  Serial.println("Initializing ESP-NOW receiver...");

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW initialization failed!");
    return;
  }

  // Register callback to receive messages
  esp_now_register_recv_cb(onDataRecv);

  Serial.println("ESP-NOW Receiver Ready!");
}

// -------------------------- LOOP ------------------------
void loop() {
  // Nothing to do. Everything is interrupt-driven.
}


