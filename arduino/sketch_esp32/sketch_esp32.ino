
#include "secrets.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <time.h>




// ==================== MQTT ====================
const int MQTT_PORT = 1883;
const char* MQTT_TOPIC = "edge/esp32";

// ==================== SENSOR PINS ====================
#define TRIG_PIN 18
#define ECHO_PIN 19
#define SOIL_PIN 35

// ==================== SOIL CALIBRATION ====================
const int DRY_VALUE = 3800;
const int WET_VALUE = 1200;
const int SAMPLE_COUNT = 20;

// ==================== CONFIGURATION ====================
const unsigned long PUBLISH_INTERVAL = 30000;
unsigned long lastPublish = 0;
bool firstPublish = true;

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

// ==================== MQTT CONNECTION ====================
void connectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Connecting to MQTT...");

    if (mqttClient.connect("esp32_01")) {
      Serial.println("Connected");
    } else {
      Serial.print("Failed. State: ");
      Serial.println(mqttClient.state());
      delay(3000);
    }
  }
}


// ==================== SOIL MOISTURE (%) ====================
float readSoilMoisture() {

  float total = 0;

  // Read 20 samples
  for (int i = 0; i < SAMPLE_COUNT; i++) {

    int adcValue = analogRead(SOIL_PIN);

    // Return null immediately if ADC = 0
    if (adcValue == 0) {
      Serial.println("Sensor disconnected or invalid ADC");
      Serial.println("Soil Moisture: null");

      return NAN;
    }

    total += adcValue;

    delay(10);
  }

  // Calculate average ADC value
  float rawValue = total / SAMPLE_COUNT;

  Serial.print("Raw ADC: ");
  Serial.println(rawValue, 2);

  // Convert ADC to percentage
  float moisture = (rawValue - DRY_VALUE)
                   / (WET_VALUE - DRY_VALUE) * 100.0;

  // Limit moisture to 0-100%
  moisture = constrain(moisture, 0.0, 100.0);

  Serial.print("Soil Moisture: ");
  Serial.print(moisture, 2);
  Serial.println("%");

  return moisture;
}

// ==================== DISTANCE ====================
float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(
    ECHO_PIN, HIGH, 30000);

  Serial.print("Echo duration (us): ");
  Serial.println(duration);

  // No echo received
  if (duration == 0) {
    Serial.println("Distance: No echo");
    return -1;
  }

  // Convert to centimeters
  float distance = duration * 0.0343 / 2.0;

  // Validate sensor measurement range
  if (distance < 2.0 || distance > 400.0) {
    Serial.println("Distance: Out of range");
    return -1;
  }

  Serial.print("Distance (cm): ");
  Serial.println(distance, 2);

  return distance;
}
// ==================== PUBLISH DATA ====================

bool publishData() {
  float moisture = readSoilMoisture();
  float distance = readDistance();

  time_t timestamp = time(NULL);

  if (timestamp < 1700000000) {
    Serial.println("Invalid timestamp");
    return false;
  }

  char payload[256];
  char moistureValue[24];
  char distanceValue[24];

  // Soil Moisture: return null if moisture = 100%
  if (isnan(moisture)) {
    snprintf(moistureValue, sizeof(moistureValue), "null");
  } else {
    snprintf(moistureValue, sizeof(moistureValue),
             "%.2f", moisture);
  }

  // Distance: return null if no echo
  if (distance < 0) {
    snprintf(distanceValue, sizeof(distanceValue), "null");
  } else {
    snprintf(distanceValue, sizeof(distanceValue),
             "%.2f", distance);
  }

  // Build JSON payload
  snprintf(
    payload,
    sizeof(payload),
    "{\"timestamp\":%lld,"
    "\"tags\":{"
    "\"mois_0001\":%s,"
    "\"dist_0001\":%s"
    "}}",
    (long long)timestamp,
    moistureValue,
    distanceValue);

  // Publish to MQTT Broker
  if (mqttClient.publish(MQTT_TOPIC, payload)) {
    Serial.println("Publish successful");
    Serial.println(payload);
    return true;
  }

  Serial.println("Publish failed");
  return false;
}


// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT_PULLDOWN);
  pinMode(SOIL_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);
  analogReadResolution(12);

  connectWiFi();
  syncTime();

  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setBufferSize(512);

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

  if (firstPublish || now - lastPublish >= PUBLISH_INTERVAL) {

    firstPublish = false;
    lastPublish = now;

    publishData();
  }

  delay(10);
}
