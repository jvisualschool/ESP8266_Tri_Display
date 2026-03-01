# ESP8266 Global Dashboard (Space Control Center)

## 개요
NodeMCU v2 (ESP8266)와 3개의 OLED 디스플레이를 활용한 **글로벌 정보 대시보드** 프로젝트입니다. 
와이파이를 통해 실시간 날씨 데이터와 NTP 서버 시간을 가져와 3개의 화면에 분산 출력합니다.

1. **내장 0.96"**: 시스템 모니터 (WiFi 신호 강도 RSSI, IP, RAM, 업타임 실시간 갱신)
2. **외장 1.5" (좌)**: 실시간 서울 날씨 (온도, 풍속, 체감온도, 습도) 및 **부산/제주** 현재 기온
3. **외장 1.5" (우)**: 서울 시각 (년/월/일 및 시:분:초 상세 표시)

## Preview

![Weather and Clock](/screenshot1.png)
![System Monitor](/screenshot2.png)
![Hardware Setup](/screenshot3.png)

---

## 장비

| 보드 | ESP8266 NodeMCU v2 |
|------|--------------------|
| FQBN | `esp8266:esp8266:nodemcuv2` |
| 시리얼 | 115200 baud |

---

## 핀맵

### 0.96" OLED (SSD1306, 128×64) — 보드 내장 고정
| 신호 | NodeMCU 핀 | GPIO |
|------|-----------|------|
| SDA  | D5        | GPIO14 |
| SCL  | D6        | GPIO12 |
| VCC  | 3.3V      | — |
| GND  | GND       | — |

- I2C 주소: `0x3C`
- I2C 방식: **HW I2C** (`Wire.begin(14, 12)`)
- U8g2: `U8G2_SSD1306_128X64_NONAME_F_HW_I2C(U8G2_R0, U8X8_PIN_NONE)`

---

### 1.5" OLED #1 (SH1107, 128×128) — 외부 연결
| 신호 | NodeMCU 핀 | GPIO |
|------|-----------|------|
| SDA  | D2        | GPIO4  |
| SCL  | D1        | GPIO5  |
| VCC  | 3.3V      | — |
| GND  | GND       | — |

- I2C 주소: `0x3C`
- I2C 방식: **SW I2C**
- U8g2: `U8G2_SH1107_SEEED_128X128_F_SW_I2C(U8G2_R2, /*SCL*/5, /*SDA*/4, U8X8_PIN_NONE)`

---

### 1.5" OLED #2 (SH1107, 128×128) — 외부 연결
| 신호 | NodeMCU 핀 | GPIO |
|------|-----------|------|
| SDA  | D3        | GPIO0  |
| SCL  | D7        | GPIO13 |
| VCC  | 3.3V      | — |
| GND  | GND       | — |

- I2C 주소: `0x3C`
- I2C 방식: **SW I2C**
- U8g2: `U8G2_SH1107_SEEED_128X128_F_SW_I2C(U8G2_R2, /*SCL*/13, /*SDA*/0, U8X8_PIN_NONE)`

---

## 라이브러리

| 라이브러리 | 용도 |
|-----------|------|
| U8g2 | 전체 디스플레이 드라이버 |

## 주요 설정

```cpp
Wire.begin(14, 12);       // SSD1306 HW I2C 초기화 (begin() 전에 호출)
big.setContrast(255);     // SH1107 밝기 최대
big2.setContrast(255);    // SH1107 #2 밝기 최대
```

## 트러블슈팅 기록

| 시도 | 결과 |
|------|------|
| Adafruit_SH110X 사용 | 노이즈/부분 출력 — 사용 불가 |
| `Wire.begin()` 핀 스와핑 | 실패 |
| `U8G2_SH1107_128X128` (제네릭) | 96px 수평 밀림 발생 |
| `U8G2_SH1107_SEEED_128X128` | **정상 동작** ✅ |
| SH1107 SW I2C → SSD1306 SW I2C | SSD1306 미응답 (HW I2C로 변경 후 해결) |
| SH1107을 SSD1306과 같은 버스(D5/D6)에 연결 | 주소 충돌 — D1/D2로 분리 후 해결 |
