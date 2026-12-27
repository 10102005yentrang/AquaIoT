#include "secrets.h"
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <time.h>

// ==================== MQTT ====================

const int MQTT_PORT = 1883;

const char* CONTROL_TOPIC = "edge/esp01s/controll";
const char* STATE_TOPIC = "edge/esp01s";

// ==================== RELAY ====================
#define RELAY_PIN 0

// ==================== CONFIGURATION ====================
const unsigned long PUBLISH_INTERVAL = 30000;
unsigned long lastPublish = 0;

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// ==================== WIFI CONNECTION ====================
void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected");
  Serial.println(WiFi.localIP());
}

// ==================== TIME SYNCHRONIZATION ====================
void syncTime() {
  configTime(0, 0, "pool.ntp.org", "time.google.com");

  Serial.print("Synchronizing time");

  while (time(NULL) < 1700000000) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nTime synchronized");
}

// ==================== PUBLISH RELAY STATE ====================
void publishRelayState() {
  time_t timestamp = time(NULL);

  if (timestamp < 1700000000) {
    Serial.println("Invalid timestamp");
    return;
  }

  int relayValue = digitalRead(RELAY_PIN);

  char payload[128];

  snprintf(
    payload,
    sizeof(payload),
    "{\"timestamp\":%lld,"
    "\"tags\":{\"rel_0001\":%d}}",
    (long long)timestamp,
    relayValue
  );

  if (mqttClient.publish(STATE_TOPIC, payload)) {
    Serial.println("Publish successful");
    Serial.println(payload);
  } else {
    Serial.println("Publish failed");
  }
}

// ==================== MQTT CALLBACK ====================
void callback(char* topic, byte* payload,
              unsigned int length) {

  String message = "";

  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  message.trim();

  Serial.print("Received topic: ");
  Serial.println(topic);

  Serial.print("Received command: ");
  Serial.println(message);

  if (strcmp(topic, CONTROL_TOPIC) == 0) {

    if (message == "1") {
      digitalWrite(RELAY_PIN, HIGH);
      Serial.println("GPIO0 = 1");
    }
    else if (message == "0") {
      digitalWrite(RELAY_PIN, LOW);
      Serial.println("GPIO0 = 0");
    }
    else {
      Serial.println("Invalid command");
      return;
    }

    // Publish immediately after receiving command
    publishRelayState();
    lastPublish = millis();
  }
}

// ==================== MQTT CONNECTION ====================
void connectMQTT() {
  while (!mqttClient.connected()) {

    if (WiFi.status() != WL_CONNECTED) {
      connectWiFi();
    }

    Serial.print("Connecting to MQTT...");

    if (mqttClient.connect("esp01s_01")) {

      Serial.println("Connected");

      mqttClient.subscribe(CONTROL_TOPIC);

      Serial.print("Subscribed: ");
      Serial.println(CONTROL_TOPIC);

      publishRelayState();
      lastPublish = millis();

    } else {

      Serial.print("Failed. State: ");
      Serial.println(mqttClient.state());

      delay(3000);
    }
  }
}

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);

  // Default GPIO0 = HIGH
  digitalWrite(RELAY_PIN, HIGH);
  pinMode(RELAY_PIN, OUTPUT);

  connectWiFi();
  syncTime();

  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setCallback(callback);
  mqttClient.setBufferSize(256);

  connectMQTT();
}

// ==================== MAIN LOOP ====================
void loop() {

  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  if (!mqttClient.connected()) {
    connectMQTT();
  }

  mqttClient.loop();

  unsigned long now = millis();

  // Publish relay state every 30 seconds
  if (now - lastPublish >= PUBLISH_INTERVAL) {
    lastPublish = now;
    publishRelayState();
  }

  delay(10);
}
