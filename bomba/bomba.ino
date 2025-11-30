#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SPI.h>
#include <MFRC522.h>

// === LCD I2C ===
LiquidCrystal_I2C lcd(0x27, 16, 2);  // Cambiar a 0x3F si tu módulo usa esa dirección

// === Pines RFID ===
#define SS_PIN 10
#define RST_PIN 5
MFRC522 rfid(SS_PIN, RST_PIN);

// === Pines Botones ===
const int btnPower = 6;
const int btnArm = 7;
const int btnStart = 8;
const int btnDeactivate = 9;

// === LEDs ===
const int ledGreen = A0;
const int ledYellow = A1;
const int ledRed = A2;

// === Buzzer ===
const int buzzer = A3;

// === UIDs === (cámbialos si tienes otros)
byte uid_armar[] = {0xBD, 0x97, 0xAF, 0x02};
byte uid_desactivar[] = {0xD7, 0xCF, 0x2B, 0x03};
byte uid_size = 4;

// === Variables ===
bool powerOn = false;
bool armed = false;
bool counting = false;
bool deactivated = false;
bool esperandoTarjeta = false;

int countdown = 15;

void setup() {
  lcd.init();
  lcd.backlight();
  lcd.print("Sistema Apagado");

  pinMode(btnPower, INPUT_PULLUP);
  pinMode(btnArm, INPUT_PULLUP);
  pinMode(btnStart, INPUT_PULLUP);
  pinMode(btnDeactivate, INPUT_PULLUP);

  pinMode(ledGreen, OUTPUT);
  pinMode(ledYellow, OUTPUT);
  pinMode(ledRed, OUTPUT);
  pinMode(buzzer, OUTPUT);

  SPI.begin();
  rfid.PCD_Init();
}

void loop() {

  // === Encendido ===
  if (digitalRead(btnPower) == LOW && !powerOn) {
    powerOn = true;
    lcd.clear();
    lcd.print("Sistema Encendido");
    delay(700);
  }

  // === Armar con tarjeta RFID ===
  if (powerOn && !armed) {
    lcd.setCursor(0, 1);
    lcd.print("Aprox. Tarjeta   ");

    if (leerTarjeta(uid_armar)) {
      armed = true;
      lcd.clear();
      lcd.print("Bomba ARMADA!");
      delay(1000);
    }
  }

  // === Iniciar conteo ===
  if (armed && !counting && digitalRead(btnStart) == LOW) {
    counting = true;
    lcd.clear();
  }

  // === Botón de desactivar (NO detiene tiempo) ===
  if (counting && digitalRead(btnDeactivate) == LOW) {
    esperandoTarjeta = true;
  }

  // === Si ya presionó el botón, intentar leer tarjeta correcta ===
  if (esperandoTarjeta && leerTarjeta(uid_desactivar)) {
    desactivarBomba();
    return;
  }

  // === Conteo regresivo ===
  if (counting && !deactivated) {

    for (int i = countdown; i >= 0; i--) {

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Tiempo: ");
      lcd.print(i);
      lcd.print("s");

      // Segunda línea → mensaje estable si está en modo desactivación
      lcd.setCursor(0, 1);

      if (esperandoTarjeta) {
        lcd.print("Pase Tarj. Desac");
      } else {
        lcd.print("                "); // Limpia solo la 2da línea
      }

      // Buzzer dependiendo del tiempo
      beepSegunTiempo(i);

      // LEDs según tiempo
      if (i > 10)
        parpadear(ledGreen);
      else if (i > 3)
        parpadear(ledYellow);
      else
        parpadear(ledRed);

      // Intentar desactivar con tarjeta correcta
      if (leerTarjeta(uid_desactivar)) {
        desactivarBomba();
        return;
      }

      delay(850);
    }

    // === Explota ===
    lcd.clear();
    lcd.print("!!! BOOM !!!");
    digitalWrite(ledRed, HIGH);
    tone(buzzer, 200, 2000);
    delay(3000);
    apagarLeds();

    resetSistema();
  }
}

// =========================
// ===  FUNCIONES  ========
// =========================

bool leerTarjeta(byte uidObjetivo[]) {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial())
    return false;

  bool igual = true;
  for (byte i = 0; i < uid_size; i++) {
    if (rfid.uid.uidByte[i] != uidObjetivo[i]) {
      igual = false;
      break;
    }
  }

  rfid.PICC_HaltA();
  return igual;
}

void desactivarBomba() {
  deactivated = true;
  counting = false;
  lcd.clear();
  lcd.print("DESACTIVADA");
  apagarLeds();
  noTone(buzzer);
  delay(2000);
  resetSistema();
}

void resetSistema() {
  armed = false;
  deactivated = false;
  powerOn = false;
  esperandoTarjeta = false;
  countdown = 15;
  lcd.clear();
  lcd.print("Sistema Apagado");
}

void parpadear(int led) {
  digitalWrite(led, HIGH);
  delay(100);
  digitalWrite(led, LOW);
  delay(100);
}

// === Buzzer aumenta velocidad según tiempo ===
void beepSegunTiempo(int t) {
  if (t > 10) {
    tone(buzzer, 1000, 100);
    delay(200);
  } 
  else if (t > 3) {
    tone(buzzer, 1200, 80);
    delay(120);
  } 
  else {
    tone(buzzer, 1500, 60);
    delay(60);
  }
}

void apagarLeds() {
  digitalWrite(ledGreen, LOW);
  digitalWrite(ledYellow, LOW);
  digitalWrite(ledRed, LOW);
}
