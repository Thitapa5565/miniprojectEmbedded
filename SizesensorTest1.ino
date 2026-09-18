// PIN CONFIGURATION
// Ultrasonic X = Width
#define TRIG_X 11
#define ECHO_X 12
// Ultrasonic Y = Length
#define TRIG_Y 9
#define ECHO_Y 10
// Ultrasonic Z = Height
#define TRIG_Z 2
#define ECHO_Z 3

// BASE DISTANCE
// ระยะตอนพื้นที่ว่าง
float BASE_X = 22.5;
float BASE_Y = 18.5;
float BASE_Z = 17.2;

// DATA STRUCTURE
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

// INITIALIZATION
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

void initSystem()
{
    Serial.begin(115200);
    initUltrasonic();
    Serial.println();
    Serial.println("==============================");
    Serial.println(" Parcel Measurement System");
    Serial.println("==============================");
    Serial.println("System Ready");
}

// ULTRASONIC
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

// READ ALL SENSOR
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

// VALIDATION
bool isDistanceValid(DistanceData data)
{
    if (data.x < 0)
    {
        Serial.println("ERROR: Ultrasonic X Timeout");
        return false;
    }
    if (data.y < 0)
    {
        Serial.println("ERROR: Ultrasonic Y Timeout");
        return false;
    }
    if (data.z < 0)
    {
        Serial.println("ERROR: Ultrasonic Z Timeout");
        return false;
    }
    return true;
}

// CALCULATE PARCEL SIZE
ParcelSize calculateParcelSize(DistanceData distance)
{
    ParcelSize parcel;
    parcel.width = BASE_X - distance.x;
    parcel.length = BASE_Y - distance.y;
    parcel.height = BASE_Z - distance.z;
    if (parcel.width < 0)
    {
        parcel.width = 0;
    }
    if (parcel.length < 0)
    {
        parcel.length = 0;
    }
    if (parcel.height < 0)
    {
        parcel.height = 0;
    }
    parcel.volume = parcel.width * parcel.length * parcel.height;
    return parcel;
}

// SORT DIMENSIONS
// เรียงจากด้านเล็ก -> ใหญ่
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

// SELECT LOCKER
//
// S = 10 x 20 x 20 cm
// M = 15 x 20 x 20 cm
// L = 20 x 20 x 20 cm
char selectLockerSize(ParcelSize parcel)
{
    float a = parcel.width;
    float b = parcel.length;
    float c = parcel.height;
    sortDimensions(a, b, c);
    if (a <= 10.0 && b <= 20.0 && c <= 20.0)
    {
        return 'S';
    }
    if (a <= 15.0 && b <= 20.0 && c <= 20.0)
    {
        return 'M';
    }
    if (a <= 20.0 && b <= 20.0 && c <= 20.0)
    {
        return 'L';
    }
    return 'X';
}

// PRINT RAW SENSOR
void printDistanceData(DistanceData data)
{
    Serial.println();
    Serial.println("------ Sensor Distance ------");
    Serial.print("X : ");
    Serial.print(data.x, 1);
    Serial.println(" cm");
    Serial.print("Y : ");
    Serial.print(data.y, 1);
    Serial.println(" cm");
    Serial.print("Z : ");
    Serial.print(data.z, 1);
    Serial.println(" cm");
    Serial.println("-----------------------------");
}

// PRINT PARCEL SIZE
void printParcelSize(ParcelSize parcel)
{
    char lockerSize = selectLockerSize(parcel);
    Serial.println("------ Parcel Size ------");
    Serial.print("Width  : ");
    Serial.print(parcel.width, 1);
    Serial.println(" cm");
    Serial.print("Length : ");
    Serial.print(parcel.length, 1);
    Serial.println(" cm");
    Serial.print("Height : ");
    Serial.print(parcel.height, 1);
    Serial.println(" cm");
    Serial.print("Volume : ");
    Serial.print(parcel.volume, 1);
    Serial.println(" cm^3");
    Serial.print("Locker : ");

    if (lockerSize == 'X')
    {
        Serial.println("TOO LARGE");
    }
    else
    {
        Serial.println(lockerSize);
    }
    Serial.println("-------------------------");
}

// MEASUREMENT PROCESS
void measurementProcess()
{
    DistanceData distance = readAllDistances();
    if (!isDistanceValid(distance))
    {
        Serial.println("Measurement Failed");
        return;
    }
    printDistanceData(distance);
    ParcelSize parcel = calculateParcelSize(distance);
    printParcelSize(parcel);
}

// SETUP
void setup()
{
    initSystem();
}

// MAIN LOOP
void loop()
{
    measurementProcess();
    delay(500);
}