#include <Arduino.h>

#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#endif

#if defined(ESP32)
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#endif

const char* ssid = "your-ssid";
const char* password = "your-password";

// HTTPS server details
const char* host = "api.svitlobot.in.ua";
const char* path = "/channelPing?channel_key=YOUR-KEY";
const int httpsPort = 443;

#define DELAYMS 61000                 // interval between pings
#define WIFI_CONNECT_TIMEOUT_MS 10000 // how long to wait for one connection attempt
#define WIFI_RETRY_DELAY_MS 10000     // pause between failed attempts
#define WIFI_MAX_FAILS 30             // ~10 min without WiFi -> reboot
#define HTTP_TIMEOUT_MS 10000

//https://api.svitlobot.in.ua/channelPing?channel_key=your_key

// ESP32: root CA used to verify the server certificate.
// GTS Root R4 (cross-signed by GlobalSign Root CA). Valid until 2028-01-28 - replace before that date!
// Check which CA the server uses:
//   openssl s_client -connect api.svitlobot.in.ua:443 -showcerts
const char *root_ca = R"string_literal(
-----BEGIN CERTIFICATE-----
MIIDejCCAmKgAwIBAgIQf+UwvzMTQ77dghYQST2KGzANBgkqhkiG9w0BAQsFADBX
MQswCQYDVQQGEwJCRTEZMBcGA1UEChMQR2xvYmFsU2lnbiBudi1zYTEQMA4GA1UE
CxMHUm9vdCBDQTEbMBkGA1UEAxMSR2xvYmFsU2lnbiBSb290IENBMB4XDTIzMTEx
NTAzNDMyMVoXDTI4MDEyODAwMDA0MlowRzELMAkGA1UEBhMCVVMxIjAgBgNVBAoT
GUdvb2dsZSBUcnVzdCBTZXJ2aWNlcyBMTEMxFDASBgNVBAMTC0dUUyBSb290IFI0
MHYwEAYHKoZIzj0CAQYFK4EEACIDYgAE83Rzp2iLYK5DuDXFgTB7S0md+8Fhzube
Rr1r1WEYNa5A3XP3iZEwWus87oV8okB2O6nGuEfYKueSkWpz6bFyOZ8pn6KY019e
WIZlD6GEZQbR3IvJx3PIjGov5cSr0R2Ko4H/MIH8MA4GA1UdDwEB/wQEAwIBhjAd
BgNVHSUEFjAUBggrBgEFBQcDAQYIKwYBBQUHAwIwDwYDVR0TAQH/BAUwAwEB/zAd
BgNVHQ4EFgQUgEzW63T/STaj1dj8tT7FavCUHYwwHwYDVR0jBBgwFoAUYHtmGkUN
l8qJUC99BM00qP/8/UswNgYIKwYBBQUHAQEEKjAoMCYGCCsGAQUFBzAChhpodHRw
Oi8vaS5wa2kuZ29vZy9nc3IxLmNydDAtBgNVHR8EJjAkMCKgIKAehhxodHRwOi8v
Yy5wa2kuZ29vZy9yL2dzcjEuY3JsMBMGA1UdIAQMMAowCAYGZ4EMAQIBMA0GCSqG
SIb3DQEBCwUAA4IBAQAYQrsPBtYDh5bjP2OBDwmkoWhIDDkic574y04tfzHpn+cJ
odI2D4SseesQ6bDrarZ7C30ddLibZatoKiws3UL9xnELz4ct92vID24FfVbiI1hY
+SW6FoVHkNeWIP0GCbaM4C6uVdF5dTUsMVs/ZbzNnIdCp5Gxmx5ejvEau8otR/Cs
kGN+hr/W5GvT1tMBjgWKZ1i4//emhA1JG1BbPzoLJQvyEotc03lXjTaCzv8mEbep
8RqZ7a2CPsgRbuvTPBwcOMBBmuFeU88+FSBX6+7iP0il8b4Z0QFqIwwMHfs/L6K1
vepuoxtGzi4CZ68zJpiq1UvSqTbFJjtbD4seiMHl
-----END CERTIFICATE-----
)string_literal";

static int wifiFailCount = 0;

static void wifiStart()
{
    WiFi.begin(ssid, password);
#if defined(CONFIG_IDF_TARGET_ESP32C3)
    // ESP32-C3 mini boards have a poorly matched antenna / weak LDO:
    // at full TX power (19.5 dBm) they often see networks but fail to connect.
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif
}

// Returns true when WiFi is connected. Never blocks longer than WIFI_CONNECT_TIMEOUT_MS.
static bool wifiEnsureConnected()
{
    if (WiFi.status() == WL_CONNECTED)
        return true;

    Serial.print("Connecting to ");
    Serial.println(ssid);

    WiFi.disconnect();
    wifiStart();

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS)
        delay(500);

    if (WiFi.status() != WL_CONNECTED)
    {
        ++wifiFailCount;
        Serial.printf("WiFi connect failed (status %d), attempt %d/%d\n",
                      (int)WiFi.status(), wifiFailCount, WIFI_MAX_FAILS);
        if (wifiFailCount >= WIFI_MAX_FAILS)
        {
            Serial.println("Too many WiFi failures, restarting...");
            delay(100);
            ESP.restart();
        }
        return false;
    }

    wifiFailCount = 0;
    Serial.print("WiFi connected, IP: ");
    Serial.print(WiFi.localIP());
    Serial.printf(", RSSI: %d dBm\n", WiFi.RSSI());
    return true;
}

void setup()
{
    Serial.begin(115200);
    delay(2000); // give USB CDC (ESP32-C3) / serial monitor time to attach
    Serial.println();
    Serial.println("******************************************************");

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    wifiStart();
}

void loop()
{
    if (!wifiEnsureConnected())
    {
        delay(WIFI_RETRY_DELAY_MS);
        return;
    }

    WiFiClientSecure client;
#if defined(ESP8266)
    // Server certificate is renewed every ~90 days, so a pinned fingerprint breaks regularly.
    // The ping carries no sensitive data, so certificate verification is skipped on ESP8266.
    client.setInsecure();
    client.setBufferSizes(4096, 512); // reduce BearSSL RAM usage
#else
    client.setCACert(root_ca);
#endif

    Serial.print("Requesting URL: ");
    Serial.println(String("https://") + host + path);

    HTTPClient http;
    http.setTimeout(HTTP_TIMEOUT_MS);
    if (!http.begin(client, host, httpsPort, path, true))
    {
        Serial.println("[HTTPS] begin() failed");
        delay(DELAYMS);
        return;
    }

    int httpCode = http.GET();
    if (httpCode > 0)
    {
        Serial.printf("[HTTPS] GET... code: %d\n", httpCode);
        if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_MOVED_PERMANENTLY)
        {
            String payload = http.getString();
            Serial.println(payload);
        }
    }
    else
    {
        Serial.printf("[HTTPS] GET... failed, error: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();
    delay(DELAYMS);
}
