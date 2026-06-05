#include "Arduino.h"
#include "Wire.h"
#include "MPU6050_light.h"
#include "ArduinoJson.h"
#include "ESPAsyncWebServer.h"
//#include "ESPAsyncTCP.h"
#include "WiFi.h"
#include "compass.cpp"

Compass compass;

MPU6050 mpu(Wire);
unsigned long timer = 0;
JsonDocument packet;

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

IPAddress local_IP(192, 168, 1, 184);
IPAddress gateway(192, 168, 1, 1);

IPAddress subnet(255, 255, 255, 0);
IPAddress primaryDNS(8, 8, 8, 8);
IPAddress secondaryDNS(8, 8, 4, 4);

typedef struct
{
  double pitch;
  double roll;
  double yaw;

} angles;

angles getAngle()
{
  angles angle;

  angle.pitch = mpu.getAngleY();
  angle.roll = mpu.getAngleX();
  angle.yaw = mpu.getAngleZ();
  

  return angle;
}

void sendData()
{
  angles angle = getAngle();
  Compass::Vector3 mag = compass.readRaw();
  packet["pitch"] = angle.pitch;
  packet["roll"] = angle.roll;
  packet["yaw"] = angle.yaw;
  packet["altitude"] = 8500;
  packet["magX"] = mag.x;
  packet["magY"] = mag.y;
  packet["magZ"] = mag.z;
  String message;
  serializeJson(packet, message);

  ws.textAll(message);
}



void setup()
{
  Serial.begin(9600);
  Wire.begin();
  Wire.beginTransmission(0x68);
  Wire.write(0x1A);
  Wire.write(0x04);
  Wire.endTransmission();
  if (!WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS))
  {
    Serial.println("STA Failed to configure");
  }

  WiFi.begin("DIGISOL",
             "punyawifi");
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
  }
  server.addHandler(&ws);
  server.begin();

  byte status = mpu.begin();
  Serial.print(F("MPU6050 status: "));
  Serial.println(status);
  while (status != 0)
  {
  } // stop everything if could not connect to MPU6050
  compass.begin();
  compass.setDeclination(-0.3);

  Serial.println(F("Calculating offsets, do not move MPU6050"));
  delay(1000);
  mpu.calcOffsets(); // gyro and accelero
  Serial.println("Done!\n");
}

void loop()
{
  mpu.update();
  if (millis() - timer > 200)
  {
    sendData();
    
    timer = millis();
  }
  ws.cleanupClients();
}