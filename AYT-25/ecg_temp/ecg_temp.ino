#include <Adafruit_MLX90614.h>
#include <Arduino.h>
#include <Wire.h>
#include "BluetoothSerial.h"

BluetoothSerial SerialBT;
Adafruit_MLX90614 mlx = Adafruit_MLX90614();

const int ECGPin = 34;
byte sntmsg[6];
int value = 0;
int index1 = 1;
int incomingByte = 48;

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to and enable it
#endif

void btCallback(esp_spp_cb_event_t event, esp_spp_cb_param_t *param){
  if(event == ESP_SPP_SRV_OPEN_EVT){
    Serial.println("Client Connected!");
    digitalWrite(2, HIGH);
  } else if(event == ESP_SPP_CLOSE_EVT){
    Serial.println("Bluetooth Disconnected");
    digitalWrite(2, LOW);
  }
}

void setup() {
  Serial.begin(9600);
  SerialBT.begin("AYT-22");
  SerialBT.register_callback(btCallback);
  //analogReadResolution(10); // Use full 10-bit resolution

  pinMode(2, OUTPUT); // For connection indicator LED

  Wire.begin(21, 22); // SDA = 21, SCL = 22
  if (!mlx.begin(0x5A, &Wire)) {
    SerialBT.println("MLX90614 not found. Check wiring.");
    Serial.println("MLX90614 not found. Check wiring.");
    while (1);
  }

  SerialBT.println("Ready");
  Serial.println("Ready");
  sntmsg[0] = 0xFF;  // Sync byte
}

void loop() {
  while (SerialBT.available() > 0) {
    incomingByte = SerialBT.read();
    Serial.println(incomingByte);  // Debugging the incoming byte
  }
  
  // Command '4' - Get and send temperature data
  if (incomingByte == 52) {
    // Progress from 0 to 100 once
    for (int i = 0; i <= 100; i += 20) {
      String progressMsg = "p=" + String(i);
      Serial.println(progressMsg);  // Debugging progress
      SerialBT.println(progressMsg); // Send progress to Bluetooth
      delay(300);
    }

    // Print temperature after progress is complete
    String tempF = String(mlx.readObjectTempF()) + ";";
    Serial.print(tempF); // Print temperature to Serial Monitor
    SerialBT.print(tempF); // Send temperature to Bluetooth

    // Reset command so loop doesn't repeat until next input
    incomingByte = 0;
  }
  // Command '5' - Get ECG data
  else if (incomingByte == 53) {
    analogReadResolution(8);
    value = analogRead(ECGPin);  // Read ECG value from analog pin
    switch (index1) {
      case 1:
        sntmsg[1] = (byte)(value >> 2);
        sntmsg[2] = (byte)(value << 6);
        ++index1;
        break;

      case 2:
        bitWrite(sntmsg[2], 5, bitRead(value, 9));
        bitWrite(sntmsg[2], 4, bitRead(value, 8));
        bitWrite(sntmsg[2], 3, bitRead(value, 7));
        bitWrite(sntmsg[2], 2, bitRead(value, 6));
        bitWrite(sntmsg[2], 1, bitRead(value, 5));
        bitWrite(sntmsg[2], 0, bitRead(value, 4));
        sntmsg[3] = (byte)(value << 4);
        ++index1;
        break;

      case 3:
        bitWrite(sntmsg[3], 3, bitRead(value, 9));
        bitWrite(sntmsg[3], 2, bitRead(value, 8));
        bitWrite(sntmsg[3], 1, bitRead(value, 7));
        bitWrite(sntmsg[3], 0, bitRead(value, 6));
        sntmsg[4] = (byte)(value << 2);
        ++index1;
        break;

      case 4:
        bitWrite(sntmsg[4], 1, bitRead(value, 9));
        bitWrite(sntmsg[4], 0, bitRead(value, 8));
        sntmsg[5] = (byte)(value);
        index1 = 1;

        sntmsg[0] = 0xFF;  // sync byte to mark the beginning of data

        Serial.write(sntmsg, 6);  // Send data to Serial Monitor
        SerialBT.write(sntmsg, 6);  // Send data to Bluetooth

        break;
    }
    delay(2);  // Small delay for ECG data stability
  }
}
