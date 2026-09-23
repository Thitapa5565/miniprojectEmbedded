#include <Wire.h>

// I2C PIN
#define I2C_SDA 32
#define I2C_SCL 33

// SETUP
void setup()
{
    Serial.begin(115200);
    Wire.begin(I2C_SDA, I2C_SCL);
    Serial.println();
    Serial.println("I2C ADDRESS SCANNER");
}

// LOOP
void loop()
{
    byte error;
    byte address;
    int deviceCount = 0;
    Serial.println();
    Serial.println("Scanning I2C...");
    for (address = 1; address < 127; address++)
    {
        Wire.beginTransmission(address);
        error = Wire.endTransmission();
        if (error == 0)
        {
            Serial.print("Found I2C Device at 0x");
            if (address < 16)
            {
                Serial.print("0");
            }
            Serial.println(address, HEX);
            deviceCount++;
        }
    }
    if (deviceCount == 0)
    {
        Serial.println("No I2C Device Found");
    }
    else
    {
        Serial.print("Total Device : ");
        Serial.println(deviceCount);
    }
    delay(3000);
}