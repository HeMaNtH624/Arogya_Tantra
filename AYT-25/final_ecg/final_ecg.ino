#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

const int ECGPin = 34;
byte sntmsg[6];   
int value = 0;
int index1 = 1;

void setup() {

  Serial.begin(115200);
  SerialBT.begin("AYT-22");
  Serial.println("Bluetooth ECG sending...");

  analogReadResolution(10); // Use full 10-bit resolution
  sntmsg[0] = 0xFF;  // Sync byte
}

void loop() {
  value = analogRead(ECGPin);

  switch (index1) {
    case 1:
      sntmsg[1] = (byte)(value >> 2);
      sntmsg[2] = (byte)(value << 6);
      index1++;
      break;

    case 2:
      bitWrite(sntmsg[2], 5, bitRead(value, 9));
      bitWrite(sntmsg[2], 4, bitRead(value, 8));
      bitWrite(sntmsg[2], 3, bitRead(value, 7));
      bitWrite(sntmsg[2], 2, bitRead(value, 6));
      bitWrite(sntmsg[2], 1, bitRead(value, 5));
      bitWrite(sntmsg[2], 0, bitRead(value, 4));
      sntmsg[3] = (byte)(value << 4);
      index1++;
      break;

    case 3:
      bitWrite(sntmsg[3], 3, bitRead(value, 9));
      bitWrite(sntmsg[3], 2, bitRead(value, 8));
      bitWrite(sntmsg[3], 1, bitRead(value, 7));
      bitWrite(sntmsg[3], 0, bitRead(value, 6));
      sntmsg[4] = (byte)(value << 2);
      index1++;
      break;

    case 4:
      bitWrite(sntmsg[4], 1, bitRead(value, 9));
      bitWrite(sntmsg[4], 0, bitRead(value, 8));
      sntmsg[5] = (byte)(value);
      index1 = 1;

      Serial.write(sntmsg, 6);
      SerialBT.write(sntmsg, 6);
      break;
  }

  delay(2);  
}
