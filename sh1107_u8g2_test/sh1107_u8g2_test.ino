#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <time.h>
#include "config.h"

// 핀맵 정의
// SSD1306 0.96" (내장) : HW I2C (SDA=D5/14, SCL=D6/12)
U8G2_SSD1306_128X64_NONAME_F_HW_I2C sml(U8G2_R0, U8X8_PIN_NONE);

// SH1107 #1 1.5" (외장 왼쪽) : SW I2C (SCL=D1/5, SDA=D2/4)
U8G2_SH1107_SEEED_128X128_F_SW_I2C big(U8G2_R2, /*SCL*/ 5, /*SDA*/ 4, U8X8_PIN_NONE);

// SH1107 #2 1.5" (외장 오른쪽) : SW I2C (SCL=D7/13, SDA=D3/0)
U8G2_SH1107_SEEED_128X128_F_SW_I2C big2(U8G2_R2, /*SCL*/ 13, /*SDA*/ 0, U8X8_PIN_NONE);

// 전역 상태 변수
struct WeatherData {
  float temp = 0;
  float feels_like = 0;
  float wind_speed = 0;
  int humidity = 0;
  String description = "Loading...";
  String iconCode = "";
  bool updated = false;
} weather, busan, jeju;

unsigned long lastWeatherUpdate = 0;
const unsigned long weatherInterval = 600000; // 10분

// 날씨 아이콘 맵핑 (U8g2 내장 폰트 기준 혹은 심벌)
const char* get_weather_symbol(String code) {
  if (code == "01d") return "S"; // Sun
  if (code == "01n") return "C"; // Moon
  if (code == "02d" || code == "02n") return "A"; // Cloud-sun
  if (code.startsWith("03") || code.startsWith("04")) return "B"; // Clouds
  if (code.startsWith("09") || code.startsWith("10")) return "R"; // Rain
  if (code.startsWith("11")) return "T"; // Thunder
  if (code.startsWith("13")) return "W"; // Snow
  if (code.startsWith("50")) return "M"; // Mist
  return "?";
}

// -------------------------------------------------------------------
// [내장 0.96"] 시스템 모니터링
// -------------------------------------------------------------------
void drawSystemMonitor() {
  sml.clearBuffer();
  sml.setFont(u8g2_font_6x10_tf);
  sml.drawStr(0, 10, "SYSTEM MONITOR");
  sml.drawHLine(0, 12, 128);

  // WiFi 신호 강도 (RSSI)
  sml.setCursor(0, 25);
  int32_t rssi = WiFi.RSSI();
  sml.printf("WiFi RSSI: %d dBm", rssi);
  
  sml.setCursor(0, 36);
  sml.printf("IP: %s", WiFi.localIP().toString().c_str());

  // 리소스 정보
  uint32_t freeHeap = ESP.getFreeHeap();
  sml.setCursor(0, 48);
  sml.printf("Free RAM: %u KB", freeHeap / 1024);

  // 업타임
  uint32_t sec = millis() / 1000;
  sml.setCursor(0, 60);
  sml.printf("Uptime: %02d:%02d:%02d", (sec / 3600), (sec / 60) % 60, sec % 60);

  sml.sendBuffer();
}

// -------------------------------------------------------------------
// [외장#1 1.5"] 서울 날씨
// -------------------------------------------------------------------
void drawWeather() {
  big.clearBuffer();
  
  if (weather.updated) {
    // 큰 온도 표시 (약 20% 축소)
    big.setFont(u8g2_font_logisoso32_tf);
    char tempStr[10];
    snprintf(tempStr, sizeof(tempStr), "%.1f", weather.temp);
    big.drawStr(0, 38, tempStr);
    big.setFont(u8g2_font_helvB14_tf); 
    big.drawStr(90, 26, "C");
    big.drawCircle(86, 18, 2);

    // 날씨 아이콘 복구
    big.setFont(u8g2_font_open_iconic_weather_4x_t);
    const char* sym = get_weather_symbol(weather.iconCode);
    big.drawGlyph(85, 75, sym[0] + 64);

    // 상세 정보 (행간 2px 축소: 15px -> 13px)
    big.setFont(u8g2_font_6x12_tf);
    big.setCursor(5, 58);
    big.printf("Wind: %.1f m/s", weather.wind_speed);
    
    big.setCursor(5, 71);
    big.printf("Feels: %.1f C", weather.feels_like);

    big.setCursor(5, 84);
    big.printf("Humidity: %d%%", weather.humidity);

    big.setCursor(5, 97);
    big.print(weather.description);
    
    // Clear 아래 도트 라인 (상하 여백 2px씩 추가하여 4px로 조정)
    // 설명글 baseline(97) + 4px = 101라인
    for (int i = 0; i < 128; i += 4) {
      big.drawHLine(i, 101, 2);
    }

    // 부산 / 제주 기온 (하단) 라인(101) + 4px 여백 + 폰트 높이 감안 보정
    big.setFont(u8g2_font_6x10_tf);
    if (busan.updated && jeju.updated) {
      big.setCursor(0, 115); 
      big.printf("Busan %.1fC  Jeju %.1fC", busan.temp, jeju.temp);
    }
  } else {
    big.setFont(u8g2_font_6x10_tf);
    big.drawStr(30, 70, "Fetching weather...");
  }

  big.sendBuffer();
}

// -------------------------------------------------------------------
// [외장#2 1.5"] 세계 시간 (서울/뉴욕/런던)
// -------------------------------------------------------------------
void drawWorldClock() {
  time_t now = time(nullptr);
  struct tm *t;

  big2.clearBuffer();

  // 서울 (KST, UTC+9)
  now += 9 * 3600;
  t = gmtime(&now);

  // 년월일
  big2.setFont(u8g2_font_helvB12_tf);
  char dateBuf[32];
  snprintf(dateBuf, sizeof(dateBuf), "%04d-%02d-%02d", t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
  big2.drawStr(10, 30, dateBuf);
  
  // 날짜 아래 도트 라인
  for (int i = 10; i < 118; i += 4) {
    big2.drawHLine(i, 40, 2);
  }

  // 서울 텍스트 (가늘게)
  big2.setFont(u8g2_font_helvR14_tf);
  big2.drawStr(10, 65, "SEOUL");

  // 시간 (시:분) - 콜론 추가
  big2.setFont(u8g2_font_logisoso32_tf);
  char bufTime[16];
  snprintf(bufTime, sizeof(bufTime), "%02d:%02d", t->tm_hour, t->tm_min);
  big2.drawStr(0, 110, bufTime);

  // 초 (분의 약 60% 크기, 콜론 제거)
  big2.setFont(u8g2_font_helvR18_tf); 
  char bufS[5];
  snprintf(bufS, sizeof(bufS), "%02d", t->tm_sec);
  big2.drawStr(95, 110, bufS);

  big2.sendBuffer();
}

// -------------------------------------------------------------------
// 데이터 통신 함수
// -------------------------------------------------------------------
void fetchWeatherFor(float lat, float lon, WeatherData &data) {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = "https://api.openweathermap.org/data/2.5/weather?lat=" + String(lat) + 
               "&lon=" + String(lon) + "&appid=" + String(weather_api_key) + "&units=metric";
  if (http.begin(client, url)) {
    if (http.GET() == HTTP_CODE_OK) {
      DynamicJsonDocument doc(1024);
      deserializeJson(doc, http.getString());
      data.temp = doc["main"]["temp"];
      data.feels_like = doc["main"]["feels_like"];
      data.humidity = doc["main"]["humidity"];
      data.wind_speed = doc["wind"]["speed"];
      data.description = doc["weather"][0]["main"].as<String>();
      data.iconCode = doc["weather"][0]["icon"].as<String>();
      data.updated = true;
    }
    http.end();
  }
}

void fetchAllWeather() {
  Serial.println("Updating all weather data...");
  fetchWeatherFor(latitude, longitude, weather); // Seoul
  fetchWeatherFor(35.1796, 129.0756, busan);     // Busan
  fetchWeatherFor(33.4996, 126.5312, jeju);      // Jeju
}

void setup() {
  Serial.begin(115200);
  
  // OLED 초기화
  Wire.begin(14, 12);
  sml.begin();
  big.begin();
  big2.begin();
  
  big.setContrast(255);
  big2.setContrast(255);

  // 초기 화면 표시
  sml.clearBuffer();
  sml.setFont(u8g2_font_6x10_tf);
  sml.drawStr(0, 30, "Connecting WiFi...");
  sml.sendBuffer();

  // WiFi 연결
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected!");

  // NTP 시간 서버 설정
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  
  fetchWeatherFor(latitude, longitude, weather);
  fetchAllWeather();
}

void loop() {
  unsigned long now = millis();

  // 10분마다 날씨 업데이트
  if (now - lastWeatherUpdate > weatherInterval || lastWeatherUpdate == 0) {
    fetchAllWeather();
    lastWeatherUpdate = now;
  }

  // 화면 업데이트 (부하 분산)
  static uint32_t lastDraw = 0;
  static uint32_t lastSystemDraw = 0;
  
  if (now - lastSystemDraw >= 1000) { // 시스템 모니터 1초마다
    drawSystemMonitor();
    lastSystemDraw = now;
  }

  if (now - lastDraw >= 200) { // 날씨/시계 200ms마다
    drawWeather();
    drawWorldClock();
    lastDraw = now;
  }
}
