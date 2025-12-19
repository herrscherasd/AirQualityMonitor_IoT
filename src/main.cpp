#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>

const char* ssid = "iPhone(Asyl)";
const char* password = "1234567890";
const int MQ135_PIN = 34;
WebServer server(80);

struct SensorData {
    int raw_value;
    float voltage;
    int ppm;
    String quality;
    unsigned long timestamp;
};

SensorData cachedData;
unsigned long lastSensorRead = 0;
const unsigned long SENSOR_READ_INTERVAL = 1000;

SensorData readSensor() {
    SensorData data;

    long sum = 0;
    for (int i = 0; i < 20; i++) {
        sum += analogRead(MQ135_PIN);
        delay(2);
    }
    
    data.raw_value = sum / 20;
    data.voltage = (data.raw_value * 3.3) / 4095.0;
    data.ppm = map(data.raw_value, 0, 4095, 400, 1200);
    
    if (data.ppm < 450) data.quality = "GOOD";
    else if (data.ppm < 1000) data.quality = "MODERATE";
    else data.quality = "POOR";
    
    data.timestamp = millis();
    
    Serial.printf("[SENSOR] RAW=%d, Voltage=%.3fV, PPM=%d\n", 
                  data.raw_value, data.voltage, data.ppm);
    
    return data;
}

void updateSensorIfNeeded() {
    if (millis() - lastSensorRead > SENSOR_READ_INTERVAL) {
        cachedData = readSensor();
        lastSensorRead = millis();
        Serial.println("[CACHE] Sensor data updated");
    }
}

void handleRoot() {
    server.send(200, "text/plain", 
        "ESP32 Air Quality Monitor\n"
        "Endpoints:\n"
        "  /data    - Current readings\n"
        "  /debug   - Debug info\n"
        "  /test    - Test endpoint\n"
    );
}

void handleData() {
    updateSensorIfNeeded();

    Serial.printf("[HTTP] Sending: RAW=%d, PPM=%d, Quality=%s\n", 
                  cachedData.raw_value, cachedData.ppm, cachedData.quality.c_str());
    
    StaticJsonDocument<256> doc;
    doc["raw_value"] = cachedData.raw_value;
    doc["voltage"] = cachedData.voltage;
    doc["ppm"] = cachedData.ppm;
    doc["quality"] = cachedData.quality;
    doc["timestamp"] = cachedData.timestamp;

    String response;
    serializeJson(doc, response);
    Serial.printf("[HTTP] JSON: %s\n", response.c_str());
    
    server.send(200, "application/json", response);
}

void handleTest() {
    StaticJsonDocument<256> doc;
    doc["test"] = true;
    doc["message"] = "Server is working!";
    doc["sensor_pin"] = MQ135_PIN;
    doc["raw_test_value"] = 1234;
    doc["ppm_test_value"] = 500;
    doc["timestamp"] = millis();
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
    
    Serial.println("[TEST] Sent test data");
}

void handleDebug() {
    SensorData fresh = readSensor();
    
    String debug = "=== DEBUG INFO ===\n\n";
    debug += "Struct field values:\n";
    debug += "  raw_value: " + String(fresh.raw_value) + "\n";
    debug += "  voltage: " + String(fresh.voltage, 3) + "V\n";
    debug += "  ppm: " + String(fresh.ppm) + "\n";
    debug += "  quality: " + fresh.quality + "\n";
    debug += "  timestamp: " + String(fresh.timestamp) + "\n\n";
    
    debug += "Cached data:\n";
    debug += "  raw_value: " + String(cachedData.raw_value) + "\n";
    debug += "  ppm: " + String(cachedData.ppm) + "\n\n";
    
    debug += "System:\n";
    debug += "  WiFi: " + String(WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected") + "\n";
    debug += "  IP: " + WiFi.localIP().toString() + "\n";
    debug += "  Free Heap: " + String(ESP.getFreeHeap()) + " bytes\n";
    
    server.send(200, "text/plain", debug);
}

void handleNotFound() {
    server.send(404, "text/plain", "Endpoint not found. Try /data or /test");
}

void setup() {
    Serial.begin(115200);
    delay(2000);
    
    Serial.println("\n=== ESP32 AIR QUALITY MONITOR ===");
    Serial.println("==============================\n");

    pinMode(MQ135_PIN, INPUT);
    int testVal = analogRead(MQ135_PIN);
    Serial.printf("Initial test: GPIO%d = %d (%.3fV)\n", 
                  MQ135_PIN, testVal, (testVal * 3.3) / 4095.0);

    Serial.print("\nConnecting to ");
    Serial.println(ssid);
    WiFi.begin(ssid, password);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("\nConnected! IP: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\nWiFi failed. Continuing in offline mode.");
    }

    cachedData = readSensor();
    lastSensorRead = millis();

    server.on("/", handleRoot);
    server.on("/data", handleData);
    server.on("/test", handleTest);
    server.on("/debug", handleDebug);
    server.onNotFound(handleNotFound);
    
    server.begin();
    Serial.println("\nHTTP server started!");
    Serial.println("Test endpoints:");
    Serial.println("  http://" + WiFi.localIP().toString() + "/test");
    Serial.println("  http://" + WiFi.localIP().toString() + "/data");
    Serial.println("  http://" + WiFi.localIP().toString() + "/debug");
}

void loop() {
    server.handleClient();
    delay(1);
}