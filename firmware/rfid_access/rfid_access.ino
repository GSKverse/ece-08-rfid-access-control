/*
 * RFID Door Access Control (MFRC522 + Servo Lock)
 * ------------------------------------------------
 * - Authorised card UIDs stored in EEPROM (up to 20)
 * - Master card toggles enrolment mode: scan a card to add/remove it
 * - Door auto-relocks after 5 s; 3 bad cards in a row -> 30 s lockout
 * Author: Gudipudi Sravan Kumar | MIT License
 */
#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <EEPROM.h>

const uint8_t PIN_SS = 10, PIN_RST = 9, PIN_SERVO = 3;
const uint8_t LED_OK = 5, LED_DENY = 6, PIN_BUZZ = 4;
const uint8_t MAX_CARDS = 20;
const int LOCKED_DEG = 0, OPEN_DEG = 90;
const byte MASTER_UID[4] = {0xDE, 0xAD, 0xBE, 0xEF};   // replace with your master card

MFRC522 rfid(PIN_SS, PIN_RST);
Servo lock;
bool enrolMode = false;
uint8_t failures = 0;
unsigned long lockoutUntil = 0, relockAt = 0;

// EEPROM layout: [0] = count, then 4-byte UIDs
uint8_t cardCount() { uint8_t c = EEPROM.read(0); return c > MAX_CARDS ? 0 : c; }

int findCard(const byte *uid) {
  for (uint8_t i = 0; i < cardCount(); i++) {
    bool match = true;
    for (uint8_t b = 0; b < 4; b++) if (EEPROM.read(1 + i * 4 + b) != uid[b]) match = false;
    if (match) return i;
  }
  return -1;
}

void addCard(const byte *uid) {
  uint8_t c = cardCount();
  if (c >= MAX_CARDS) return;
  for (uint8_t b = 0; b < 4; b++) EEPROM.update(1 + c * 4 + b, uid[b]);
  EEPROM.update(0, c + 1);
}

void removeCard(int idx) {
  uint8_t c = cardCount();
  for (uint8_t b = 0; b < 4; b++)                 // move last card into the gap
    EEPROM.update(1 + idx * 4 + b, EEPROM.read(1 + (c - 1) * 4 + b));
  EEPROM.update(0, c - 1);
}

void beep(uint8_t times, unsigned int hz) {
  for (uint8_t i = 0; i < times; i++) { tone(PIN_BUZZ, hz, 120); delay(180); }
}

void grant() {
  digitalWrite(LED_OK, HIGH);
  lock.write(OPEN_DEG);
  beep(1, 2200);
  relockAt = millis() + 5000;
  failures = 0;
}

void deny() {
  digitalWrite(LED_DENY, HIGH);
  beep(3, 600);
  digitalWrite(LED_DENY, LOW);
  if (++failures >= 3) { lockoutUntil = millis() + 30000; failures = 0; }
}

void setup() {
  Serial.begin(115200);
  SPI.begin();
  rfid.PCD_Init();
  lock.attach(PIN_SERVO);
  lock.write(LOCKED_DEG);
  pinMode(LED_OK, OUTPUT); pinMode(LED_DENY, OUTPUT); pinMode(PIN_BUZZ, OUTPUT);
  Serial.print(F("Cards enrolled: ")); Serial.println(cardCount());
}

void loop() {
  if (relockAt && millis() > relockAt) {
    lock.write(LOCKED_DEG);
    digitalWrite(LED_OK, LOW);
    relockAt = 0;
  }
  if (millis() < lockoutUntil) { digitalWrite(LED_DENY, (millis() / 250) % 2); return; }
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  byte *uid = rfid.uid.uidByte;
  Serial.print(F("UID "));
  for (uint8_t b = 0; b < 4; b++) { Serial.print(uid[b], HEX); Serial.print(' '); }

  if (memcmp(uid, MASTER_UID, 4) == 0) {
    enrolMode = !enrolMode;
    Serial.println(enrolMode ? F("-> enrol mode ON") : F("-> enrol mode OFF"));
    beep(2, 1500);
  } else if (enrolMode) {
    int i = findCard(uid);
    if (i >= 0) { removeCard(i); Serial.println(F("-> removed")); beep(2, 800); }
    else        { addCard(uid);  Serial.println(F("-> added"));   beep(1, 1800); }
  } else if (findCard(uid) >= 0) {
    Serial.println(F("-> GRANTED"));
    grant();
  } else {
    Serial.println(F("-> DENIED"));
    deny();
  }
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
