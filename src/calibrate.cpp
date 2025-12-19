// #include <Arduino.h>

// const int MQ135_PIN = 4;

// void setup() {
//     Serial.begin(115200);
//     pinMode(MQ135_PIN, INPUT);
//     Serial.println("MQ-135 Calibration");
//     Serial.println("Place sensor in clean air for 2 minutes...");
//     delay(120000);
//     Serial.println("Calibration complete!");
// }

// void loop() {
//     int raw = analogRead(MQ135_PIN);
//     float voltage = (raw * 3.3) / 4095.0;
    
//     Serial.print("Raw: ");
//     Serial.print(raw);
//     Serial.print(" | Voltage: ");
//     Serial.print(voltage, 3);
//     Serial.print("V | PPM: ");
//     Serial.println(map(raw, 0, 4095, 0, 1000));
    
//     delay(1000);
// }