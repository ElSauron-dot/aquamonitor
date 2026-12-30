#include <SoftwareSerial.h>
#include <Servo.h>

// --- Pin Tanımlamaları ---
const int tdsPin = A0;
const int turbPin = A3;
const int levelPin = 4;
const int relay1Pin = 8;
const int relay2Pin = 7;
const int servo1Pin = 9;
const int servo2Pin = 10;

SoftwareSerial btSerial(2, 3); // RX=D2 (HC-06 TXD), TX=D3 (HC-06 RXD)

Servo servo1;
Servo servo2;

bool relay1On = false, relay2On = false;
bool servo1On = false, servo2On = false;

unsigned long lastSendTime = 0;
const unsigned long sendInterval = 1000;

// Gürültüyü azaltmak için 10 örnek ortalaması
int readAverage(int pin) {
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(pin);
    delay(2);
  }
  return sum / 10;
}

// Servo sadece hareket ederken bağlı kalır (titremeyi önler)
void moveServo(Servo &servo, int pin, int angle) {
  servo.attach(pin);
  servo.write(angle);
  delay(500);
  servo.detach();
}

// Röleler LOW ile çeker
void setRelay(int pin, bool &state, bool on) {
  state = on;
  digitalWrite(pin, on ? LOW : HIGH);
}

// tds,bulaniklik,seviye,role1,role2,servo1,servo2
void sendData() {
  btSerial.print(readAverage(tdsPin));   btSerial.print(',');
  btSerial.print(readAverage(turbPin));  btSerial.print(',');
  btSerial.print(digitalRead(levelPin)); btSerial.print(',');
  btSerial.print(relay1On);              btSerial.print(',');
  btSerial.print(relay2On);              btSerial.print(',');
  btSerial.print(servo1On);              btSerial.print(',');
  btSerial.println(servo2On);
  lastSendTime = millis();
}

void setup() {
  btSerial.begin(9600);

  pinMode(levelPin, INPUT);
  // Açılışta röle tıklamasın diye önce HIGH, sonra OUTPUT
  digitalWrite(relay1Pin, HIGH);
  digitalWrite(relay2Pin, HIGH);
  pinMode(relay1Pin, OUTPUT);
  pinMode(relay2Pin, OUTPUT);

  moveServo(servo1, servo1Pin, 0);
  moveServo(servo2, servo2Pin, 0);
}

void loop() {
  if (btSerial.available()) {
    char cmd = btSerial.read();
    bool known = true;

    switch (cmd) {
      case 'A': setRelay(relay1Pin, relay1On, true); break;
      case 'B': setRelay(relay1Pin, relay1On, false); break;
      case 'C': setRelay(relay2Pin, relay2On, true); break;
      case 'D': setRelay(relay2Pin, relay2On, false); break;
      case 'E': moveServo(servo1, servo1Pin, 90); servo1On = true; break;
      case 'F': moveServo(servo1, servo1Pin, 0); servo1On = false; break;
      case 'G': moveServo(servo2, servo2Pin, 90); servo2On = true; break;
      case 'H': moveServo(servo2, servo2Pin, 0); servo2On = false; break;
      default: known = false;
    }

    if (known) sendData(); // durumu hemen bildir
  }

  if (millis() - lastSendTime >= sendInterval) sendData();
}
