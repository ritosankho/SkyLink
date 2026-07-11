#include "Arduino.h"
#include "Wire.h"
#include "MPU6050_light.h"
#include "ArduinoJson.h"
#include "WiFi.h"
#include "SPI.h"
#include "LoRa.h"
#include "WebSocketsClient.h"
#include "QMC5883LCompass.h"
#include "WebSerial.h"
#include "Adafruit_Sensor.h"
#include "Adafruit_BMP280.h"
#include "cmath"

Adafruit_BMP280 bmp;

const u_int8_t mosi = 27;
const u_int8_t miso = 19;
const u_int8_t sck = 18;
const u_int8_t nss = 5;
const u_int8_t dio0 = 2;
const u_int8_t reset = 4;
const char* ssid;
const char* password;

float seaLevelPressure;

WebSocketsClient ws;

QMC5883LCompass compass;
MPU6050 mpu(Wire);

unsigned long timer1 = 0;
unsigned long timer2 = 0;

typedef struct
{
  float pitch;
  float roll;
  float yaw;

} angles;

angles getAngle()
{
  angles angle;

  angle.pitch = mpu.getAngleY();
  angle.roll = mpu.getAngleX();
  angle.yaw = mpu.getAngleZ();

  return angle;
}
float gLoad()
{
  return sqrt(mpu.getAccX() * mpu.getAccX() + mpu.getAccY() * mpu.getAccAngleY() + mpu.getAccZ() * mpu.getAccZ());
}

void initbme()
{
  if (!bmp.begin(0x76))
  {
    Serial.println(F("Could not find a valid BMP280 sensor, check wiring!"));
    while (1)
      delay(10); // Halt execution if sensor isn't found
  }

  // Set up oversampling and filter initialization
  bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,     /* Operating Mode. */
                  Adafruit_BMP280::SAMPLING_X2,     /* Temp. oversampling */
                  Adafruit_BMP280::SAMPLING_X16,    /* Pressure oversampling */
                  Adafruit_BMP280::FILTER_X16,      /* Filtering. */
                  Adafruit_BMP280::STANDBY_MS_500); /* Standby time. */

  Serial.println(F("BMP280 Initialized Successfully."));
  Serial.println(F("--------------------------------"));
  seaLevelPressure = bmp.readPressure() * 0.01;
}
int altitude()
{

  float altitude = bmp.readAltitude(seaLevelPressure);
  return abs(altitude * 3.28084);
}
void initWiFi()
{
  IPAddress local_IP(192, 168, 1, 184);
  IPAddress gateway(192, 168, 1, 1);

  IPAddress subnet(255, 255, 255, 0);
  IPAddress primaryDNS(8, 8, 8, 8);
  IPAddress secondaryDNS(8, 8, 4, 4);
  if (!WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS))
  {
    Serial.println("STA Failed to configure");
  }

  WiFi.begin(ssid,password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
  }
}
float compassHeading()
{
  angles mpuReading = getAngle();
  compass.read();

  float mx = -compass.getY();
  float my = compass.getX();
  float mz = -compass.getZ();

  float pitch = mpuReading.pitch * DEG_TO_RAD;
  float roll = mpuReading.roll * DEG_TO_RAD;

  // Tilt compensation 
  float Xh = mx * cos(pitch) + my * sin(roll) * sin(pitch) + mz * cos(roll) * sin(pitch);
  float Yh = my * cos(roll) - mz * sin(roll);
  float heading = atan2(Yh, Xh);

  heading *= 180.0f / PI;

  while (heading < 0.0f)
    heading += 360.0f;

  while (heading >= 360.0f)
    heading -= 360.0f;

  return heading;
}

void LoRaSend(String message)
{
  Serial.println("Lora start");
  Serial.println(message);
  LoRa.beginPacket();
  LoRa.print(message);
  LoRa.endPacket();
  Serial.println("Lora end");

}

void sendData()
{
  JsonDocument packet;

  angles angle = getAngle();

  packet["p"] = round(angle.pitch);
  packet["r"] = round(angle.roll);
  packet["a"] = round(altitude());
  packet["h"] = round(compassHeading());
  packet["g"] = gLoad();
  if (WiFi.status() == WL_CONNECTED && ws.isConnected() && digitalRead(33) == 0)
  {
    packet["ln"] = "w";
  }
  else
  {
    packet["ln"] = "l";
  }
  String message;
  serializeJson(packet, message);

  if (WiFi.status() == WL_CONNECTED && ws.isConnected() && digitalRead(33) == 0)
  {
    ws.sendTXT(message);
  }
  else
  {
    LoRaSend(message);
  }
}

void webSocketEvent(
    WStype_t type,
    uint8_t *payload,
    size_t length)
{
  switch (type)
  {
  case WStype_CONNECTED:
    Serial.println("Connected");
    break;

  case WStype_DISCONNECTED:
    Serial.println("Disconnected");
    break;

  default:
    break;
  }
}

void initMPU()
{

  byte mpuStatus = mpu.begin();
  Serial.print(F("MPU6050 status: "));
  Serial.println(mpuStatus);
  while (mpuStatus != 0)
  {
    Serial.println("Cannot communicate to mpu");
    delay(500);
    mpuStatus = mpu.begin();
  }
  if (mpuStatus == 0)
  {

    Wire.beginTransmission(0x68);
    Wire.write(0x1A);
    Wire.write(0x04);
    Wire.endTransmission();
  }
  Serial.println("Calculating offsets, do not move accelerometer");
  mpu.calcOffsets();
  Serial.println("Done");
}

void initLoRa()
{
  SPI.begin(sck, miso, mosi, nss);

  LoRa.setPins(nss, reset, dio0);
  if (!LoRa.begin(433E6))
  {
    Serial.println("Failed to start LoRa");
  }
  else
  {
    LoRa.setSyncWord(0xF3);
    LoRa.setSpreadingFactor(9);
    LoRa.setSignalBandwidth(125E3);
    LoRa.setCodingRate4(5);
    LoRa.enableCrc();
    Serial.println("LoRa Initializing OK!");
  }
}

void setup()
{
  Serial.begin(9600);
  Wire.begin();
  Wire.setClock(100000);
  initWiFi();
  initMPU();
  initbme();

  ws.begin("192.168.1.185", 80, "/ws");

  ws.onEvent(webSocketEvent);

  ws.setReconnectInterval(5000);
  initLoRa();
  pinMode(33, INPUT_PULLDOWN);

  compass.init();
  compass.setCalibrationOffsets(230.00, -1252.00, -764.00);
  compass.setCalibrationScales(0.90, 0.85, 1.40);
}

void loop()
{
  mpu.update();
  if (millis() - timer1 >= 150)
  {

    sendData();

    timer1 = millis();
  }

  if (WiFi.status() == WL_CONNECTED)
  {
    ws.loop();
  }
  if (millis() - timer2 >= 3000 && WiFi.status() == WL_CONNECTED && !ws.isConnected())
  {
    ws.disconnect();
    ws.begin("192.168.1.185", 80, "/ws");
    timer2 = millis();
  }
}
