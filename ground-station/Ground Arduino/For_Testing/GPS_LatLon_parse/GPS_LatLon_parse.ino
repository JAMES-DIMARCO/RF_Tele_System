#include <Wire.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 3, 1);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
}

// Extract a specific comma-separated field from an NMEA sentence
String getField(String sentence, int index) {
  int commaCount = 0;
  int start = 0;
  for (int i = 0; i < sentence.length(); i++) {
    if (sentence[i] == ',') {
      if (commaCount == index) return sentence.substring(start, i);
      commaCount++;
      start = i + 1;
    }
  }
  if (commaCount == index) return sentence.substring(start);
  return "";
}

// Convert NMEA lat/lon (DDMM.MMMM) to decimal degrees
float toDecimal(String raw, String dir) {
  if (raw.length() == 0) return 0.0;
  float raw_f = raw.toFloat();
  int degrees = (int)(raw_f / 100);
  float minutes = raw_f - (degrees * 100);
  float decimal = degrees + (minutes / 60.0);
  if (dir == "S" || dir == "W") decimal *= -1;
  return decimal;
}

void loop() {
  if (Serial2.available()) {
    String line = Serial2.readStringUntil('\n');
    line.trim();

    // Only parse GPRMC sentences
    if (line.startsWith("$GPRMC")) {
      String status = getField(line, 2);  // A = active, V = void (no fix)

      if (status == "A") {
        String lat_raw = getField(line, 3);
        String lat_dir = getField(line, 4);
        String lon_raw = getField(line, 5);
        String lon_dir = getField(line, 6);

        float lat = toDecimal(lat_raw, lat_dir);
        float lon = toDecimal(lon_raw, lon_dir);

        display.clearDisplay();
        display.setCursor(0, 0);
        display.println("-- GPS Fix --");
        display.print("Lat: "); display.println(lat, 6);
        display.print("Lon: "); display.println(lon, 6);
        display.display();

        Serial.print("Lat: "); Serial.println(lat, 6);
        Serial.print("Lon: "); Serial.println(lon, 6);
      } else {
        display.clearDisplay();
        display.setCursor(0, 0);
        display.println("Waiting for fix...");
        display.display();
      }
    }
  }
}