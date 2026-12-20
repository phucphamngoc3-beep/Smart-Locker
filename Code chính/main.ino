// Chia file đọc khó hơn nên tôi bỏ cuộc
// Tôi chưa xóa serial trong code để debug khi lắp 
//--------------------Khai báo các thư viện------------------------
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Keypad.h>
#include <Adafruit_Fingerprint.h>
#include <ESP32Servo.h>
#include <Preferences.h>
//--------------------Khai báo các file header----------------------
#include "QuyUoc.h"

// ------------------------ Các đối tượng -------------------------
Adafruit_SSD1306 display(128, 64, &Wire, -1);
Preferences prefs;
Servo servo;
HardwareSerial fpSerial(2);
Adafruit_Fingerprint finger(&fpSerial);
bool fpOk = false;

char KEYS[4][4] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte ROW_PINS[4] = {32, 33, 25, 26};
byte COL_PINS[4] = {27, 14, 13, 4};
Keypad keypad = Keypad(makeKeymap(KEYS), ROW_PINS, COL_PINS, 4, 4);

// ------------------------ Trạng thái của tủ -----------------------
lockstate  tuState = S_EMPTY;
String     tuMssv;               // MSSV 
String     tuPin;                // PIN
lockchoice tuAuth = PT_PIN;

// Cửa
bool     doorOpen = false;
uint32_t doorChanged = 0;
// Lượt gửi đồ
bool     seenOpen = false;       // đã thấy cửa mở chưa
uint32_t depositStart = 0;
// Chốt servo
bool     unlocked = false;
bool     lockSeenOpen = false;
uint32_t unlockedAt = 0;
uint32_t unlockTimeout = 0;

// ======================= HÀM PHỤ =======================
static inline bool inFuture(uint32_t t) { return (int32_t)(t - millis()) > 0; } // bool check thời gian hiện tại có vượt 

uint32_t beepUntil = 0, alarmUntil = 0, greenUntil = 0; // đến khi nào
void beep(uint32_t ms) {
  uint32_t t = millis() + ms;
  if (!inFuture(beepUntil) || (int32_t)(t - beepUntil) > 0) beepUntil = t;
}

bool readDoorOpen() { return digitalRead(PIN_DOOR) == HIGH; }   // MC-38: nam châm gần = LOW = cửa đóng

// ====================================== LƯU TRỮ NVS =======================
void saveTu() {
  prefs.putUChar("st", (uint8_t)tuState);
  prefs.putString("id", tuMssv);
  prefs.putString("pin", tuPin);
  prefs.putUChar("au", (uint8_t)tuAuth);
}

void clearTu() {
  tuState = S_EMPTY; tuMssv = ""; tuPin = ""; tuAuth = PT_PIN; seenOpen = false;
  prefs.remove("st"); prefs.remove("id"); prefs.remove("pin"); prefs.remove("au");
}

void restoreTu() {
  uint8_t st = prefs.getUChar("st", S_EMPTY);
  if (st == S_WAITING_TO_RELOCK || st == S_OCCUPIED) {
    tuState = S_OCCUPIED;        // mất điện giữa chừng: coi như tủ đang giữ đồ
    tuMssv  = prefs.getString("id", "");
    tuPin   = prefs.getString("pin", "");
    tuAuth  = (lockchoice)prefs.getUChar("au", PT_PIN);
  }
}

// ======================= Servo =======================
void lockDoor() { servo.write(ANGLE_LOCK); unlocked = false; }
void unlockDoor(uint32_t timeoutMs) {
  servo.write(ANGLE_UNLOCK);
  unlocked = true;
  unlockedAt = millis();
  unlockTimeout = timeoutMs;
  lockSeenOpen = doorOpen;
}

// ======================= GIAO DIỆN (biến) =======================
UiState ui = UI_IDLE, uiAfterMsg = UI_IDLE;
String inputBuf, tmpPin, curMssv;// buffer/PIN tạm thời/MSSV đang thực hiện thao tác
String msgL[3];
uint8_t wrongCount = 0;
uint32_t uiMsgUntil = 0, lastActivity = 0, lastxulyVantay = 0, lastDraw = 0;
bool redraw = true;

void enter(UiState s) { ui = s; inputBuf = ""; redraw = true; lastActivity = millis(); }

void show_ThongBao(const String& a, const String& b, const String& c, uint32_t ms, UiState next) {
  msgL[0] = a; msgL[1] = b; msgL[2] = c;
  uiMsgUntil = millis() + ms; uiAfterMsg = next;
  ui = UI_MSG; redraw = true;
}

void CancelPhien() {
  tmpPin = ""; curMssv = "";
  enter(UI_IDLE);
}

// ======================= chạy nền =======================
void CompleteGuido() {
  tuState = S_OCCUPIED;
  saveTu();
  greenUntil = millis() + 3000;
  beep(150);
  if (ui == UI_IDLE && inputBuf.length() == 0)
    show_ThongBao("Da luu do", "Cam on ban!", "", 2000, UI_IDLE);
}

void CancelGuiDo() {
  if (tuAuth == PT_VANTAY && fpOk) finger.deleteModel(FP_ID);
  clearTu();
  if (ui == UI_IDLE && inputBuf.length() == 0)
    show_ThongBao("Het thoi gian", "Da huy luot gui", "", 2000, UI_IDLE);
}

void serviceDoor() {
  uint32_t now = millis();
  bool open = readDoorOpen();
  if (open != doorOpen) { doorOpen = open; doorChanged = now; } // cập nhật trạng thái tủ nếu khác
  bool closedConfirm = !doorOpen && (now - doorChanged > DEBOUNCE); // chỉ confirm khi cửa không rung / tín hiệu không bị nhiễu

  // Chốt: giữ mở đến khi cửa mở rồi đóng lại (hoặc hết thời gian chờ)
 if (unlocked) {
  if (doorOpen) lockSeenOpen = true;
  doorAlarm = doorOpen && (now - doorChanged > OPEN_ALARM);
  if (lockSeenOpen && !doorOpen && now - doorChanged >= RELOCK) lockDoor();  
  else if (!lockSeenOpen && now - unlockedAt > unlockTimeout) lockDoor();
}

  // Gửi đồ: chờ cửa chuyển từ mở sang đóng
  if (tuState == S_WAITING_TO_RELOCK) {
    if (doorOpen) seenOpen = true;
    if (seenOpen && closedConfirm) CompleteGuido();
    else if (!seenOpen && now - depositStart > UNLOCK_GUIDO) CancelGuiDo();
  }
}

void serviceLeds() {
  if (doorAlarm) {                                  // cửa mở quá lâu: hai đèn cùng sáng
    digitalWrite(PIN_LED_RED, HIGH);
    digitalWrite(PIN_LED_GREEN, HIGH);
    return;
  }
  digitalWrite(PIN_LED_RED,   tuState == S_WAITING_TO_RELOCK ? HIGH : LOW);
  digitalWrite(PIN_LED_GREEN, inFuture(greenUntil) ? HIGH : LOW);
}

void serviceBuzzer() {
  bool nhip = doorAlarm && ((millis() / 250) % 2 == 0);   // kêu ngắt quãng 0,25 s
  digitalWrite(PIN_BUZZER, (inFuture(beepUntil) || inFuture(alarmUntil) || nhip) ? HIGH : LOW);
}

void RunBackground() { serviceDoor(); serviceBuzzer(); serviceLeds(); }

// ======================= GIAO DIỆN VÂN TAY =======================
void show_PIN(const String& a, const String& b = "", const String& c = "") {
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);  display.print("DANG KY VAN TAY");
  display.drawLine(0, 10, 127, 10, WHITE);
  display.setCursor(0, 18); display.print(a);
  display.setCursor(0, 30); display.print(b);
  display.setCursor(0, 42); display.print(c);
  display.setCursor(0, 56); display.print("D = huy");
  display.display();
}

bool dangkyFail = false;

bool waitFinger(bool wantFinger, uint32_t timeoutMs) {
  uint32_t t0 = millis();
  while (millis() - t0 < timeoutMs) {
    RunBackground();
    char k = keypad.getKey();
    if (k == 'D') { dangkyFail = true; return false; }
    uint8_t p = finger.getImage();
    if (wantFinger && p == FINGERPRINT_OK) return true;
    if (!wantFinger && p == FINGERPRINT_NOFINGER) return true;
    delay(30);
  }
  return false;
}

bool dangkyFP(uint8_t id) {
  dangkyFail = false;
  uint32_t total = millis();
  for (uint8_t stage = 1; stage <= 2; stage++) {
    while (true) {
      if (millis() - total > 60000) return false;
      show_PIN("Dat ngon tay len", "cam bien (lan " + String(stage) + "/2)");
      if (!waitFinger(true, 20000)) return false;
      if (finger.image2Tz(stage) == FINGERPRINT_OK) break;
      show_PIN("Loi doc van tay", "Quet lai...");
      beep(300);
      delay(800);
      if (!waitFinger(false, 5000)) return false;
    }
    if (stage == 1) {
      show_PIN("Nhac tay ra...");
      if (!waitFinger(false, 10000)) return false;
    }
  }
  if (finger.createModel() != FINGERPRINT_OK) { show_PIN("Hai lan quet", "khong khop"); delay(1200); return false; }
  if (finger.storeModel(id) != FINGERPRINT_OK) { show_PIN("Luu mau that bai"); delay(1200); return false; }
  show_PIN("Dang ky thanh cong");
  delay(1000);
  return true;
}

// ======================= Chức năng mở khóa =======================
void startGuido(lockchoice auth, const String& pin) {
  tuMssv = curMssv; tuPin = pin; tuAuth = auth;
  tuState = S_WAITING_TO_RELOCK;
  seenOpen = doorOpen;
  depositStart = millis();
  saveTu();
  if (doorOpen) {
    show_ThongBao("Cua dang mo", "Kiem tra ngan trong", "roi dat do, dong cua", 3500, UI_IDLE);
  } else {
    unlockDoor(UNLOCK_GUIDO);
    show_ThongBao("Tu da mo", "Dat do va dong cua", "(den LED do)", 3500, UI_IDLE);
  }
}

void doTraTu() {
  if (tuAuth == PT_VANTAY && fpOk) finger.deleteModel(FP_ID);
  clearTu();                       // xóa ngay dữ liệu lượt gửi
  unlockDoor(UNLOCK_LAYDO);
  beep(150);
  show_ThongBao("Tu da mo", "Lay do cua ban", "", 3000, UI_IDLE);
}

void EnterMSSV() {
  size_t len = inputBuf.length();
  if (len < MSSV_MIN_LEN || len > MSSV_MAX_LEN) {
    beep(300);
    show_ThongBao("MSSV khong hop le", "Vui long nhap lai", "", 1500, UI_IDLE);
    return;
  }
  curMssv = inputBuf;

  if (tuState == S_EMPTY) {                       // NHÁNH 1: GỬI ĐỒ
    enter(UI_PICK_SECURITY);
    return;
  }
  if (tuMssv == curMssv) {                        // NHÁNH 2: LẤY ĐỒ
    if (tuState == S_WAITING_TO_RELOCK) {
      show_ThongBao("Tu dang xu ly", "Hay dong cua tu", "", 2000, UI_IDLE);
      return;
    }
    wrongCount = 0;
    enter(tuAuth == PT_PIN ? UI_RETRY_PIN : UI_RETRY_FP);
    return;
  }
  beep(300);                                      // tủ đang có người khác dùng
  show_ThongBao("Het ngan trong", "Vui long quay lai sau", "", 2000, UI_IDLE);
}

void EnterPIN() {
  size_t len = inputBuf.length();
  if (ui == UI_NEW_PIN1) {
    if (len != PIN_LEN) { beep(300); show_ThongBao("PIN phai co", "dung 6 chu so", "", 1500, UI_NEW_PIN1); return; }
    tmpPin = inputBuf;
    enter(UI_NEW_PIN2);
  } else if (ui == UI_NEW_PIN2) {
    if (inputBuf == tmpPin) startGuido(PT_PIN, tmpPin);
    else { beep(300); show_ThongBao("PIN khong khop", "Nhap lai tu dau", "", 1500, UI_NEW_PIN1); }
  } else if (ui == UI_RETRY_PIN) {
    if (inputBuf == tuPin) { doTraTu(); return; }
    wrongCount++;
    if (wrongCount >= SAI_MAX_PIN) {
      alarmUntil = millis() + TIME_ALARM;           // còi báo động 5 giây
      show_ThongBao("CANH BAO!", "Sai PIN 5 lan", "Huy phien", TIME_ALARM, UI_IDLE);
    } else {
      beep(300);
      show_ThongBao("Sai PIN", "Lan " + String(wrongCount) + "/" + String(SAI_MAX_PIN), "", 1200, UI_RETRY_PIN);
    }
  }
}

void xulyVantay() {
  if (!fpOk) return;
  if (millis() - lastxulyVantay < 150) return;
  lastxulyVantay = millis();
  if (finger.getImage() != FINGERPRINT_OK) return;
  if (finger.image2Tz() != FINGERPRINT_OK) return;
  uint8_t r = finger.fingerFastSearch();
  if (r == FINGERPRINT_OK && finger.fingerID == FP_ID) { doTraTu(); return; }
  if (r == FINGERPRINT_OK || r == FINGERPRINT_NOTFOUND) {
    wrongCount++;
    beep(300);
    if (wrongCount >= SAI_MAX_FP) show_ThongBao("Sai van tay 3 lan", "Huy phien", "", 2000, UI_IDLE);
    else show_ThongBao("Van tay khong dung", "Thu lai " + String(wrongCount) + "/" + String(SAI_MAX_FP), "", 1200, UI_RETRY_FP);
  }
}

// ======================= XỬ LÝ PHÍM =======================
void NhapKey(char k) {
  switch (ui) {
    case UI_IDLE:
      if (isdigit(k)) { if (inputBuf.length() < MSSV_MAX_LEN) inputBuf += k; }
      else if (k == '*') { if (inputBuf.length()) inputBuf.remove(inputBuf.length() - 1); }
      else if (k == 'D') inputBuf = "";
      else if (k == '#') { EnterMSSV(); return; }
      redraw = true;
      break;

    case UI_PICK_SECURITY:
      if (k == '1') { tmpPin = ""; enter(UI_NEW_PIN1); }
      else if (k == '2') {
        if (!fpOk) { beep(300); show_ThongBao("Khong thay AS608", "Dung PIN thay the", "", 1800, UI_PICK_SECURITY); break; }
        bool ok = dangkyFP(FP_ID);
        lastActivity = millis();
        if (ok) startGuido(PT_VANTAY, "");
        else if (dangkyFail) CancelPhien();
        else { beep(300); show_ThongBao("Dang ky that bai", "Hay thu lai", "", 1500, UI_PICK_SECURITY); }
      }
      else if (k == 'D') CancelPhien();
      break;

    case UI_NEW_PIN1:
    case UI_NEW_PIN2:
    case UI_RETRY_PIN:
      if (isdigit(k)) { if (inputBuf.length() < PIN_LEN) inputBuf += k; }
      else if (k == '*') { if (inputBuf.length()) inputBuf.remove(inputBuf.length() - 1); }
      else if (k == 'D') { CancelPhien(); return; }
      else if (k == '#') { EnterPIN(); return; }
      redraw = true;
      break;

    case UI_RETRY_FP:
      if (k == 'D') CancelPhien();
      break;

    default: break;
  }
}

// ======================================== GIAO DIỆN MÀN HÌNH OLED =================================================
void header(const char* t) {
  display.setTextSize(1);
  display.setCursor(0, 0); display.print(t);
  display.drawLine(0, 10, 127, 10, WHITE);
}

String stars(size_t n) { String s; for (size_t i = 0; i < n; i++) s += '*'; return s; }

void draw() {
  redraw = false; lastDraw = millis();
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);

  switch (ui) {
    case UI_IDLE:
      header("SMART LOCKER");
      display.setCursor(0, 15); display.print("Nhap MSSV:");
      display.setTextSize(2);
      display.setCursor(0, 28); display.print(inputBuf);
      display.setTextSize(1);
      display.setCursor(0, 56); display.print(String("Tu: ") + (tuState == S_EMPTY ? "trong" : "co do") + "  #=OK *=xoa");
      break;

    case UI_MSG:
      header("THONG BAO");
      for (int i = 0; i < 3; i++) { display.setCursor(0, 18 + i * 13); display.print(msgL[i]); }
      break;

    case UI_PICK_SECURITY:
      header("GUI DO - XAC THUC");
      display.setCursor(0, 18); display.print("1: Dat ma PIN");
      display.setCursor(0, 32); display.print("2: Dang ky van tay");
      display.setCursor(0, 56); display.print("D=huy");
      break;

    case UI_NEW_PIN1:
    case UI_NEW_PIN2:
      header(ui == UI_NEW_PIN1 ? "DAT PIN MOI" : "NHAP LAI PIN");
      display.setCursor(0, 15); display.print(ui == UI_NEW_PIN1 ? "PIN 6 so:" : "Xac nhan PIN:");
      display.setTextSize(2); display.setCursor(0, 30); display.print(stars(inputBuf.length()));
      display.setTextSize(1);
      display.setCursor(0, 56); display.print("#=OK *=xoa D=huy");
      break;

    case UI_RETRY_PIN:
      header("LAY DO");
      display.setCursor(0, 15); display.print("Nhap PIN:");
      display.setTextSize(2); display.setCursor(0, 30); display.print(stars(inputBuf.length()));
      display.setTextSize(1);
      display.setCursor(0, 56); display.print("#=OK *=xoa D=huy");
      break;

    case UI_RETRY_FP:
      header("LAY DO");
      display.setCursor(0, 22); display.print("Dat ngon tay len");
      display.setCursor(0, 34); display.print("cam bien AS608...");
      display.setCursor(0, 56); display.print("D=huy");
      break;
  }
  display.display();
}

// ======================= VÒNG LẶP CHÍNH =======================
void updateUi() {
  uint32_t now = millis();
  if (ui == UI_MSG) {
    if (!inFuture(uiMsgUntil)) {
      if (uiAfterMsg == UI_IDLE) CancelPhien();
      else enter(uiAfterMsg);
    }
  } else if (ui != UI_IDLE && now - lastActivity > TIMEOUT_PHIEN) {
    CancelPhien();
  }

  if (ui == UI_RETRY_FP) xulyVantay();

  char k = keypad.getKey();
  if (k) { beep(30); lastActivity = now; NhapKey(k); }

  if (ui == UI_IDLE && now - lastDraw > 1000) redraw = true;
  if (redraw) draw();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZER, OUTPUT);    
  digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_LED_RED, OUTPUT);   
  digitalWrite(PIN_LED_RED, LOW);
  pinMode(PIN_LED_GREEN, OUTPUT); 
  digitalWrite(PIN_LED_GREEN, LOW);

  Wire.begin(PIN_SDA, PIN_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println("Khong tim thay OLED!");
  display.clearDisplay();
  display.display();

  pinMode(PIN_DOOR, INPUT_PULLUP);
  doorOpen = readDoorOpen();
  
  fpSerial.begin(57600, SERIAL_8N1, PIN_FINGER_RX, PIN_FINGER_TX);
  finger.begin(57600);
  fpOk = finger.verifyPassword();
  Serial.println(fpOk ? "AS608 OK" : "AS608 KHONG PHAN HOI");

  prefs.begin("locker", false);
  restoreTu();

  show_ThongBao("SMART LOCKER", fpOk ? "San sang" : "AS608 loi - chi PIN", "", 1500, UI_IDLE);
  beep(100);
}

void loop() {
  RunBackground(); // chạy các cảnh báo trong nền -> Tại sao: Giúp UI vẫn chạy mà không bị cần tạm dừng nếu dùng delay()
  updateUi();            
}
