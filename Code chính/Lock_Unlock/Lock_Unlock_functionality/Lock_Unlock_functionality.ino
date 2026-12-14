// BẢN NÀY CHƯA BAO GỒM BUZZER VÀ LOGIC ĐÓNG MỞ LÀ 1, 0 ĐỂ DEMO (ĐỢI SỬA THÀNH BÀN PHÍM VÀ VÂN TAY)
// BẢN CÓ SỬA ĐỔI SO VỚI BẢN CHỨC NĂNG CŨ: 
// 1. NẾU CHỐT MỞ MÀ KHÔNG MỞ TỦ TRONG 5S THÌ CỬA SẼ TỰ KHÓA LẠI
// 2. NẾU ĐÓNG CỬA THÌ SAU 1S KHÓA TỰ CHỐT
// 3. NẾU ĐỂ CỬA MỞ KHÔNG TRONG 10S THÌ SẼ CÓ BÁO HIỆU LÀ CẢ LED RED, GREEN ĐỀU SÁNG + BUZZER KÊU (CHƯA BỔ SUNG)
#include <ESP32Servo.h>
#define PIN_DOOR_SENSOR 19
#define PIN_SERVO_LOCK 18
#define PIN_LED_RED 2
#define PIN_LED_GREEN 15

// event handling: fixed duration
#define AUTO_LOCK 5000
#define RELOCK 1000
#define OPEN_ALARM 10000

//door
unsigned long doorOpenTime = 0;
unsigned long doorCloseTime = 0;
unsigned long unlockTime = 0;

//Sensor
#define DEBOUNCE 50
unsigned long debounceTime = 0;
int lastReading = LOW;
int doorState = LOW;

//servo
#define ANGLE_LOCK 90
#define ANGLE_UNLOCK 0

// alarm
bool alarmActive = false;

void updateSensor(){
  int isReading = digitalRead(PIN_DOOR_SENSOR);

  if(isReading != lastReading){
    debounceTime = millis();
    lastReading = isReading;
  }

  if(millis() - debounceTime >= DEBOUNCE){
    if(doorState != isReading){
      doorState = isReading;
      if(doorState == HIGH){
        doorOpenTime = millis();
        Serial.println("Door Opened");
        digitalWrite(PIN_LED_RED, HIGH);
        digitalWrite(PIN_LED_GREEN, LOW);
        alarmActive = false;
      }
      else{
        doorCloseTime = millis();
        Serial.println("Door Closed");
        digitalWrite(PIN_LED_GREEN, HIGH);
        digitalWrite(PIN_LED_RED, LOW);
        alarmActive = false;
      }
    }
  }
}

enum lockState{
  STATE_LOCK,
  STATE_WAITING_TO_OPEN,
  STATE_DOOR_OPEN,
  STATE_WAITING_TO_RELOCK,
};

lockState Locker = STATE_LOCK;
Servo lockServo;

// Servo's job
void lockDoor(){
  lockServo.write(ANGLE_LOCK);
  Locker = STATE_LOCK;
  Serial.println("Servo Locked");
}

void unlockDoor(){
  lockServo.write(ANGLE_UNLOCK);
  unlockTime = millis();
  if(doorState == HIGH){
    Locker = STATE_DOOR_OPEN;
  }
  else {
    Locker = STATE_WAITING_TO_OPEN; 
   }
  Serial.println("Servo Unlocked");
}

// Update logic
void updateLogic(){
  switch(Locker){
    // case 1
    case STATE_LOCK :
    break;

    // case 2
    case STATE_WAITING_TO_OPEN :
    if(doorState == HIGH){
      Locker = STATE_DOOR_OPEN;
    }
    else if(millis() - unlockTime >= AUTO_LOCK){
        Serial.println("Door is not opened: 5 secs before relock");
        lockDoor();
    }
    break;

    // case 3
    case STATE_DOOR_OPEN :
    if(doorState == LOW){
      Locker = STATE_WAITING_TO_RELOCK;
    }
    break;

    // case 4
    case STATE_WAITING_TO_RELOCK :
    if(doorState == HIGH){
      Locker = STATE_DOOR_OPEN;
    }
    else if(millis() - doorCloseTime >= RELOCK){
      Serial.println("Over 1 sec: Door Locked");
      lockDoor();
    }
    break;
  }
}

// báo hiệu cửa chưa đóng
void Alarm(){
  // cho thêm buzzer vào đây
  if(doorState == HIGH && !alarmActive)
  if(millis() - doorOpenTime >= OPEN_ALARM){
    Serial.println("Door is not locked : both leds are on");
    digitalWrite(PIN_LED_GREEN, HIGH);
    alarmActive = true;
  }
}

void setup(){
  Serial.begin(9600);
  lockServo.attach(PIN_SERVO_LOCK);
  pinMode(PIN_DOOR_SENSOR, INPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);

  doorState = digitalRead(PIN_DOOR_SENSOR);
  lastReading = doorState;

  if(doorState == HIGH){
    doorOpenTime = millis();
    digitalWrite(PIN_LED_RED, HIGH);
    unlockDoor();
  }
  else {
    digitalWrite(PIN_LED_GREEN, HIGH);
    lockDoor();
  }
}

void loop(){
  // đợi sủa bằng vân tay và bàn phím 4x4
  if(Serial.available() > 0){
    char cmd = Serial.read();
  if(cmd == '1') unlockDoor();
  else if (cmd == '0'){
    if(doorState == HIGH) {
      Serial.println("Can not lock the door when it is opened");
    }
    else{
      lockDoor();
    }
  }
  }
  updateSensor();
  updateLogic();
  Alarm();
}