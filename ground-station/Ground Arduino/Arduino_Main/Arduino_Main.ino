#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Sensor.h>
#include <LoRa.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

float x_accel = 0;
float y_accel = 0;
float z_accel = 0;

float x_gyro = 0;
float y_gyro = 0;
float z_gyro = 0;

float latitude = 30.540866315355686;
float longitude = -96.2456922254117;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setup() {
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);  // (x,y) = (0,0) is top left
  
  LoRa.setPins(18, 14, 26);  // SS, reset, DIO0
  LoRa.setSpreadingFactor(8);
  LoRa.begin(915E6);  // 915MHz
}

void loop() {

  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    // packet received
    uint8_t num = LoRa.read();
    while (LoRa.available()) {
      // read bytes here
      display.print(num);
      display.print(" || ");
      display.println(packetSize);
      display.display();
    }
  display.clearDisplay();
  display.setCursor(0, 0);
  display.print("NUM: ");
  display.println(num);
  }
  // display data
  display.clearDisplay();
  display.setCursor(0, 0);
  display.print("PS: ");
  display.println(packetSize);

  // display.println("Acceleration:  m/s^2");
  // display.print("( ");
  // display.print(x_accel, 2);
  // display.print(" ,");
  // display.print(y_accel, 2);
  // display.print(" ,");
  // display.print(z_accel, 2);
  // display.println(")");
  // display.println();

  // display.print("Gryroscope:    ");
  // display.print((char)247);
  // display.println("/s");

  // display.print("( ");
  // display.print(x_gyro);
  // display.print(", ");
  // display.print(y_gyro);
  // display.print(", ");
  // display.print(z_gyro);
  // display.println(") ");
  // display.println();

  // display.print("Lat: ");
  // display.print(latitude, 6);
  // display.println((char)247);
  // display.print("Lon: ");
  // display.print(longitude, 6);
  // display.println((char)247);

  display.display();

}
