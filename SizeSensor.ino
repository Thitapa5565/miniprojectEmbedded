//Ultrasonic X : Width
#define TRIG_X 11
#define ECHO_X 12

//Ultrasonic Y : Length
#define TRIG_Y 9
#define ECHO_Y 10

//Ultrasonic Z : Height
#define TRIG_Z 2
#define ECHO_Z 3

// BASE DISTANCE
// ระยะจาก Sensor ถึงผนังตอนพื้นที่ว่าง
float BASE_X = 22.14;
float BASE_Y = 16.91;
float BASE_Z = 18.49;

// NEW: LOCKER SIZE
// ขนาดพื้นที่ภายในตู้จริง
// Width x Length x Height
const float LOCKER_S_WIDTH = 15.0;
const float LOCKER_S_LENGTH = 18.0;
const float LOCKER_S_HEIGHT = 9.5;

const float LOCKER_M_WIDTH = 15.0;
const float LOCKER_M_LENGTH = 18.0;
const float LOCKER_M_HEIGHT = 14.5;

const float LOCKER_L_WIDTH = 15.0;
const float LOCKER_L_LENGTH = 18.0;
const float LOCKER_L_HEIGHT = 19.5;

// NEW: จำนวนครั้งที่อ่าน Ultrasonic
const int SAMPLE_COUNT = 5;

// DATA STRUCTURES
struct DistanceData
{
    float x;
    float y;
    float z;
};

struct ParcelSize
{
    float width;
    float length;
    float height;
    float volume;
};

// INITIALIZE ULTRASONIC
void initUltrasonic()
{
    pinMode(TRIG_X, OUTPUT);
    pinMode(ECHO_X, INPUT);

    pinMode(TRIG_Y, OUTPUT);
    pinMode(ECHO_Y, INPUT);

    pinMode(TRIG_Z, OUTPUT);
    pinMode(ECHO_Z, INPUT);

    digitalWrite(TRIG_X, LOW);
    digitalWrite(TRIG_Y, LOW);
    digitalWrite(TRIG_Z, LOW);
}

// READ ONE ULTRASONIC
float readDistanceCM(int trigPin, int echoPin)
{
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);

    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);

    digitalWrite(trigPin, LOW);

    unsigned long duration = pulseIn(echoPin, HIGH, 30000UL);

    if (duration == 0)
    {
        return -1.0;
    }

    float distance = (duration * 0.0343) / 2.0;

    return distance;
}

// NEW: READ AVERAGE DISTANCE
// อ่านหลายครั้งเพื่อลดค่ากระโดดของ Ultrasonic
float readAverageDistanceCM(int trigPin, int echoPin)
{
    float total = 0.0;
    int validCount = 0;

    for (int i = 0; i < SAMPLE_COUNT; i++)
    {
        float distance = readDistanceCM(trigPin, echoPin);

        if (distance >= 0)
        {
            total += distance;
            validCount++;
        }

        delay(40);
    }

    // ต้องอ่านสำเร็จอย่างน้อย 3 ครั้ง
    if (validCount < 3)
    {
        return -1.0;
    }

    return total / validCount;
}

// CHANGED: READ ALL SENSORS
// ใช้ค่าเฉลี่ยแทนการอ่านเพียงครั้งเดียว
DistanceData readAllDistances()
{
    DistanceData data;

    data.x = readAverageDistanceCM(TRIG_X, ECHO_X);
    delay(60);

    data.y = readAverageDistanceCM(TRIG_Y, ECHO_Y);
    delay(60);

    data.z = readAverageDistanceCM(TRIG_Z, ECHO_Z);
    delay(60);

    return data;
}

// CHECK SENSOR VALIDITY
bool isDistanceValid(DistanceData data)
{
    if (data.x < 0)
        return false;

    if (data.y < 0)
        return false;

    if (data.z < 0)
        return false;

    return true;
}

// CALCULATE PARCEL SIZE
ParcelSize calculateParcelSize(DistanceData distance)
{
    ParcelSize parcel;

    float sizeX = BASE_X - distance.x;
    float sizeY = BASE_Y - distance.y;

    parcel.height = BASE_Z - distance.z;

    if (sizeX < 0)
        sizeX = 0;

    if (sizeY < 0)
        sizeY = 0;

    if (parcel.height < 0)
        parcel.height = 0;

    // กำหนดด้านสั้นเป็น Width
    // กำหนดด้านยาวเป็น Length
    if (sizeX <= sizeY)
    {
        parcel.width = sizeX;
        parcel.length = sizeY;
    }
    else
    {
        parcel.width = sizeY;
        parcel.length = sizeX;
    }

    parcel.volume = parcel.width * parcel.length * parcel.height;

    return parcel;
}

// SORT DIMENSIONS
// Small -> Large
void sortDimensions(float &a, float &b, float &c)
{
    float temp;

    if (a > b)
    {
        temp = a;
        a = b;
        b = temp;
    }

    if (b > c)
    {
        temp = b;
        b = c;
        c = temp;
    }

    if (a > b)
    {
        temp = a;
        a = b;
        b = temp;
    }
}

// NEW: CHECK PARCEL FIT
// หมุนพัสดุได้เพื่อหาทิศที่สามารถใส่ตู้ได้
bool canFitParcel(ParcelSize parcel, float lockerWidth, float lockerLength, float lockerHeight)
{
    float p1 = parcel.width;
    float p2 = parcel.length;
    float p3 = parcel.height;

    float l1 = lockerWidth;
    float l2 = lockerLength;
    float l3 = lockerHeight;

    sortDimensions(p1, p2, p3);
    sortDimensions(l1, l2, l3);

    if (p1 <= l1 && p2 <= l2 && p3 <= l3)
    {
        return true;
    }

    return false;
}

// CHANGED: SELECT MINIMUM REQUIRED LOCKER
// S = 15 x 18 x 9.5 cm
// M = 15 x 18 x 14.5 cm
// L = 15 x 18 x 19.5 cm
char selectLockerSize(ParcelSize parcel)
{
    if (canFitParcel(parcel, LOCKER_S_WIDTH, LOCKER_S_LENGTH, LOCKER_S_HEIGHT))
    {
        return 'S';
    }

    if (canFitParcel(parcel, LOCKER_M_WIDTH, LOCKER_M_LENGTH, LOCKER_M_HEIGHT))
    {
        return 'M';
    }

    if (canFitParcel(parcel, LOCKER_L_WIDTH, LOCKER_L_LENGTH, LOCKER_L_HEIGHT))
    {
        return 'L';
    }

    return 'X';
}

// CHECK PARCEL PRESENT
bool parcelDetected(ParcelSize parcel)
{
    if (parcel.width < 1.0 &&
        parcel.length < 1.0 &&
        parcel.height < 1.0)
    {
        return false;
    }

    return true;
}

// CHANGED: SEND DATA TO ESP32
// Format:
// SIZE,width,length,height,minimumLocker
//
// Example:
// SIZE,8.4,15.2,12.7,M
void sendParcelData(ParcelSize parcel)
{
    char locker = selectLockerSize(parcel);

    Serial.print("SIZE,");
    Serial.print(parcel.width, 1);
    Serial.print(",");
    Serial.print(parcel.length, 1);
    Serial.print(",");
    Serial.print(parcel.height, 1);
    Serial.print(",");
    Serial.println(locker);
}

// MEASUREMENT PROCESS
void measurementProcess()
{
    DistanceData distance = readAllDistances();

    if (!isDistanceValid(distance))
    {
        Serial.println("ERROR,SENSOR");
        return;
    }

    ParcelSize parcel = calculateParcelSize(distance);

    if (!parcelDetected(parcel))
    {
        Serial.println("ERROR,NO_PARCEL");
        return;
    }

    sendParcelData(parcel);
}

// SETUP
void setup()
{
    // CHANGED: UART ใช้สื่อสารสองทางกับ ESP32
    // Arduino TX D1 -> ESP32 RX GPIO16
    // Arduino RX D0 <- ESP32 TX GPIO17
    Serial.begin(9600);
    Serial.setTimeout(200);

    initUltrasonic();
}

// LOOP
void loop()
{
    // CHANGED:
    // ไม่วัดวนตลอดเวลาแล้ว
    // รอคำสั่ง MEASURE จาก ESP32
    if (Serial.available())
    {
        String command = Serial.readStringUntil('\n');
        command.trim();

        if (command == "MEASURE")
        {
            measurementProcess();
        }
    }
}