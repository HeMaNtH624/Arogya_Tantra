#include <Wire.h>
#include "max32664.h"
#include "BluetoothSerial.h"

// I2C and sensor configuration
#define SDA_PIN 21
#define SCL_PIN 26
#define RESET_PIN 4
#define MFIO_PIN 5
#define RAWDATA_BUFFLEN 250

max32664 MAX32664(RESET_PIN, MFIO_PIN, RAWDATA_BUFFLEN);
bool bpmFlag = false;

BluetoothSerial SerialBT;

void setup() {
  Serial.begin(115200);
  SerialBT.begin("AYT-22");  // Bluetooth name
  SerialBT.println("Bluetooth started as AYT-22");

  Wire.begin(SDA_PIN, SCL_PIN);  // Use Wire for MAX32664
  loadAlgomodeParameters();

  int result = MAX32664.hubBegin();
  if (result == CMD_SUCCESS) {
    Serial.println("MAX32664 started successfully.");
    SerialBT.println("MAX32664 started successfully.");
  } else {
    while (1) {
      Serial.println("Failed to start MAX32664. Check wiring.");
      SerialBT.println("Failed to start MAX32664. Check wiring.");
      delay(5000);
    }
  }
}

void loop() {
  if (!bpmFlag) {
    bool ret = MAX32664.startBPTcalibration();
    uint8_t bpStatus = MAX32664.readCalibSamples();

    while (bpStatus != 2 && (MAX32664.max32664Output.progress != 100)) {
      bpStatus = MAX32664.readCalibSamples();
      delay(1000);
      String progressMsg = "Progress: " + String(MAX32664.max32664Output.progress);
      Serial.println(progressMsg);
      SerialBT.println(progressMsg);

      if (bpStatus == 5) {
        ret = false;
        break;
      }
    }

    while (!ret) {
      Serial.println("Calibration failed. Retrying...");
      SerialBT.println("Calibration failed. Retrying...");
      delay(10000);
    }

    ret = MAX32664.configAlgoInEstimationMode();
    while (!ret) {
      Serial.println("Failed to enter estimation mode. Retrying...");
      SerialBT.println("Failed to enter estimation mode. Retrying...");
      ret = MAX32664.configAlgoInEstimationMode();
      delay(10000);
    }

    bpmFlag = true;
  }

  uint8_t num_samples = MAX32664.readSamples();
  if (num_samples) {
    String data = String(MAX32664.max32664Output.sys) + "!" +
                  String(MAX32664.max32664Output.dia) + "!" +
                  String(MAX32664.max32664Output.hr) + "!" +
                  String((int)MAX32664.max32664Output.spo2);
    Serial.println(data);
    SerialBT.println(data);
  }

  delay(100);
}

void loadAlgomodeParameters() {
  algomodeInitialiser algoParameters;

  algoParameters.calibValSys[0] = 120;
  algoParameters.calibValSys[1] = 122;
  algoParameters.calibValSys[2] = 125;

  algoParameters.calibValDia[0] = 80;
  algoParameters.calibValDia[1] = 81;
  algoParameters.calibValDia[2] = 82;

  algoParameters.spo2CalibCoefA = 1.5958422;
  algoParameters.spo2CalibCoefB = -34.659664;
  algoParameters.spo2CalibCoefC = 112.68987;

  MAX32664.loadAlgorithmParameters(&algoParameters);
}
