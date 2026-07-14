#include <Wire.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setup() {
  Serial.begin(115200);                     // LilyGO USB (debug)
  Serial2.begin(115200, SERIAL_8N1, 3, 1);  // RX=GPIO3, TX=GPIO1

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
}

void loop() {
  if (Serial2.available()) {
    String line = Serial2.readStringUntil('\n');

    // Expected format from STM32: "AX:1234,AY:-567,AZ:8901,GX:123,GY:-456,GZ:789"
    int ax = getValue(line, "AX:");
    int ay = getValue(line, "AY:");
    int az = getValue(line, "AZ:");
    int gx = getValue(line, "GX:");
    int gy = getValue(line, "GY:");
    int gz = getValue(line, "GZ:");

    float ax_g = (ax / 16384.0f) * 9.81;
    float ay_g = (ay / 16384.0f) * 9.81;
    float az_g = (az / 16384.0f) * 9.81;

    float gx_ds = gx / 131.0f;
    float gy_ds = gy / 131.0f;
    float gz_ds = gz / 131.0f;

    display.clearDisplay();
    display.setCursor(0, 0);

    display.println("-- Accel (m/s^2) --");
    display.print("X: ");
    display.println(ax_g);
    display.print("Y: ");
    display.println(ay_g);
    display.print("Z: ");
    display.println(az_g);

    display.println("-- Gyro (m/s^2) --");
    display.print("X: ");
    display.println(gx_ds);
    display.print("Y: ");
    display.println(gy_ds);
    display.print("Z: ");
    display.println(gz_ds);

    display.display();
  }
}

int getValue(String data, String key) {
  int idx = data.indexOf(key);
  if (idx == -1) return 0;
  int start = idx + key.length();
  int end = data.indexOf(',', start);
  if (end == -1) end = data.length();
  return data.substring(start, end).toInt();
}