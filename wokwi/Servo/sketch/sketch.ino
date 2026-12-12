#include <ESP32Servo.h>
#define PIN_SERVO 13
#define PIN_LED 19
#define PIN_SENSOR 18

// fixed duration
#define AUTOLOCK 5000
#define DEBOUNCE 50 
#define RELOCK_DELAY 1000
#define OPEN_ALARM 10000
//Servo
unsigned long unlockTime = 0;
#define ANGEL_LOCK 90
#define ANGEL_UNLOCK 0

//Sensor
unsigned long doorOpenTime = 0;
unsigned long doorCloseTime = 0;
unsigned long lastDebounceTime = 0;
int lastReading = LOW;
int doorState = LOW;
bool alarmActive = false;

// Locker State
enum lockState{
  STATE_LOCK, // servo: lock, door: close 
  STATE_UNLOCK_WAITING_OPEN, // servo: unlock, door: close: wait to open, if not for 5 secs - relock
  STATE_DOOR_OPEN, // servo: unlock , door: open - wait for 10 before actuate alarm
  STATE_WAITING_RELOCK // servo: unlock, door: close : wait to lock - 1sec
  // avoid: servo: lock , door: open --> break servo
};

Servo lockServo;
lockState Locker = STATE_LOCK;

void LockDoor(){
  lockServo.write(ANGEL_LOCK);
  Locker = STATE_LOCK;
  Serial.println("Da Khoa!");
}

void UnlockDoor(){
  lockServo.write(ANGEL_UNLOCK);
  unlockTime = millis();
  if(doorState == HIGH){
    Locker = STATE_DOOR_OPEN;
  }
  else {
    Locker = STATE_UNLOCK_WAITING_OPEN;
  }
  Serial.println("Da mo!");
}

void UpdateSensor(){
  int IsReading = digitalRead(PIN_SENSOR);

  if(lastReading != IsReading){
    lastDebounceTime = millis();
    lastReading = IsReading;
  }

  if(millis() - lastDebounceTime >= DEBOUNCE){
    if(doorState != IsReading){
    doorState = IsReading;
    if(doorState == HIGH){
      Serial.println("Vua mo!");
      doorOpenTime = millis();
      alarmActive = false;
    }
    else {
      Serial.println("Vua dong!");
      doorCloseTime = millis();
      alarmActive = false;
      // tat den
      digitalWrite(PIN_LED, LOW);
    }
    }
  }
}

void Updatelogic(){
  switch(Locker) {
    case STATE_LOCK:
    break;

    case STATE_UNLOCK_WAITING_OPEN:
    if(doorState == HIGH){
      Locker = STATE_DOOR_OPEN;
    }
    else{
      if(millis() - unlockTime >= AUTOLOCK){
        Serial.println("Qua 5s khong mo -> tu khoa lai!");
        LockDoor();
      }
    }
    break;

    case STATE_DOOR_OPEN:
    if(doorState == LOW){
      Locker = STATE_WAITING_RELOCK;
    }
    break;

    case STATE_WAITING_RELOCK:
    if(doorState == HIGH){
      Locker = STATE_DOOR_OPEN;
    }
    else if(millis() - doorCloseTime >= RELOCK_DELAY){
      Serial.println("Qua 1s khong mo -> tu khoa lai!");
      LockDoor();
    }
    break;
  }
}

void UpdateAlarm(){
  if(doorState == HIGH && !alarmActive){
    if(millis() - doorOpenTime >= OPEN_ALARM) {
      Serial.println("Cua chua khoa: --> led sang");
      alarmActive = true;
      digitalWrite(PIN_LED, HIGH);
    }
  }
}

void setup(){
  Serial.begin(9600);
  lockServo.attach(PIN_SERVO);
  pinMode(PIN_SENSOR, INPUT);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  doorState = digitalRead(PIN_SENSOR);
  lastReading = doorState;

  if(doorState == LOW){
    // khong tinh tgian doorCloseTime boi vi day la trang thai dong han, khong phai door: close, servo: unlock
    LockDoor();
  }
  else {
    doorOpenTime = millis();
    UnlockDoor();
  }

  Serial.println("Nhap 1 de mo tu, 0 de khoa tu");
}

void loop(){
  if(Serial.available() > 0){
    char cmd = Serial.read();
    if(cmd == '1'){
      UnlockDoor();
    }
    else if(cmd == '0'){
      if(doorState == LOW) LockDoor();
      else if(doorState == HIGH){
        Serial.println("Khong the dong khi tu dang mo");
      }
    }
  }
  UpdateSensor();
  Updatelogic();
  UpdateAlarm();
}