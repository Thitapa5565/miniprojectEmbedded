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
float BASE_X = 22.5;
float BASE_Y = 18.5;
float BASE_Z = 17.2;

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
    // Timeout
    if (duration == 0)
    {
        return -1.0;
    }
    float distance = (duration * 0.0343) / 2.0;
    return distance;
}

// READ ALL SENSORS
DistanceData readAllDistances()
{
    DistanceData data;
    data.x = readDistanceCM(TRIG_X, ECHO_X);
    delay(60);
    data.y = readDistanceCM(TRIG_Y, ECHO_Y);
    delay(60);
    data.z = readDistanceCM(TRIG_Z, ECHO_Z);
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
    parcel.width =
        BASE_X - distance.x;
    parcel.length =
        BASE_Y - distance.y;
    parcel.height =
        BASE_Z - distance.z;
    // ป้องกันค่าติดลบ
    if (parcel.width < 0)
        parcel.width = 0;
    if (parcel.length < 0)
        parcel.length = 0;
    if (parcel.height < 0)
        parcel.height = 0;
    parcel.volume =
        parcel.width *
        parcel.length *
        parcel.height;
    return parcel;
}

// SORT DIMENSIONS
// Small -> Large
void sortDimensions(
    float &a,
    float &b,
    float &c)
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

// SELECT LOCKER
// S = 10 x 20 x 20
// M = 15 x 20 x 20
// L = 20 x 20 x 20
char selectLockerSize(ParcelSize parcel)
{
    float a = parcel.width;
    float b = parcel.length;
    float c = parcel.height;
    sortDimensions(a, b, c);
    if (
        a <= 10.0 &&
        b <= 20.0 &&
        c <= 20.0)
    {
        return 'S';
    }
    if (
        a <= 15.0 &&
        b <= 20.0 &&
        c <= 20.0)
    {
        return 'M';
    }
    if (
        a <= 20.0 &&
        b <= 20.0 &&
        c <= 20.0)
    {
        return 'L';
    }
    return 'X';
}

// SEND DATA TO ESP32
// Format:width,length,height,locker
// Example: 8.4,15.2,12.7,S
void sendParcelData(ParcelSize parcel)
{
    char locker = selectLockerSize(parcel);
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
    // ถ้ามี Sensor ตัวใดตัวหนึ่ง Timeout
    if (!isDistanceValid(distance))
    {
        Serial.println("E");
        return;
    }
    ParcelSize parcel = calculateParcelSize(distance);
    sendParcelData(parcel);
}
// SETUP
void setup()
{
    //Arduino UNO Hardware UART D1 ส่งไป ESP32
    Serial.begin(9600);
    initUltrasonic();
    delay(1000);
}

// LOOP
void loop()
{
    measurementProcess();
    delay(1000);
}