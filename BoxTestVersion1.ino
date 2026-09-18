#include <Keypad.h>

// Relay
#define RELAY1 23   // Locker 1 - Small
#define RELAY2 22   // Locker 2 - Medium
#define RELAY3 21   // Locker 3 - Large

// Keypad 4x4
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

byte rowPins[ROWS] = {13, 12, 14, 27};
byte colPins[COLS] = {26, 25, 33, 32};

Keypad keypad = Keypad(
  makeKeymap(keys),
  rowPins,
  colPins,
  ROWS,
  COLS
);

// Unlock function
void openLocker(int relayPin, int lockerNumber) {

  Serial.print("Opening Locker ");
  Serial.println(lockerNumber);

  // HW-316 Active LOW
  digitalWrite(relayPin, LOW);

  // จ่ายไฟให้กลอน 0.5 วินาที
  delay(500);

  digitalWrite(relayPin, HIGH);

  Serial.println("Lock OFF");
}

// Setup
void setup() {

  Serial.begin(115200);

  pinMode(RELAY1, OUTPUT);
  pinMode(RELAY2, OUTPUT);
  pinMode(RELAY3, OUTPUT);

  // ปิด Relay ทั้งหมดก่อน
  digitalWrite(RELAY1, HIGH);
  digitalWrite(RELAY2, HIGH);
  digitalWrite(RELAY3, HIGH);

  Serial.println("Smart Locker Test");
  Serial.println("-----------------");
  Serial.println("Press 1 = Locker 1");
  Serial.println("Press 2 = Locker 2");
  Serial.println("Press 3 = Locker 3");
}

// Loop
void loop() {

  char key = keypad.getKey();

  if (key) {

    Serial.print("Key pressed: ");
    Serial.println(key);

    if (key == '1') {
      openLocker(RELAY1, 1);
    }

    else if (key == '2') {
      openLocker(RELAY2, 2);
    }

    else if (key == '3') {
      openLocker(RELAY3, 3);
    }
  }
}