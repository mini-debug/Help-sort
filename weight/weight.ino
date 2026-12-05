#include <Arduino.h>
#include <HX711.h>
#include <U8g2lib.h>
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <time.h>

constexpr int PIXELS = 25;              // I could replace this based off the ring count (Might or might not change)
constexpr float CAL_MASS_G = 100.0f;    // this is my reference weight that i have (nut-bolt assmebly)
constexpr int MORNING_HOUR = 6;
constexpr int EVENING_HOUR = 17;
constexpr int NIGHT_HOUR = 21;

const char* WIFI_NAME = "";             // Leave blank for the bench test
const char* WIFI_PASSWORD = "";

HX711 scale;
U8G2_SSD1309_128X64_NONAME0_F_4W_SW_SPI oled(
    U8G2_R0, D8, D10, D4, D5, D6);      // Clock, data, CS, DC, reset
Adafruit_NeoPixel ring(PIXELS, D7, NEO_GRB + NEO_KHZ800);

bool tared = false;
bool calibrated = false;
char colorMode = 'r';

uint32_t scheduledColor() {
  if (colorMode == 'r') return ring.Color(255, 0, 0);
  if (colorMode == 'y') return ring.Color(255, 180, 0);
  if (colorMode == 'p') return ring.Color(160, 0, 255);

  struct tm localTime;
  if (!getLocalTime(&localTime, 0)) return 0;

  int hour = localTime.tm_hour;
  if (hour < MORNING_HOUR || hour >= NIGHT_HOUR) {
    return ring.Color(160, 0, 255);
  }
  if (hour >= EVENING_HOUR) return ring.Color(255, 180, 0);
  return ring.Color(255, 0, 0);
}

void setup() {
  Serial.begin(115200);
  scale.begin(D1, D2);                  // HX711 DOUT, SCK
  oled.begin();
  ring.begin();
  ring.setBrightness(24);              // Low brightness for the bench test
  ring.show();

  if (WIFI_NAME[0] != '\0') {
    WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
    configTzTime("EST5EDT,M3.2.0,M11.1.0", "pool.ntp.org");
  }
}

void loop() {
  if (Serial.available()) {
    char command = Serial.read();
    if (command == 'r' || command == 'y' ||
        command == 'p' || command == 'a') {
      colorMode = command;
    }

    if (command == 't' || command == 'c') {
      if (!scale.wait_ready_timeout(500)) {
        Serial.println("HX711 not ready");
      } else if (command == 't') {
        scale.tare(8);
        tared = true;
        Serial.println("Tared");
      } else if (!tared) {
        Serial.println("Tare with the empty platform first");
      } else {
        long change = scale.get_value(8);
        if (labs(change) < 100) {
          Serial.println("Place the reference mass on the platform");
        } else {
          scale.set_scale(change / CAL_MASS_G);
          calibrated = true;
          Serial.println("Calibrated");
        }
      }
    }
  }


  // code to callibrate the sensor well and display in the old after I finish my initial tests 

  ring.fill(scheduledColor());
  ring.show();

  oled.clearBuffer();
  oled.setFont(u8g2_font_helvB12_tf);
  oled.setCursor(0, 30);

  if (!scale.wait_ready_timeout(300)) {
    oled.print("HX711 not ready");
    Serial.println("HX711 not ready");
  } else {
    long raw = scale.read();
    Serial.print("Raw: ");
    Serial.print(raw);

    if (calibrated) {
      float grams = (raw - scale.get_offset()) / scale.get_scale();
      oled.print(grams, 1);
      oled.print(" g");
      Serial.print("   Grams: ");
      Serial.print(grams, 1);
    } else if (tared) {
      oled.print("Send c to calibrate");
    } else {
      oled.print("Send t to tare");
    }
    Serial.println();
  }

  oled.sendBuffer();
  delay(250);
}