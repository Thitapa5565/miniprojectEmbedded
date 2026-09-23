#include <WiFi.h>
#include <HTTPClient.h>

const char* WIFI_SSID = "HGHz_2.4G";
const char* WIFI_PASSWORD = "0899226393";
const char* API_URL = "http://192.168.1.192:3000/api/health";
void setup()
{
    Serial.begin(115200);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    unsigned long started = millis();
    while (WiFi.status() != WL_CONNECTED &&
            millis() - started < 15000)
    {
        delay(500);
        Serial.print(".");
    }
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("\nWiFi connection failed");
        return;
    }
    Serial.print("\nESP32 IP: ");
    Serial.println(WiFi.localIP());
    WiFiClient client;
    HTTPClient http;
    if (!http.begin(client, API_URL))
    {
        Serial.println("HTTP initialization failed");
        return;
    }
    http.setConnectTimeout(5000);
    http.setTimeout(10000);
    int statusCode = http.GET();
    Serial.print("HTTP status: ");
    Serial.println(statusCode);
    if (statusCode > 0)
    {
        Serial.println(http.getString());
    }
    else
    {
        Serial.println(HTTPClient::errorToString(statusCode));
    }
    http.end();
}

void loop() {}