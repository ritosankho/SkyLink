#include <Arduino.h>
#include "WiFi.h"
#include <ESPAsyncWebServer.h>

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

IPAddress local_IP(192, 168, 1, 185);
IPAddress gateway(192, 168, 1, 1);

IPAddress subnet(255, 255, 255, 0);
IPAddress primaryDNS(8, 8, 8, 8);
IPAddress secondaryDNS(8, 8, 4, 4);

void setup()
{
  Serial.begin(9600);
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
}

void loop()
{
}
