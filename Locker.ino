// UART
#define RXD2 16
#define TXD2 17

// RELAY HW-316
// Active LOW
#define RELAY1 23 // Locker 1 - Small
#define RELAY2 22 // Locker 2 - Medium
#define RELAY3 21 // Locker 3 - Large

// SYSTEM STATE
enum SystemState
{
    WAITING_PARCEL,
    DONE
};

SystemState systemState = WAITING_PARCEL;

// PARCEL DATA
struct ParcelData
{
    float width;
    float length;
    float height;
    char locker;
};

ParcelData parcel;

// RELAY INITIALIZATION
void initRelays()
{
    pinMode(RELAY1, OUTPUT);
    pinMode(RELAY2, OUTPUT);
    pinMode(RELAY3, OUTPUT);
    // HW-316 Active LOW
    // HIGH = OFF
    digitalWrite(RELAY1, HIGH);
    digitalWrite(RELAY2, HIGH);
    digitalWrite(RELAY3, HIGH);
}

// OPEN LOCKER
void openLocker(int relayPin, int lockerNumber)
{
    Serial.println();
    Serial.println("==============================");
    Serial.print("OPENING LOCKER ");
    Serial.println(lockerNumber);
    Serial.println("==============================");
    // Relay ON
    digitalWrite(relayPin, LOW);
    // จ่ายไฟให้กลอน 0.5 วินาที
    delay(500);
    // Relay OFF
    digitalWrite(relayPin, HIGH);
    Serial.println();
    Serial.print("LOCKER ");
    Serial.print(lockerNumber);
    Serial.println(" OPENED");
}

// PARSE DATA
// Arduino:width,length,height,locker
// เช่น:13.8,5.3,10.8,S
bool parseParcelData(String data)
{
    int comma1 = data.indexOf(',');
    if (comma1 == -1)
        return false;
    int comma2 =
        data.indexOf(',', comma1 + 1);
    if (comma2 == -1)
        return false;
    int comma3 =
        data.indexOf(',', comma2 + 1);
    if (comma3 == -1)
        return false;
    String widthText =
        data.substring(0, comma1);
    String lengthText =
        data.substring(comma1 + 1, comma2);
    String heightText =
        data.substring(comma2 + 1, comma3);
    String lockerText =
        data.substring(comma3 + 1);
    lockerText.trim();
    if (lockerText.length() == 0)
        return false;
    parcel.width =
        widthText.toFloat();
    parcel.length =
        lengthText.toFloat();
    parcel.height =
        heightText.toFloat();
    parcel.locker =
        lockerText.charAt(0);
    // ตรวจ locker code
    if (
        parcel.locker != 'S' &&
        parcel.locker != 'M' &&
        parcel.locker != 'L' &&
        parcel.locker != 'X')
    {
        return false;
    }
    return true;
}

// CHECK PARCEL PRESENT
// กันกรณีพื้นที่ว่างส่ง: 0.0,0.0,0.0,S
bool parcelDetected()
{
    // ถ้าทั้งสามด้านเล็กกว่า 1 cm
    // ถือว่ายังไม่มีพัสดุ
    if (
        parcel.width < 1.0 &&
        parcel.length < 1.0 &&
        parcel.height < 1.0)
    {
        return false;
    }
    return true;
}

// PRINT PARCEL INFORMATION
void printParcel()
{
    Serial.println();
    Serial.println("------------------------------");
    Serial.println("PARCEL DETECTED");
    Serial.println("------------------------------");
    Serial.print("Width  : ");
    Serial.print(parcel.width, 1);
    Serial.println(" cm");
    Serial.print("Length : ");
    Serial.print(parcel.length, 1);
    Serial.println(" cm");
    Serial.print("Height : ");
    Serial.print(parcel.height, 1);
    Serial.println(" cm");
    Serial.print("Size   : ");
    Serial.println(parcel.locker);
    Serial.println("------------------------------");
}

// PROCESS LOCKER
void processLocker()
{
    // SMALL
    if (parcel.locker == 'S')
    {
        Serial.println("Selected : LOCKER 1 - SMALL");
        openLocker(RELAY1, 1);
        Serial.println();
        Serial.println("================================");
        Serial.println("PLEASE PUT THE PARCEL");
        Serial.println("IN LOCKER 1 (SMALL)");
        Serial.println("================================");
        systemState = DONE;
    }
    // MEDIUM
    else if (parcel.locker == 'M')
    {
        Serial.println("Selected : LOCKER 2 - MEDIUM");
        openLocker(RELAY2, 2);
        Serial.println();
        Serial.println("================================");
        Serial.println("PLEASE PUT THE PARCEL");
        Serial.println("IN LOCKER 2 (MEDIUM)");
        Serial.println("================================");
        systemState = DONE;
    }
    // LARGE
    else if (parcel.locker == 'L')
    {
        Serial.println("Selected : LOCKER 3 - LARGE");
        openLocker(RELAY3, 3);
        Serial.println();
        Serial.println("================================");
        Serial.println("PLEASE PUT THE PARCEL");
        Serial.println("IN LOCKER 3 (LARGE)");
        Serial.println("================================");
        systemState = DONE;
    }
    // TOO LARGE
    else if (parcel.locker == 'X')
    {
        Serial.println();
        Serial.println("================================");
        Serial.println("PARCEL TOO LARGE");
        Serial.println("NO LOCKER AVAILABLE");
        Serial.println("================================");
        systemState = DONE;
    }
}

// READ UART
void readArduino()
{
    if (!Serial2.available())
        return;
    String data =
        Serial2.readStringUntil('\n');
    data.trim();
    if (data.length() == 0)
        return;
    // Ultrasonic Error
    if (data == "E")
    {
        Serial.println("Ultrasonic Error");
        return;
    }
    // Parse
    if (!parseParcelData(data))
    {
        Serial.print("Invalid Data : ");
        Serial.println(data);
        return;
    }
    // ยังไม่มีพัสดุ
    if (!parcelDetected())
    {
        Serial.println("Waiting for parcel...");
        return;
    }
    // พบพัสดุ
    Serial.print("UNO -> ESP32 : ");
    Serial.println(data);
    printParcel();
    // เลือกและเปิดตู้
    processLocker();
}
// SETUP
void setup()
{
    // ESP32 Serial Monitor
    Serial.begin(115200);
    // UART Arduino -> ESP32
    Serial2.begin(
        9600,
        SERIAL_8N1,
        RXD2,
        TXD2);
    Serial2.setTimeout(200);
    // Relay
    initRelays();
    Serial.println();
    Serial.println("================================");
    Serial.println("       SMART LOCKER SYSTEM");
    Serial.println("================================");
    Serial.println("UART  : READY");
    Serial.println("Relay : READY");
    Serial.println();
    Serial.println("Waiting for parcel...");
    Serial.println();
}
// LOOP
void loop()
{
    // ทำงานเฉพาะตอนยังไม่เสร็จ
    if (systemState == WAITING_PARCEL)
    {
        readArduino();
    }
    // ถ้า DONE จะไม่อ่าน/ไม่เปิด Relay ซ้ำ
}