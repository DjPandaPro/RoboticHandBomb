#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <BluetoothSerial.h>

BluetoothSerial BT;

Adafruit_PWMServoDriver pca9685 = Adafruit_PWMServoDriver();

#define SERVOMIN 150   // Pulso mínimo
#define SERVOMAX 600   // Pulso máximo

int angulos[5]; // meñique, anular, medio, índice, pulgar

void setup() {
  Serial.begin(115200);

  // ======== Bluetooth integrado ESP32 ========
  BT.begin("ManoRobotica_ESP32");  
  Serial.println("Bluetooth listo. Empareja con: ManoRobotica_ESP32");

  // ======== PCA9685 ========
  Wire.begin(21, 22);   // I2C del ESP32

  pca9685.begin();
  pca9685.setPWMFreq(50);
  delay(500);

  // Posiciones iniciales
  angulos[0] = 0;
  angulos[1] = 0;
  angulos[2] = 0;
  angulos[3] = 180;  // índice invertido
  angulos[4] = 0;

  for (int i = 0; i < 5; i++) {
    moverServo(i, angulos[i]);
  }

  Serial.println("Sistema iniciado.");
}

void loop() {
  if (BT.available()) {   // Si llega algo por Bluetooth
    String data = BT.readStringUntil('\n');
    data.trim();

    Serial.println("Recibido BT: " + data);

    int values[5];
    int index = 0;
    int lastIndex = 0;

    // Separar valores por coma: a,b,c,d,e
    for (int i = 0; i <= data.length(); i++) {
      if (data[i] == ',' || i == data.length()) {
        values[index] = data.substring(lastIndex, i).toInt();
        lastIndex = i + 1;
        index++;
      }
    }

    // Aplicar a los servos
    for (int i = 0; i < 5; i++) {
      int angle = values[i];

      // Invertir sólo índice
      if (i == 3) {
        angle = 180 - angle;
      }

      angulos[i] = angle;
      moverServo(i, angle);
    }
  }
}

void moverServo(int num, int angle) {
  int pulso = map(angle, 0, 180, SERVOMIN, SERVOMAX);
  pca9685.setPWM(num, 0, pulso);
}
