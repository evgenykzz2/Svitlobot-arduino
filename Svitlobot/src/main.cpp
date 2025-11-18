const char* ssid = "wifi";
const char* password = "pass";

// HTTPS server details
const char* host = "api.svitlobot.in.ua";
const char* path = "/channelPing?channel_key=YOURCHANNEL";
const int httpsPort = 443;
const char* fingerprint = "A0:97:31:4C:0A:EB:75:65:36:D6:D1:A2:22:77:6D:84:4D:60:43:7D"; 
#define DELAYMS 60000

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>

//https://api.svitlobot.in.ua/channelPing?channel_key=you_key
//openssl s_client -connect api.svitlobot.in.ua:443 -showcerts | openssl x509 -fingerprint -noout

void setup()
{
  Serial.begin(115200);
  delay(10);

  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
}

void loop()
{
    for (int i = 0; i < 20; ++i)
    {
        while (WiFi.status() != WL_CONNECTED)
        {
            delay(500);
        }
    }

    if (WiFi.status() != WL_CONNECTED)
    {
        WiFi.begin(ssid, password);
        return;
    }

    delay(DELAYMS);

    WiFiClientSecure client;
    client.setFingerprint(fingerprint); // Set the server certificate fingerprint

    if (!client.connect(host, httpsPort))
    {
        Serial.println("Connection failed!");
        return;
    }

    Serial.print("Requesting URL: ");
    Serial.println(String("https://") + host + path);

    HTTPClient http;
    http.begin(client, host, httpsPort, path); // Use the secure client
    int httpCode = http.GET();

    if (httpCode > 0) {
        Serial.printf("[HTTPS] GET... code: %d\n", httpCode);
        if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_MOVED_PERMANENTLY) {
        String payload = http.getString();
        Serial.println(payload);
        }
    } else {
        Serial.printf("[HTTPS] GET... failed, error: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();
}