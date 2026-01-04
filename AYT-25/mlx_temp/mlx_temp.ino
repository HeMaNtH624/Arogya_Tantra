#include <Adafruit_MLX90614.h>
#include <Arduino.h>
#include <Wire.h>
#include "BluetoothSerial.h"

BluetoothSerial SerialBT;
Adafruit_MLX90614 mlx = Adafruit_MLX90614();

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

  pinMode(2, OUTPUT); // For connection indicator LED

  Wire.begin(21, 22); // SDA = 21, SCL = 22
  if (!mlx.begin(0x5A, &Wire)) {
    SerialBT.println("MLX90614 not found. Check wiring.");
    Serial.println("MLX90614 not found. Check wiring.");
    while (1);
  }

  SerialBT.println("Ready");
  Serial.println("Ready");
}

void loop() {
  while (SerialBT.available() > 0) {
    incomingByte = SerialBT.read();
    Serial.println("Command: " + String(incomingByte));
  }

  if (incomingByte == 52) { // Command '4'
    // Progress from 0 to 100 once
    for (int i = 0; i <= 100; i += 20) {
      String progressMsg = "p=" + String(i);
      Serial.println(progressMsg);
      SerialBT.println(progressMsg);
      delay(300);
    }

    // Print temperature after progress is complete
    String tempF = String(mlx.readObjectTempF()) + ";";
    Serial.print(tempF);
    SerialBT.print(tempF);

    // Reset command so loop doesn't repeat until next input
    incomingByte = 0;
  }
}
