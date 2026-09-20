#define RXD2 16
#define TXD2 17

void setup()
{
    Serial.begin(115200);
    Serial2.begin(
        9600,
        SERIAL_8N1,
        RXD2,
        TXD2
    );
    Serial.println("ESP32 UART Ready");
}

void loop()
{
    if (Serial2.available())
    {
        String data = Serial2.readStringUntil('\n');
        data.trim();
        if (data.length() > 0)
        {
            Serial.print("UNO -> ESP32 : ");
            Serial.println(data);
        }
    }
}