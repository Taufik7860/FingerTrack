#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Adafruit_Fingerprint.h>
#include <Firebase_ESP_Client.h>

#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

/* ============ WIFI ============ */
const char* ssid = "OPPO F19s";        // <-- change if needed
const char* password = "123456789@"; 
const String ADMIN_PASS = "123456";   // Admin PIN for enrollment
 // <-- change if needed

/* ============ FIREBASE ============ */
#define API_KEY "AIzaSyCrZnwqTJiTP7YHaRWzlkUPp4NiPfM0GJU"
#define DATABASE_URL "https://fingerprintdoorlock-b7eb8-default-rtdb.asia-southeast1.firebasedatabase.app"

/* ============ TIME ============ */
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 19800;   // IST
const int daylightOffset_sec = 0;

/* ============ TFT ============ */
#define TFT_CS   5
#define TFT_DC   21
#define TFT_RST  4
#define TFT_BL   15

Adafruit_ILI9341 tft(TFT_CS, TFT_DC, TFT_RST);

/* ============ FINGERPRINT ============ */
HardwareSerial serialPort(2);
Adafruit_Fingerprint finger(&serialPort);

/* ============ FIREBASE OBJECTS ============ */
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

/* ============ STUDENT DATA ============ */
struct Student {
  String name;
  bool present;
  String date;
  String time;
};

Student students[128];


int cursorY = 0;

void printBoth(String msg) {
  Serial.println(msg);
  tft.setCursor(0, cursorY);
  tft.println(msg);
  cursorY += 16;
  if (cursorY > 300) {
    tft.fillScreen(ILI9341_BLACK);
    cursorY = 0;
  }
}

/* ======= FUNCTION DECLARATIONS ======= */
uint8_t readNumber();
String readString();
void connectWiFi();
void showMenu();
void enrollFingerprint(uint8_t id);
void verifyFingerprint();
void showAttendance();
void getDateTime(String &d, String &t);
void uploadAttendanceToFirebase(uint8_t id);

/* ================= SETUP ================= */
void setup() {
  Serial.begin(9600);
  delay(200);

  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);

  printBoth("BIOMETRIC ATTENDANCE");

  connectWiFi();
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  auth.user.email = "esp32device@project.com";
  auth.user.password = "esp0000";

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  printBoth("Firebase Ready");

  serialPort.begin(57600, SERIAL_8N1, 16, 17);
  finger.begin(57600);

  if (!finger.verifyPassword()) {
    printBoth("Fingerprint NOT found");
    while (1);
  }

  printBoth("Fingerprint Ready");
  showMenu();
}

/* ================= LOOP ================= */
void loop() {
  if (Serial.available()) {

    char choice = Serial.read();
    Serial.readStringUntil('\n');   // clear buffer

  if (choice == '1') {

  printBoth("ADMIN PIN Required:");
  String pin = readString();

  if (pin != ADMIN_PASS) {
    printBoth("Access Denied!");
    return;
  }

  printBoth("Access Granted");

  printBoth("Enter Student ID:");
  uint8_t id = readNumber();

  if (id >= 128) {
    printBoth("Invalid ID (0-127)");
    return;
  }

  printBoth("Enter Student Name:");
  students[id].name = readString();
  students[id].present = false;

  enrollFingerprint(id);
}

    else if (choice == '2') {
      verifyFingerprint();
    }
    else if (choice == '3') {
      showAttendance();
    }

    showMenu();
  }
}

/* ================= IMPROVED WIFI (FIXES INIT ERROR) ================= */
void connectWiFi() {
  printBoth("Connecting WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  WiFi.begin(ssid, password);

  int attempt = 0;
  while (WiFi.status() != WL_CONNECTED && attempt < 20) {
    delay(500);
    printBoth("...");
    attempt++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    printBoth("WiFi Connected");
    printBoth(WiFi.localIP().toString());
  } else {
    printBoth("WiFi FAILED!");
  }
}

/* ================= MENU ================= */
void showMenu() {
  printBoth("----------------");
  printBoth("1. Enroll");
  printBoth("2. Verify");
  printBoth("3. Attendance");
  printBoth("----------------");
}

/* ================= INPUT ================= */
uint8_t readNumber() {
  while (!Serial.available());
  String s = Serial.readStringUntil('\n');
  s.trim();
  return s.toInt();
}

String readString() {
  while (!Serial.available());
  String s = Serial.readStringUntil('\n');
  s.trim();
  return s;
}

/* ================= DATE & TIME ================= */
void getDateTime(String &d, String &t) {
  struct tm timeinfo;
  getLocalTime(&timeinfo);
  char db[20], tb[20];
  strftime(db, sizeof(db), "%d-%m-%Y", &timeinfo);
  strftime(tb, sizeof(tb), "%H:%M:%S", &timeinfo);
  d = db;
  t = tb;
}

/* ================= ENROLL ================= */
void enrollFingerprint(uint8_t id) {
  int p = -1;
  printBoth("Enrolling ID " + String(id));
  printBoth("Name: " + students[id].name);
  printBoth("Place finger...");

  while (p != FINGERPRINT_OK) p = finger.getImage();
  finger.image2Tz(1);

  printBoth("Remove finger");
  delay(2000);
  while (finger.getImage() != FINGERPRINT_NOFINGER);

  printBoth("Place same finger");
  while (finger.getImage() != FINGERPRINT_OK);
  finger.image2Tz(2);
  finger.createModel();

  if (finger.storeModel(id) == FINGERPRINT_OK)
    printBoth("Enroll Success");
  else
    printBoth("Enroll Failed");
}

/* ================= VERIFY ================= */
void verifyFingerprint() {
  printBoth("Place finger...");
  int p = -1;
  while (p != FINGERPRINT_OK) p = finger.getImage();
  finger.image2Tz();
  p = finger.fingerFastSearch();

  if (p == FINGERPRINT_OK) {
    uint8_t id = finger.fingerID;
    getDateTime(students[id].date, students[id].time);
    students[id].present = true;

    printBoth("MATCHED");
    printBoth("ID: " + String(id));
    printBoth("Name: " + students[id].name);
    printBoth(students[id].date + " " + students[id].time);

    uploadAttendanceToFirebase(id);
  }
  else {
    printBoth("Fingerprint NOT MATCH");
  }
}

/* ========== FIREBASE UPLOAD (NEW DAY = NEW FOLDER) ========== */
void uploadAttendanceToFirebase(uint8_t id) {

  String dateFolder = students[id].date;
  String basePath = "/attendance/" + dateFolder +
                    "/ID_" + String(id) +
                    "/record";

  // ✅ Check if IN time exists
  if (Firebase.RTDB.getString(&fbdo, basePath + "/in_time")) {

    // ✅ IN exists → Now check if OUT already exists
    if (Firebase.RTDB.getString(&fbdo, basePath + "/out_time")) {

      // ✅ OUT already marked → Ignore further scans
      printBoth("OUT already marked!");
      return;
    }

    // ✅ OUT does not exist → Mark OUT now
    if (Firebase.RTDB.setString(&fbdo,
        basePath + "/out_time",
        students[id].time)) {

      printBoth("OUT Time Marked");
    } else {
      printBoth("Firebase OUT FAIL");
      printBoth(fbdo.errorReason());
    }

  } 
  else {

    // ✅ First scan → Mark IN
    FirebaseJson json;
    json.set("name", students[id].name);
    json.set("student_id", id);
    json.set("date", students[id].date);
    json.set("in_time", students[id].time);

    if (Firebase.RTDB.setJSON(&fbdo, basePath, &json)) {
      printBoth("IN Time Marked");
    } else {
      printBoth("Firebase IN FAIL");
      printBoth(fbdo.errorReason());
    }
  }
}


/* ================= SHOW ATTENDANCE ================= */
void showAttendance() {
  printBoth("ATTENDANCE LIST");
  for (int i = 1; i < 128; i++) {
    if (students[i].present) {
      printBoth("ID:" + String(i) + " " + students[i].name);
      printBoth(students[i].date + " " + students[i].time);
    }
  }
}
