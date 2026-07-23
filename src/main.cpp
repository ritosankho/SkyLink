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
const char *ssid = "SkyLinkAP";
const char *password = "password";
// SemaphoreHandle_t imuMutex;
SemaphoreHandle_t i2cMutex;
volatile int currentAltitude;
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

#pragma pack(push, 1)
struct TelemetryPacket
{
  int16_t pitch;    // 0.1°
  int16_t roll;     // 0.1°
  uint16_t heading; // 0.1°
  int16_t altitude; // feet
  float gLoad;      // ×100
  uint8_t link;
};
#pragma pack(pop)

angles getAngle()
{
  angles angle;

  xSemaphoreTake(i2cMutex, portMAX_DELAY);
  angle.pitch = mpu.getAngleY();
  angle.roll = mpu.getAngleX();
  angle.yaw = mpu.getAngleZ();
  xSemaphoreGive(i2cMutex);
  return angle;
}
float gLoad()
{
  xSemaphoreTake(i2cMutex, portMAX_DELAY);
  float x = mpu.getAccX();
  float y = mpu.getAccY();
  float z = mpu.getAccZ();
  xSemaphoreGive(i2cMutex);
  return sqrt(x * x + y * y + z * z);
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

  xSemaphoreTake(i2cMutex, portMAX_DELAY);
  float altitude = bmp.readAltitude(seaLevelPressure);
  xSemaphoreGive(i2cMutex);
  return abs(altitude * 3.28084);
}
void initWiFi()
{
  /*IPAddress local_IP(192, 168, 4, 2);
  IPAddress gateway(192, 168, 4, 1);

  IPAddress subnet(255, 255, 255, 0);
  IPAddress primaryDNS(8, 8, 8, 8);
  IPAddress secondaryDNS(8, 8, 4, 4);
  if (!WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS))
  {
    Serial.println("STA Failed to configure");
  }*/

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
  }
}
float compassHeading()
{

  angles mpuReading = getAngle();
  xSemaphoreTake(i2cMutex, portMAX_DELAY);
  compass.read();

  float mx = -compass.getY();
  float my = compass.getX();
  float mz = -compass.getZ();
  xSemaphoreGive(i2cMutex);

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

void LoRaSend(TelemetryPacket packet)
{
  Serial.println("Lora start");
  //Serial.println(message);
  LoRa.beginPacket();
  LoRa.write((uint8_t*)&packet, sizeof(packet));
  LoRa.endPacket();
  Serial.println("Lora end");
}

void sendData()
{
  // JsonDocument packet;

  angles angle = getAngle();

  float load = gLoad();

  float heading = compassHeading();

  /*packet["p"] = round(angle.pitch);
  packet["r"] = round(angle.roll);
  packet["h"] = round(heading);
  packet["g"] = load;
  packet["a"] = round(currentAltitude);

  if (WiFi.status() == WL_CONNECTED && ws.isConnected() && digitalRead(33) == 0)
  {
    packet["ln"] = "w";
  }
  else
  {
    packet["ln"] = "l";
  }
  char message[64];
  serializeJson(packet, message);*/
  TelemetryPacket packet{0};

  packet.pitch = round(angle.pitch);
  packet.roll = round(angle.roll);
  packet.heading = round(heading);
  packet.altitude = round(currentAltitude);
  packet.gLoad = load;
  if (WiFi.status() == WL_CONNECTED && ws.isConnected() && digitalRead(33) == 0)
  {
    packet.link = 0;
  }
  else
  {
    packet.link = 1;
  }

  if (WiFi.status() == WL_CONNECTED && ws.isConnected() && digitalRead(33) == 0)
  {
    ws.sendBIN((uint8_t*)&packet, sizeof(packet));
  }
  else
  {
    LoRaSend(packet);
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

void imuTask(void *parameter)
{
  while (1)
  {
    xSemaphoreTake(i2cMutex, portMAX_DELAY);
    mpu.update();
    xSemaphoreGive(i2cMutex);
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void telemetryTask(void *parameter)
{
  while (1)
  {
    sendData();
    vTaskDelay(pdMS_TO_TICKS(150));
  }
}

void wifiTask(void *parameter)
{
  unsigned long lastReconnect = 0;
  while (1)
  {
    if (WiFi.status() == WL_CONNECTED)
    {
      ws.loop();

      if (!ws.isConnected() &&
          millis() - lastReconnect > 3000)
      {
        ws.disconnect();
        ws.begin("192.168.4.1", 80, "/ws");
        lastReconnect = millis();
      }
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
void bmpTask(void *parameter)
{
  while (1)
  {
    currentAltitude = altitude();
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void setup()
{
  i2cMutex = xSemaphoreCreateMutex();

  if (i2cMutex == NULL)
  {
    Serial.println("Mutex creation failed");
    while (1)
      ;
  }
  Serial.begin(9600);
  Wire.begin();
  Wire.setClock(100000);
  initWiFi();
  initMPU();
  initbme();
  ws.begin("192.168.4.1", 80, "/ws");

  ws.onEvent(webSocketEvent);

  ws.setReconnectInterval(5000);
  initLoRa();
  pinMode(33, INPUT_PULLDOWN);

  compass.init();
  compass.setCalibrationOffsets(230.00, -1252.00, -764.00);
  compass.setCalibrationScales(0.90, 0.85, 1.40);
  xTaskCreatePinnedToCore(
      imuTask,
      "IMU",
      4096,
      NULL,
      5,
      NULL,
      1);
  xTaskCreatePinnedToCore(
      bmpTask,
      "bmp",
      4096,
      NULL,
      2,
      NULL,
      1);
  xTaskCreatePinnedToCore(
      telemetryTask,
      "telemetry",
      4096,
      NULL,
      4,
      NULL,
      1);
  xTaskCreatePinnedToCore(
      wifiTask,
      "wifi",
      4096,
      NULL,
      1,
      NULL,
      0);
}

void loop()
{
  /*mpu.update();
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
    ws.begin("192.168.4.1", 80, "/ws");
    timer2 = millis();
  }*/
}
