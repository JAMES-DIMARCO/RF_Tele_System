#include <Wire.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 3, 1);  // RX=GPIO3, TX=GPIO1

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
}

void loop() {
  if (Serial2.available()) {
    String line = Serial2.readStringUntil('\n');
    line.trim();

    display.clearDisplay();
    display.setCursor(0, 0);
    display.println(line);
    display.display();

    Serial.println(line);  // also print to USB serial for debugging
  }
}