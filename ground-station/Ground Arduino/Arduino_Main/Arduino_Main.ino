#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Sensor.h>
#include <LoRa.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define SCK 5    // GPIO5  -- SX1278's SCK
#define MISO 19  // GPIO19 -- SX1278's MISO
#define MOSI 27  // GPIO27 -- SX1278's MOSI
#define CS 18    // GPIO18 -- SX1278's CS
#define RST 23   // GPIO23 -- SX1278's RESET
#define DI0 26   // GPIO26 -- SX1278's IRQ

float x_accel = 0;
float y_accel = 0;
float z_accel = 0;

float x_gyro = 0;
float y_gyro = 0;
float z_gyro = 0;

float latitude = 0;
float longitude = 0;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setup() {
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);  // (x,y) = (0,0) is top left

  Serial.begin(115200);

  LoRa.setPins(CS, RST, DI0);  // CS, reset, DIO0
  if (!LoRa.begin(915E6)) {
    display.println("LoRa init failed!");
    display.display();
    while (1);  // halt here so you know immediately if init failed
  } 
  LoRa.setSpreadingFactor(8);

  display.println("NO WAY");
  display.display();
}

void loop() {

  int packetSize = LoRa.parsePacket();

  if (packetSize) {
    // packet received
    uint8_t LoraRAW[packetSize];
    for (int i = 0; i < packetSize; i++) {
      LoraRAW[i] = (uint8_t)LoRa.read();
    }
    // display data
    // display.clearDisplay();
    // display.setCursor(0, 0);
    // display.print("NUM: ");
    // display.println(num);
    // display.print("PS: ");
    // display.println(packetSize);

    int16_t ax_raw = (int16_t)((LoraRAW[0]  << 8) | LoraRAW[1]);
    int16_t ay_raw = (int16_t)((LoraRAW[2]  << 8) | LoraRAW[3]);
    int16_t az_raw = (int16_t)((LoraRAW[4]  << 8) | LoraRAW[5]);
    int16_t gx_raw = (int16_t)((LoraRAW[6]  << 8) | LoraRAW[7]);
    int16_t gy_raw = (int16_t)((LoraRAW[8]  << 8) | LoraRAW[9]);
    int16_t gz_raw = (int16_t)((LoraRAW[10] << 8) | LoraRAW[11]);

    // Convert to physical units
    x_accel = (ax_raw / 16384.0) * 9.81; // m/s^2
    y_accel = (ay_raw / 16384.0) * 9.81;
    z_accel = (az_raw / 16384.0) * 9.81;

    x_gyro = gx_raw / 131.0; // deg/s
    y_gyro = gy_raw / 131.0;
    z_gyro = gz_raw / 131.0;
  }

  display.clearDisplay();
  display.setCursor(0, 0);
  
  display.println("Acceleration:  m/s^2");
  display.print("( ");
  display.print(x_accel, 2);
  display.print(" ,");
  display.print(y_accel, 2);
  display.print(" ,");
  display.print(z_accel, 2);
  display.println(")");
  display.println();

  display.print("Gryroscope:    ");
  display.print((char)247);
  display.println("/s");

  display.print("( ");
  display.print(x_gyro);
  display.print(", ");
  display.print(y_gyro);
  display.print(", ");
  display.print(z_gyro);
  display.println(") ");
  display.println();

  // display.print("Lat: ");
  // display.print(latitude, 6);
  // display.println((char)247);
  // display.print("Lon: ");
  // display.print(longitude, 6);
  // display.println((char)247);

  display.display();
  
  // Ground Station prints to serial monitor, to be read by pyhton serial lib
  Serial.print("DATA,");
  Serial.print(x_accel); Serial.print(",");
  Serial.print(y_accel); Serial.print(",");
  Serial.print(z_accel); Serial.print(",");
  Serial.print(x_gyro); Serial.print(",");
  Serial.print(y_gyro); Serial.print(",");
  Serial.println(z_gyro);
  
  delay(20); // ~50Hz
}
