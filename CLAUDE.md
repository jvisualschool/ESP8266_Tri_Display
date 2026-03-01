# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

ESP8266 (D1 Mini compatible) project driving two OLED displays simultaneously over I2C. The core challenge is that ESP8266 has only one hardware I2C bus, so two separate I2C channels must be configured.

## Build & Flash

This is an **Arduino sketch** project. Build and upload via:
- **Arduino IDE**: Open `sh1107_u8g2_test/sh1107_u8g2_test.ino`, select board `LOLIN(WEMOS) D1 R2 & mini` (or compatible), select the correct COM port, then Upload.
- **PlatformIO**: Not yet configured; if added, use `pio run -t upload`.

Monitor serial output at **115200 baud** to observe init/loop messages.

## Hardware Pin Mapping (확정)

| Display | Controller | Size | SDA | SCL | I2C Addr | I2C Mode |
|---------|-----------|------|-----|-----|----------|----------|
| 0.96" OLED (보드 내장 고정) | SSD1306 | 128×64  | D5 (GPIO14) | D6 (GPIO12) | 0x3C | HW I2C (`Wire.begin(14,12)`) |
| 1.5" OLED #1 (외부) | SH1107 | 128×128 | D2 (GPIO4)  | D1 (GPIO5)  | 0x3C | SW I2C |
| 1.5" OLED #2 (외부) | SH1107 | 128×128 | D3 (GPIO0)  | D7 (GPIO13) | 0x3C | SW I2C |

세 디스플레이 모두 I2C 주소가 0x3C이므로 반드시 별도 버스(핀 쌍)를 사용해야 한다.

## U8g2 생성자

```cpp
// SSD1306 — HW I2C (Wire 초기화 필수)
Wire.begin(14, 12);  // SDA=GPIO14, SCL=GPIO12
U8G2_SSD1306_128X64_NONAME_F_HW_I2C sml(U8G2_R0, U8X8_PIN_NONE);

// SH1107 #1 — SW I2C
U8G2_SH1107_SEEED_128X128_F_SW_I2C big(U8G2_R2, /*SCL*/5, /*SDA*/4, U8X8_PIN_NONE);

// SH1107 #2 — SW I2C
U8G2_SH1107_SEEED_128X128_F_SW_I2C big2(U8G2_R2, /*SCL*/13, /*SDA*/0, U8X8_PIN_NONE);
```

- `U8G2_R2` = 180° 회전 (현재 물리 장착 방향 기준)
- `setContrast(255)` 로 SH1107 밝기 최대화 필요
- SW I2C 풀 프레임버퍼(2048 bytes) 전송 ≈ 46ms/디스플레이 → 텍스트 위주 사용에 적합

## Library Strategy

- **SH1107**: `U8G2_SH1107_SEEED_128X128_F_SW_I2C` — `SEEED` 변종이 이 모듈의 컬럼 오프셋을 올바르게 처리함. 제네릭(`SH1107_128X128`) 사용 시 96px 수평 밀림 발생.
- **SSD1306**: `U8G2_SSD1306_128X64_NONAME_F_HW_I2C` — 보드 내장 고정 핀이므로 SW I2C 대신 HW I2C 사용.
- **Do NOT use** Adafruit_SH110X — 노이즈/부분 출력 문제 확인됨.
- **Do NOT use** `Wire.begin()` 핀 스와핑 방식 — 테스트 실패.

## 보드

- **NodeMCU v2** (`esp8266:esp8266:nodemcuv2`)
- 빌드/업로드: `arduino-cli compile/upload --fqbn esp8266:esp8266:nodemcuv2`
- 시리얼 포트: `/dev/cu.usbserial-*` (재연결 시 번호 변경될 수 있음)
- 시리얼 속도: 115200 baud

## 성능 특성

- SW I2C SH1107 풀버퍼 전송: ~46ms/frame → 멀티 디스플레이 시 갱신 주기 분리 권장
- 텍스트/정적 정보 위주 사용 시 속도 문제 없음
- 빠른 애니메이션이 필요한 디스플레이만 매 루프 갱신, 나머지는 타이머로 throttle
