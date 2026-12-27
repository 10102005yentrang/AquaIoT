# AquaIoT

AquaIoT is a smart plant watering project. An ESP32 reads soil moisture and distance. An ESP-01S receives relay commands over MQTT.

## Project folders

- [arduino/sketch_esp32](arduino/sketch_esp32/) contains the sensor code.
- [arduino/sketch_esp01s](arduino/sketch_esp01s/) contains the relay code.
- [cloud](cloud/) contains the Docker Compose file and MQTT broker settings.

## Quick start

1. Start Docker Desktop. Open a terminal in the project root and run the command below.

   ```sh
   docker compose -f cloud/docker-compose.yml up -d mqtt
   ```

2. In each sketch folder, copy `secrets.h.example` to `secrets.h` if it does not exist. Set `WIFI_SSID`, `WIFI_PASS` and `MQTT_HOST`. Use the local IP address of the computer running Docker. Keep `secrets.h` out of Git.
3. Open each sketch in Arduino IDE. Select the correct board and port, then upload the code. Both boards need Wi-Fi and internet access to set the time.
4. Open Serial Monitor at **115200 baud** or run this command to see MQTT messages.

   ```sh
   docker compose -f cloud/docker-compose.yml exec -T mqtt mosquitto_sub -t "edge/#" -v
   ```

## MQTT topics

The broker uses port **1883**. Both boards send updates every 30 seconds.

| Topic | Message |
| --- | --- |
| `edge/esp32` | Soil moisture (`mois_0001`, %) and distance (`dist_0001`, cm) |
| `edge/esp01s/controll` | Send `0` for GPIO0 LOW or `1` for GPIO0 HIGH |
| `edge/esp01s` | Current GPIO0 level (`rel_0001`) |

If any of the 20 soil readings is zero, the ESP32 sends `null` for soil moisture. A missing reading is different from 0% moisture.

**Before testing:** Use a trusted local network because the broker allows anonymous access. Disconnect the pump until you confirm which relay level turns it off.

## Spring Boot backend
init project URL
```sh
curl -s https://start.spring.io/starter.zip \
  -d type=maven-project \
  -d language=java \
  -d javaVersion=25 \
  -d groupId=com.aquaiot \
  -d artifactId=backend \
  -d name=backend \
  -d packaging=jar \
  -d dependencies=web \
  -o starter.zip && unzip starter.zip && rm starter.zip
```
Chạy backend 

```sh
docker-compose up -d
```
tắt 
```sh
docker-compose down
```
  
chay docker local
docker compose -f compose.dev.yaml up --build --watch
stop container
docker-compose -f compose.dev.yaml down --remove-orphans   