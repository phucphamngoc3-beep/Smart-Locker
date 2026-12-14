#include<Wire.h>
#include<Adafruit_GFX.h>
#include<Adafruit_SSD1306.h>
#include<Keypad.h>

#define PIN_LED_GREEN 17 // trong file la 15
#define PIN_LED_RED 16 // trong file la 12
#define PIN_OLED_SDA 21
#define PIN_OLED_SCL 22
#define PIN_KEYPAD_R1 32
#define PIN_KEYPAD_R2 33
#define PIN_KEYPAD_R3 25
#define PIN_KEYPAD_R4 26
#define PIN_KEYPAD_C1 27
#define PIN_KEYPAD_C2 14
#define PIN_KEYPAD_C3 13
#define PIN_KEYPAD_C4 4

Adafruit_SSD1306 display(128, 64, &Wire, -1); //

const byte ROWS = 4; //byre cho phep khai bao 8 bit
const byte COLS = 4;

char keys[ROWS][COLS] = {
 {'1', '2', '3', 'A'},
 {'4', '5', '6', 'B'},
 {'7', '8', '9', 'C'},
 {'*', '0', '#', 'D'}
};

byte rowPins[ROWS] = {PIN_KEYPAD_R1, PIN_KEYPAD_R2, PIN_KEYPAD_R3, PIN_KEYPAD_R4};
byte colPins[COLS] = {PIN_KEYPAD_C1, PIN_KEYPAD_C2, PIN_KEYPAD_C3, PIN_KEYPAD_C4};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS); //

String chuoi = "";
String password = "12345678";

void capNhatmanhinh(String thongbao){
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 5);
  display.println(thongbao);

  display.setTextSize(2);
  display.setCursor(0, 30);
  display.println(chuoi);
  display.display(); //
}

void setup(){
display.begin(SSD1306_SWITCHCAPVCC, 0x3C); //
capNhatmanhinh("Nhap ma! (*=RESET, D=DELETE, #=ENTER)");
pinMode(PIN_LED_GREEN, OUTPUT);
pinMode(PIN_LED_RED, OUTPUT);
}

void loop(){
  char key = keypad.getKey(); //
  if(key){
    if(key == '*'){
      digitalWrite(PIN_LED_GREEN, LOW);
      digitalWrite(PIN_LED_RED, LOW);
      chuoi = "";
      capNhatmanhinh("Da xoa het! Vui long nhap:");
    }
    else if(key == 'D'){
      if(chuoi.length() > 0){
        chuoi = chuoi.substring(0, chuoi.length() - 1);
      };
      digitalWrite(PIN_LED_GREEN, LOW);
      digitalWrite(PIN_LED_RED, LOW);
      capNhatmanhinh("Dang nhap ma:");
    }
    else if(key == '#'){
      if (chuoi == password){
        capNhatmanhinh("Mat khau chinh xac!"); 
        digitalWrite(PIN_LED_GREEN, HIGH);
        digitalWrite(PIN_LED_RED, LOW);
        }
      else{
        capNhatmanhinh("Mat khau khong chinh xac!"); 
      digitalWrite(PIN_LED_RED, HIGH);
      digitalWrite(PIN_LED_GREEN, LOW);
      }
    }
    else if(chuoi.length() < 8){
      chuoi += key;
      capNhatmanhinh("Dang nhap ma:");
    }
  }
}
