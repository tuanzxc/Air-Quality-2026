#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include "SdsDustSensor.h"
#include "time.h"
#include <ESP_Google_Sheet_Client.h>
#include <GS_SDHelper.h>
#include <SPI.h>
#include <SD.h>
#include <DHT.h>

// ===== WIFI RESET BUTTON =====
#define RESET_WIFI_PIN 15
#define HOLD_TIME 3000

unsigned long pressStart = 0;
bool pressed = false;

// ===== GOOGLE SHEET =====
#define PROJECT_ID ""
#define CLIENT_EMAIL ""
const char PRIVATE_KEY[] PROGMEM = "-----BEGIN PRIVATE KEY-----\\n-----END PRIVATE KEY-----\n";
const char spreadsheetId[] = "";

// ===== NTP =====
const char* ntpServer = "pool.ntp.org";

// ===== SDS011 =====
HardwareSerial mySerial(2);
#define RX_PIN 16
#define TX_PIN 17
SdsDustSensor sds(mySerial, RX_PIN, TX_PIN);

// ===== DHT =====
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ===== SD =====
#define SD_CS 5

// ===== TIMER =====
unsigned long lastTime = 0;
unsigned long timerDelay = 30000;
unsigned long lastResend = 0;
unsigned long now;
unsigned long backupDelay = 5000;

// ===== DATA =====
int pm25 = 0;
int pm10 = 0;
float temperature = 0;
float humidity = 0;
int aqi;

// ===== TIME =====
String getFormattedTime() {
  struct tm timeinfo;

  if (!getLocalTime(&timeinfo)) {
    return "1970-01-01 00:00:00";
  }

  time_t rawTime = mktime(&timeinfo) + 7 * 3600;
  struct tm* adjusted = localtime(&rawTime);

  char buffer[30];
  strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", adjusted);

  return String(buffer);
}

// ===== AQI =====
int calculateAQI(float c,float cLow,float cHigh,int iLow,int iHigh){
  return round((iHigh-iLow)*(c-cLow)/(cHigh-cLow)+iLow);
}

int calcAQI_PM25(float pm25){
  if(pm25<=25) return calculateAQI(pm25,0,25,0,50);
  else if(pm25<=50) return calculateAQI(pm25,26,50,51,100);
  else if(pm25<=80) return calculateAQI(pm25,51,80,101,150);
  else if(pm25<=150) return calculateAQI(pm25,81,150,151,200);
  else if(pm25<=250) return calculateAQI(pm25,151,250,201,300);
  else if(pm25<=350) return calculateAQI(pm25,251,350,301,400);
  else return calculateAQI(pm25,351,500,401,500);
}

int calcAQI_PM10(float pm10){
  if(pm10<=50) return calculateAQI(pm10,0,50,0,50);
  else if(pm10<=150) return calculateAQI(pm10,51,150,51,100);
  else if(pm10<=250) return calculateAQI(pm10,151,250,101,150);
  else if(pm10<=350) return calculateAQI(pm10,251,350,151,200);
  else if(pm10<=420) return calculateAQI(pm10,351,420,201,300);
  else if(pm10<=500) return calculateAQI(pm10,421,500,301,400);
  else return calculateAQI(pm10,501,600,401,500);
}

// ===== SD BACKUP =====
void saveToSD(String data) {
  File file = SD.open("/unsent.csv", FILE_APPEND);
  if (file) {
    file.println(data);
    file.close();
    Serial.println("Backup: " + data);
  }
}

void resendUnsentData(){

  if (!SD.exists("/unsent.csv")) return;

  File file = SD.open("/unsent.csv");
  if (!file) {
    Serial.println("open file fail");
    return;
  }

  int sent = 0;
  int total = 0;

  while (file.available() && sent < 10) {

    String line = file.readStringUntil('\n');
    line.trim();

    if (line.isEmpty()) continue;

    int c1 = line.indexOf(',');
    int c2 = line.indexOf(',', c1+1);
    int c3 = line.indexOf(',', c2+1);
    int c4 = line.indexOf(',', c3+1);
    int c5 = line.indexOf(',', c4+1);

    if (c5 == -1) continue;

    FirebaseJson valueRange, response;

    valueRange.add("majorDimension","COLUMNS");

    // đúng thứ tự mới
    valueRange.set("values/[0]/[0]", line.substring(0, c1));        // time
    valueRange.set("values/[1]/[0]", line.substring(c1+1, c2));     // pm25
    valueRange.set("values/[2]/[0]", line.substring(c2+1, c3));     // pm10
    valueRange.set("values/[3]/[0]", line.substring(c3+1, c4));     // aqi
    valueRange.set("values/[4]/[0]", line.substring(c4+1, c5));     // temp
    valueRange.set("values/[5]/[0]", line.substring(c5+1));         // humid

    if(GSheet.values.append(&response, spreadsheetId, "Sheet2!A1", &valueRange)){
      Serial.println("Resent: " + line);
      sent++;
      total++;
    } else {
      Serial.println("Resend fail");
      break;
    }
  }

  file.close();

  // ===== XÓA DÒNG ĐÃ GỬI =====
  if (total > 0) {

    File orig = SD.open("/unsent.csv");
    File temp = SD.open("/temp.csv", FILE_WRITE);

    int skipped = 0;
    int remaining = 0;

    while (orig.available()) {

      String l = orig.readStringUntil('\n');

      if (skipped < total) {
        skipped++;
        continue;
      }

      l.trim();
      if (!l.isEmpty()) {
        temp.println(l);
        remaining++;
      }
    }

    orig.close();
    temp.close();

    SD.remove("/unsent.csv");

    if (remaining > 0) {
      SD.rename("/temp.csv", "/unsent.csv");
      Serial.printf("Resent %d lines, còn %d dòng\n", total, remaining);
    } else {
      SD.remove("/temp.csv");
      Serial.println("Resent xong → file rỗng, đã xóa");
    }
  }
}

// ===== TOKEN =====
void tokenStatusCallback(TokenInfo info){
  if(info.status==token_status_error){
    Serial.println(GSheet.getTokenError(info));
  }
}

// ===== WIFI BUTTON CHECK =====
void checkButton() {

  if (digitalRead(RESET_WIFI_PIN) == LOW) {

    if (!pressed) {
      pressed = true;
      pressStart = millis();
    }

    if (millis() - pressStart > HOLD_TIME) {
      Serial.println("Enter config mode");
      WiFiManager wm;
      wm.startConfigPortal("ESP32_Config");
    }

  } else {
    pressed = false;
  }
}

// ===== SETUP =====
void setup(){

  Serial.begin(115200);
  Serial.println("System start");

  pinMode(RESET_WIFI_PIN, INPUT_PULLUP);

  WiFiManager wm;
  wm.autoConnect("ESP32_Config");

  Serial.println("WiFi connected");

  configTime(0,0,ntpServer);

  if(!SD.begin(SD_CS)){
    Serial.println("SD error");
  }

  dht.begin();
  mySerial.begin(9600,SERIAL_8N1,RX_PIN,TX_PIN);

  GSheet.setTokenCallback(tokenStatusCallback);
  GSheet.setPrerefreshSeconds(600);
  GSheet.begin(CLIENT_EMAIL,PROJECT_ID,PRIVATE_KEY);

  Serial.println("System ready");
}

// ===== LOOP =====
void loop(){

  static WiFiManager wm;

  checkButton();

  bool ready = GSheet.ready();
  now = millis();

  if(now - lastTime > timerDelay){

    lastTime = now;

    Serial.println("----- NEW READ -----");

    PmResult pm = sds.readPm();

    humidity = dht.readHumidity();
    temperature = dht.readTemperature();

    if (isnan(humidity)) humidity = 0;
    if (isnan(temperature)) temperature = 0;

    if(pm.isOk()){
      pm25 = pm.pm25;
      pm10 = pm.pm10;

      int aqi25 = calcAQI_PM25(pm25);
      int aqi10 = calcAQI_PM10(pm10);
      aqi = max(aqi25, aqi10);
    }

    String time = getFormattedTime();
    String csvLine = time + "," + String(pm25) + "," + String(pm10) + "," + String(aqi) + "," + String(temperature) + "," + String(humidity);
    Serial.println(csvLine);

    if(WiFi.status()==WL_CONNECTED && ready){

      FirebaseJson valueRange, response;

      valueRange.add("majorDimension","COLUMNS");

      valueRange.set("values/[0]/[0]",time);
      valueRange.set("values/[1]/[0]",pm25);
      valueRange.set("values/[2]/[0]",pm10);
      valueRange.set("values/[3]/[0]",aqi);
      valueRange.set("values/[4]/[0]",temperature);
      valueRange.set("values/[5]/[0]",humidity);

      if(GSheet.values.append(&response,spreadsheetId,"Sheet2!A1",&valueRange)){
        Serial.println("Send success");
      } else {
        Serial.println("Send fail → backup");
        saveToSD(csvLine);
      }
    }
    else{
      Serial.println("Offline → backup");
      saveToSD(csvLine);
    }
  }

  if(WiFi.status()==WL_CONNECTED && ready){
    if(millis() - lastResend > 5000){
      lastResend = millis();
      resendUnsentData();
    }
  }
}