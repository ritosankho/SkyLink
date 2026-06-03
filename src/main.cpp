#include "Arduino.h"
#include "Wire.h"
#include "MPU6050_light.h"
#include "ArduinoJson.h"
#include "ESPAsyncWebServer.h"


MPU6050 mpu(Wire);
unsigned long timer = 0;
JsonDocument packet;
String message;
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

IPAddress local_IP(192, 168, 1, 184);
IPAddress gateway(192, 168, 1, 1);

IPAddress subnet(255, 255, 0, 0);
IPAddress primaryDNS(8, 8, 8, 8);   
IPAddress secondaryDNS(8, 8, 4, 4); 


typedef struct{
  double pitch;
  double roll;
  double yaw;

}angles;

String sendData(){
  angles angle = getAngle();
  packet["pitch"] = angle.pitch;
  packet["roll"] = angle.roll;
  packet["yaw"] = angle.yaw;
  serializeJson(packet,message);
  return message;
  ws.textAll(message);
}

angles getAngle(){
  angles angle;
  if((millis()-timer)>10){ // print data every 10ms
	angle.pitch = mpu.getAngleY();
  angle.roll = mpu.getAngleX();
  angle.yaw = mpu.getAngleZ();
}
return angle;
}

 

void setup() {
  Serial.begin(9600);
  Wire.begin();
  if (!WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS)) {
    Serial.println("STA Failed to configure");
  }
  
  
  
  WiFi.begin("DIGISOL" "punyawifi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    
  }
  
  byte status = mpu.begin();
  Serial.print(F("MPU6050 status: "));
  Serial.println(status);
  while(status!=0){ } // stop everything if could not connect to MPU6050
  
  Serial.println(F("Calculating offsets, do not move MPU6050"));
  delay(1000);
  mpu.calcOffsets(); // gyro and accelero
  Serial.println("Done!\n");
}

void loop() {
  mpu.update();
  sendData();
  
  
  
}