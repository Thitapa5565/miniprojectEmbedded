#include <Wire.h>
#include <Keypad.h>
#include <Keypad_I2C.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>

// UART
#define RXD2 16
#define TXD2 17

// RELAY HW-316
// Active LOW
#define RELAY1 23
#define RELAY2 22
#define RELAY3 21

// LOCK FEEDBACK
#define LOCK_FEEDBACK1 25
#define LOCK_FEEDBACK2 26
#define LOCK_FEEDBACK3 14

// CONFIRM SWITCH
#define CONFIRM_SWITCH 13

// I2C
#define I2C_SDA 32
#define I2C_SCL 33

// I2C ADDRESS
// Scan แล้วพบจริง
#define KEYPAD_PCF_ADDRESS 0x20
#define LCD_ADDRESS 0x27

// LCD CONFIGURATION
#define LCD_COLS 16
#define LCD_ROWS 2

// RELAY CONFIGURATION
const int RELAY_ON = LOW;
const int RELAY_OFF = HIGH;

// LOCK FEEDBACK LOGIC
// LOCKED = 0
// UNLOCKED = 1
const int LOCKED_LEVEL = LOW;

// LOCK CONFIGURATION
// แก้จาก 500 ms เป็น 1000 ms
// เพราะทดสอบจริงแล้วกลอนเปิดได้
const unsigned long LOCK_PULSE_TIME = 1000;
const unsigned long LOCK_WAIT_TIMEOUT = 120000;

// UART CONFIGURATION
const unsigned long MEASURE_TIMEOUT = 5000;

// TRACKING CONFIGURATION
const int MAX_TRACKING_LENGTH = 20;

// LCD
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);

// NVS
Preferences preferences;

// KEYPAD CONFIGURATION
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] =
{
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

// PCF8574 PIN
//
// Keypad R1 -> P7
// Keypad R2 -> P6
// Keypad R3 -> P5
// Keypad R4 -> P4
//
// Keypad C1 -> P3
// Keypad C2 -> P2
// Keypad C3 -> P1
// Keypad C4 -> P0
byte rowPins[ROWS] = {7, 6, 5, 4};
byte colPins[COLS] = {3, 2, 1, 0};

// CHANGED:
// ใช้ Keypad_I2C แทนการ Scan PCF8574 เอง
Keypad_I2C keypad(
    makeKeymap(keys),
    rowPins,
    colPins,
    ROWS,
    COLS,
    KEYPAD_PCF_ADDRESS,
    PCF8574
);

// LOCKER PIN
const int RELAY_PINS[3] =
{
    RELAY1,
    RELAY2,
    RELAY3
};

const int FEEDBACK_PINS[3] =
{
    LOCK_FEEDBACK1,
    LOCK_FEEDBACK2,
    LOCK_FEEDBACK3
};

// CHANGED: SYSTEM STATE
// เติม STATE_ เพื่อไม่ให้ IDLE ชนกับ Keypad.h
enum SystemState
{
    STATE_IDLE,
    STATE_SENDER_ENTER_TRACKING,
    STATE_SENDER_PLACE_PARCEL,
    STATE_SENDER_WAIT_MEASURE,
    STATE_SENDER_WAIT_CLOSE,
    STATE_RECEIVER_ENTER_TRACKING,
    STATE_RECEIVER_CONFIRM_OPEN,
    STATE_RECEIVER_WAIT_CLOSE
};

SystemState systemState = STATE_IDLE;

// PARCEL DATA
struct ParcelData
{
    float width;
    float length;
    float height;
    char minimumLocker;
};

ParcelData parcel;

// LOCKER DATA
struct LockerData
{
    bool occupied;
    String tracking;
    float width;
    float length;
    float height;
};

LockerData lockers[3];

// NVS KEY
const char *OCCUPIED_KEYS[3] =
{
    "occ1",
    "occ2",
    "occ3"
};

const char *TRACKING_KEYS[3] =
{
    "track1",
    "track2",
    "track3"
};

const char *WIDTH_KEYS[3] =
{
    "width1",
    "width2",
    "width3"
};

const char *LENGTH_KEYS[3] =
{
    "length1",
    "length2",
    "length3"
};

const char *HEIGHT_KEYS[3] =
{
    "height1",
    "height2",
    "height3"
};

// TRANSACTION DATA
String trackingInput = "";
String pendingTracking = "";

int activeLocker = -1;

bool unlockDetected = false;

unsigned long lockActionTime = 0;
unsigned long measureRequestTime = 0;

// INITIALIZE RELAY
void initRelays()
{
    digitalWrite(RELAY1, RELAY_OFF);
    digitalWrite(RELAY2, RELAY_OFF);
    digitalWrite(RELAY3, RELAY_OFF);
    pinMode(RELAY1, OUTPUT);
    pinMode(RELAY2, OUTPUT);
    pinMode(RELAY3, OUTPUT);
    digitalWrite(RELAY1, RELAY_OFF);
    digitalWrite(RELAY2, RELAY_OFF);
    digitalWrite(RELAY3, RELAY_OFF);
}

// INITIALIZE LOCK FEEDBACK
void initLockFeedback()
{
    pinMode(LOCK_FEEDBACK1, INPUT_PULLUP);
    pinMode(LOCK_FEEDBACK2, INPUT_PULLUP);
    pinMode(LOCK_FEEDBACK3, INPUT_PULLUP);
}

// INITIALIZE CONFIRM SWITCH
void initConfirmSwitch()
{
    pinMode(CONFIRM_SWITCH, INPUT_PULLUP);
}

// LCD PRINT LINE
void lcdPrintLine(int row, String text)
{
    if (text.length() > LCD_COLS)
    {
        text = text.substring(0, LCD_COLS);
    }
    lcd.setCursor(0, row);
    for (int i = 0; i < LCD_COLS; i++)
    {
        lcd.print(" ");
    }
    lcd.setCursor(0, row);
    lcd.print(text);
}

// LCD DISPLAY
void showLCD(String line1, String line2)
{
    lcdPrintLine(0, line1);
    lcdPrintLine(1, line2);
}

// IDLE SCREEN
void showIdleScreen()
{
    showLCD("SMART LOCKER", "A:SEND B:RECEIVE");
}

// READ KEYPAD
// CHANGED:
// ใช้ Keypad_I2C library
char readKeypad()
{
    char key = keypad.getKey();
    return key;
}

// CONFIRM SWITCH DEBOUNCE
bool confirmPressed()
{
    static int lastReading = HIGH;
    static int stableState = HIGH;
    static unsigned long lastChangeTime = 0;
    int reading = digitalRead(CONFIRM_SWITCH);
    if (reading != lastReading)
    {
        lastReading = reading;
        lastChangeTime = millis();
    }
    if (millis() - lastChangeTime >= 50)
    {
        if (reading != stableState)
        {
            stableState = reading;
            if (stableState == LOW)
            {
                return true;
            }
        }
    }
    return false;
}

// LOAD LOCKER DATA FROM NVS
void loadLockerData()
{
    for (int i = 0; i < 3; i++)
    {
        lockers[i].occupied = preferences.getBool(OCCUPIED_KEYS[i], false);
        lockers[i].tracking = preferences.getString(TRACKING_KEYS[i], "");
        lockers[i].width = preferences.getFloat(WIDTH_KEYS[i], 0.0);
        lockers[i].length = preferences.getFloat(LENGTH_KEYS[i], 0.0);
        lockers[i].height = preferences.getFloat(HEIGHT_KEYS[i], 0.0);
    }
}

// SAVE LOCKER DATA
void saveLockerData(int lockerIndex)
{
    preferences.putBool(OCCUPIED_KEYS[lockerIndex], lockers[lockerIndex].occupied);
    preferences.putString(TRACKING_KEYS[lockerIndex], lockers[lockerIndex].tracking);
    preferences.putFloat(WIDTH_KEYS[lockerIndex], lockers[lockerIndex].width);
    preferences.putFloat(LENGTH_KEYS[lockerIndex], lockers[lockerIndex].length);
    preferences.putFloat(HEIGHT_KEYS[lockerIndex], lockers[lockerIndex].height);
}

// CLEAR LOCKER DATA
void clearLockerData(int lockerIndex)
{
    lockers[lockerIndex].occupied = false;
    lockers[lockerIndex].tracking = "";
    lockers[lockerIndex].width = 0.0;
    lockers[lockerIndex].length = 0.0;
    lockers[lockerIndex].height = 0.0;
    saveLockerData(lockerIndex);
}

// CLEAR ALL LOCKER DATA
// ใช้เฉพาะตอนต้องการล้างข้อมูลทดสอบ
void clearAllLockerData()
{
    for (int i = 0; i < 3; i++)
    {
        clearLockerData(i);
    }
}

// PRINT LOCKER STATUS
void printLockerStatus()
{
    Serial.println();
    Serial.println("------------------------------");
    Serial.println("LOCKER STATUS");
    Serial.println("------------------------------");
    for (int i = 0; i < 3; i++)
    {
        Serial.print("Locker ");
        Serial.print(i + 1);
        Serial.print(" : ");
        if (lockers[i].occupied)
        {
            Serial.print("OCCUPIED | ");
            Serial.println(lockers[i].tracking);
        }
        else
        {
            Serial.println("EMPTY");
        }
    }
    Serial.println("------------------------------");
}

// FIND TRACKING
int findLockerByTracking(String tracking)
{
    for (int i = 0; i < 3; i++)
    {
        if (lockers[i].occupied && lockers[i].tracking == tracking)
        {
            return i;
        }
    }
    return -1;
}

// SELECT AVAILABLE LOCKER
// Minimum S
// S -> M -> L
// Minimum M
// M -> L
// Minimum L
// L
int selectAvailableLocker(char minimumLocker)
{
    int startIndex = -1;
    if (minimumLocker == 'S')
    {
        startIndex = 0;
    }
    else if (minimumLocker == 'M')
    {
        startIndex = 1;
    }
    else if (minimumLocker == 'L')
    {
        startIndex = 2;
    }
    else
    {
        return -1;
    }
    for (int i = startIndex; i < 3; i++)
    {
        if (!lockers[i].occupied)
        {
            return i;
        }
    }
    return -1;
}

// CHECK LOCK STATUS
bool isLockerLocked(int lockerIndex)
{
    int value = digitalRead(FEEDBACK_PINS[lockerIndex]);
    return value == LOCKED_LEVEL;
}

// OPEN LOCKER
// CHANGED:
// Relay ON 1000 ms
// ระหว่างนั้นตรวจว่า Feedback เคยเป็น UNLOCKED หรือไม่
void openLocker(int lockerIndex)
{
    activeLocker = lockerIndex;
    unlockDetected = false;
    Serial.println();
    Serial.print("OPENING LOCKER ");
    Serial.println(lockerIndex + 1);
    Serial.print("Feedback Before : ");
    Serial.println(digitalRead(FEEDBACK_PINS[lockerIndex]));
    // Relay ON
    digitalWrite(RELAY_PINS[lockerIndex], RELAY_ON);
    Serial.println("RELAY ON");
    unsigned long startTime = millis();

    while (millis() - startTime < LOCK_PULSE_TIME)
    {
        int feedbackState = digitalRead(FEEDBACK_PINS[lockerIndex]);
        // UNLOCKED = 1
        if (feedbackState == HIGH)
        {
            unlockDetected = true;
        }
        delay(10);
    }

    // Relay OFF
    digitalWrite(RELAY_PINS[lockerIndex], RELAY_OFF);
    lockActionTime = millis();
    Serial.println("RELAY OFF");
    Serial.print("Unlock Detected : ");
    if (unlockDetected)
    {
        Serial.println("YES");
    }
    else
    {
        Serial.println("NO");
    }
    Serial.print("Feedback After : ");
    Serial.println(digitalRead(FEEDBACK_PINS[lockerIndex]));
    Serial.println("WAITING FOR DOOR CLOSE");
    showLCD(
        String("LOCKER ") + String(lockerIndex + 1) + " OPEN",
        "PLEASE CLOSE"
    );
}

// RESET TO IDLE
void returnToIdle()
{
    systemState = STATE_IDLE;
    trackingInput = "";
    pendingTracking = "";
    activeLocker = -1;
    unlockDetected = false;
    showIdleScreen();
}

// SHOW TRACKING INPUT
void showTrackingInput()
{
    String visibleTracking = trackingInput;
    if (visibleTracking.length() > LCD_COLS)
    {
        visibleTracking = visibleTracking.substring(
            visibleTracking.length() - LCD_COLS
        );
    }
    showLCD("TRACKING:", visibleTracking);
}

// START SENDER
void startSender()
{
    trackingInput = "";
    systemState = STATE_SENDER_ENTER_TRACKING;
    showLCD("SEND PARCEL", "ENTER TRACKING");
    Serial.println();
    Serial.println("SENDER MODE");
}

// START RECEIVER
void startReceiver()
{
    trackingInput = "";
    systemState = STATE_RECEIVER_ENTER_TRACKING;
    showLCD("RECEIVE PARCEL", "ENTER TRACKING");
    Serial.println();
    Serial.println("RECEIVER MODE");
}

// HANDLE TRACKING INPUT
void handleTrackingKey(char key)
{
    // Delete
    if (key == '*')
    {
        if (trackingInput.length() > 0)
        {
            trackingInput.remove(trackingInput.length() - 1);
        }
        showTrackingInput();
        return;
    }
    // Cancel
    if (key == '#')
    {
        returnToIdle();
        return;
    }
    // Prototype
    // รองรับ 0-9 และ A-D จาก Keypad
    if ((key >= '0' && key <= '9') ||
        (key >= 'A' && key <= 'D'))
    {
        if (trackingInput.length() < MAX_TRACKING_LENGTH)
        {
            trackingInput += key;
        }
        showTrackingInput();
    }
}

// HANDLE KEYPAD
void handleKeypad()
{
    char key = readKeypad();
    if (!key)
    {
        return;
    }
    Serial.print("Key : ");
    Serial.println(key);
    // Main Menu
    if (systemState == STATE_IDLE)
    {
        if (key == 'A')
        {
            startSender();
        }
        else if (key == 'B')
        {
            startReceiver();
        }
        return;
    }
    // Tracking Input
    if (systemState == STATE_SENDER_ENTER_TRACKING ||
        systemState == STATE_RECEIVER_ENTER_TRACKING)
    {
        handleTrackingKey(key);
        return;
    }
}

// SEND MEASURE COMMAND
void requestMeasurement()
{
    // ล้างข้อมูล UART เก่าก่อน
    while (Serial2.available())
    {
        Serial2.read();
    }
    Serial2.println("MEASURE");
    measureRequestTime = millis();
    systemState = STATE_SENDER_WAIT_MEASURE;
    showLCD("MEASURING...", "PLEASE WAIT");
    Serial.println("ESP32 -> UNO : MEASURE");
}

// CONFIRM BUTTON PROCESS
void handleConfirm()
{
    if (!confirmPressed())
    {
        return;
    }
    Serial.println("CONFIRM PRESSED");
    // Sender Tracking Confirm
    if (systemState == STATE_SENDER_ENTER_TRACKING)
    {
        if (trackingInput.length() == 0)
        {
            showLCD("TRACKING EMPTY", "ENTER NUMBER");
            return;
        }
        if (findLockerByTracking(trackingInput) != -1)
        {
            showLCD("TRACKING EXISTS", "USE NEW NUMBER");
            delay(1500);
            returnToIdle();
            return;
        }
        pendingTracking = trackingInput;
        systemState = STATE_SENDER_PLACE_PARCEL;
        showLCD("PLACE PARCEL", "PRESS OK READY");
        return;
    }
    // Sender Parcel Ready
    if (systemState == STATE_SENDER_PLACE_PARCEL)
    {
        requestMeasurement();
        return;
    }
    // Receiver Tracking Confirm
    if (systemState == STATE_RECEIVER_ENTER_TRACKING)
    {
        if (trackingInput.length() == 0)
        {
            showLCD("TRACKING EMPTY", "ENTER NUMBER");
            return;
        }
        int lockerIndex = findLockerByTracking(trackingInput);
        if (lockerIndex == -1)
        {
            showLCD("NOT FOUND", "CHECK TRACKING");
            delay(1500);
            returnToIdle();
            return;
        }
        activeLocker = lockerIndex;
        pendingTracking = trackingInput;
        systemState = STATE_RECEIVER_CONFIRM_OPEN;
        showLCD(
            String("FOUND LOCKER ") + String(lockerIndex + 1),
            "PRESS OK TO OPEN"
        );
        return;
    }
    // Receiver Open Confirm
    if (systemState == STATE_RECEIVER_CONFIRM_OPEN)
    {
        systemState = STATE_RECEIVER_WAIT_CLOSE;
        openLocker(activeLocker)
        return;
    }
}

// PARSE SIZE DATA
// Format:
// SIZE,width,length,height,minimumLocker
// Example:
// SIZE,8.4,15.2,12.7,M
bool parseParcelData(String data)
{
    int comma1 = data.indexOf(',');
    int comma2 = data.indexOf(',', comma1 + 1);
    int comma3 = data.indexOf(',', comma2 + 1);
    int comma4 = data.indexOf(',', comma3 + 1);
    if (comma1 == -1 ||
        comma2 == -1 ||
        comma3 == -1 ||
        comma4 == -1)
    {
        return false;
    }
    String command = data.substring(0, comma1);
    String widthText = data.substring(comma1 + 1, comma2);
    String lengthText = data.substring(comma2 + 1, comma3);
    String heightText = data.substring(comma3 + 1, comma4);
    String lockerText = data.substring(comma4 + 1);
    command.trim();
    lockerText.trim();
    if (command != "SIZE")
    {
        return false;
    }
    if (lockerText.length() == 0)
    {
        return false;
    }
    parcel.width = widthText.toFloat();
    parcel.length = lengthText.toFloat();
    parcel.height = heightText.toFloat();
    parcel.minimumLocker = lockerText.charAt(0);
    return true;
}

// HANDLE UART FROM ARDUINO
void handleArduinoUART()
{
    if (systemState != STATE_SENDER_WAIT_MEASURE)
    {
        return;
    }
    // Measurement Timeout
    if (millis() - measureRequestTime > MEASURE_TIMEOUT)
    {
        showLCD("MEASURE TIMEOUT", "PRESS OK RETRY");
        systemState = STATE_SENDER_PLACE_PARCEL;
        return;
    }
    if (!Serial2.available())
    {
        return;
    }
    String data = Serial2.readStringUntil('\n');
    data.trim();
    if (data.length() == 0)
    {
        return;
    }
    Serial.print("UNO -> ESP32 : ");
    Serial.println(data);
    // Sensor Error
    if (data == "ERROR,SENSOR")
    {
        showLCD("SENSOR ERROR", "PRESS OK RETRY");
        systemState = STATE_SENDER_PLACE_PARCEL;
        return;
    }
    // No Parcel
    if (data == "ERROR,NO_PARCEL")
    {
        showLCD("NO PARCEL FOUND", "PRESS OK RETRY");
        systemState = STATE_SENDER_PLACE_PARCEL;
        return;
    }
    // UART Data Error
    if (!parseParcelData(data))
    {
        showLCD("UART DATA ERROR", "PRESS OK RETRY");
        systemState = STATE_SENDER_PLACE_PARCEL;
        return;
    }
    Serial.println();
    Serial.println("PARCEL DATA");
    Serial.print("Width  : ");
    Serial.println(parcel.width);
    Serial.print("Length : ");
    Serial.println(parcel.length);
    Serial.print("Height : ");
    Serial.println(parcel.height);
    Serial.print("Minimum Locker : ");
    Serial.println(parcel.minimumLocker);
    // Parcel Too Large
    if (parcel.minimumLocker == 'X')
    {
        showLCD("PARCEL TOO LARGE", "NO LOCKER");
        delay(2000);
        returnToIdle();
        return;
    }
    // Arduino หา Minimum Required Locker
    // ESP32 หาตู้ว่างจริง
    int selectedLocker = selectAvailableLocker(parcel.minimumLocker);
    if (selectedLocker == -1)
    {
        showLCD("LOCKER FULL", "NO SPACE");
        Serial.println("ERROR : NO AVAILABLE LOCKER");
        delay(2000);
        returnToIdle();
        return;
    }
    activeLocker = selectedLocker;
    Serial.print("Selected Locker : ");
    Serial.println(activeLocker + 1);
    systemState = STATE_SENDER_WAIT_CLOSE;
    openLocker(activeLocker);
}

// COMPLETE DEPOSIT
void completeDeposit()
{
    lockers[activeLocker].occupied = true;
    lockers[activeLocker].tracking = pendingTracking;
    lockers[activeLocker].width = parcel.width;
    lockers[activeLocker].length = parcel.length;
    lockers[activeLocker].height = parcel.height;
    saveLockerData(activeLocker);
    Serial.println();
    Serial.print("Deposit Complete : Locker ");
    Serial.println(activeLocker + 1);
    showLCD(
        "DEPOSIT COMPLETE",
        String("LOCKER ") + String(activeLocker + 1)
    );
    printLockerStatus();
    delay(1500);
    returnToIdle();
}

// COMPLETE PICKUP
void completePickup()
{
    Serial.println();
    Serial.print("Pickup Complete : Locker ");
    Serial.println(activeLocker + 1);
    clearLockerData(activeLocker);
    showLCD("PICKUP COMPLETE", "THANK YOU");
    printLockerStatus();
    delay(1500);
    returnToIdle();
}

// LOCK FEEDBACK PROCESS
void handleLockFeedback()
{
    if (systemState != STATE_SENDER_WAIT_CLOSE &&
        systemState != STATE_RECEIVER_WAIT_CLOSE)
    {
        return;
    }
    int feedbackState = digitalRead(FEEDBACK_PINS[activeLocker]);
    // ถ้ายังไม่เคยตรวจพบ UNLOCKED
    if (!unlockDetected)
    {
        // UNLOCKED = HIGH
        if (feedbackState == HIGH)
        {
            unlockDetected = true;
            Serial.println("LOCK STATUS : UNLOCKED");
            Serial.println("WAITING FOR CLOSE");
        }
        // Timeout
        if (millis() - lockActionTime > LOCK_WAIT_TIMEOUT)
        {
            showLCD("LOCK SENSOR ERR", "CHECK LOCKER");
            Serial.println("ERROR : Unlock Feedback Timeout");
            delay(2000);
            returnToIdle();
        }
        return;
    }
    // เคย UNLOCKED แล้ว
    // รอให้กลับเป็น LOW = LOCKED
    if (feedbackState == LOW)
    {
        // กันสัญญาณเด้งทันทีหลัง Relay OFF
        if (millis() - lockActionTime > 500)
        {
            Serial.println("LOCK STATUS : LOCKED");
            if (systemState == STATE_SENDER_WAIT_CLOSE)
            {
                completeDeposit();
            }
            else if (systemState == STATE_RECEIVER_WAIT_CLOSE)
            {
                completePickup();
            }
            return;
        }
    }
    // Timeout
    if (millis() - lockActionTime > LOCK_WAIT_TIMEOUT)
    {
        showLCD("LOCK SENSOR ERR", "CHECK LOCKER");
        Serial.println("ERROR : Lock Feedback Timeout");
        delay(2000);
        returnToIdle();
    }
}

// SETUP
void setup()
{
    // Serial Monitor
    Serial.begin(115200);

    // UART Arduino UNO
    // ESP32 GPIO16 = RX2
    // ESP32 GPIO17 = TX2
    Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);
    Serial2.setTimeout(200);
    // I2C
    // SDA = GPIO32
    // SCL = GPIO33
    Wire.begin(I2C_SDA, I2C_SCL);
    // CHANGED:
    // Initialize Keypad_I2C
    keypad.begin();
    keypad.setDebounceTime(30);
    // LCD
    lcd.init();
    lcd.backlight();
    // Relay
    initRelays();
    // Confirm Switch
    initConfirmSwitch();
    // Lock Feedback
    initLockFeedback();
    // NVS
    preferences.begin("smartlocker", false);
    loadLockerData();
    // ใช้เฉพาะตอนต้องการล้างข้อมูลตู้ทั้งหมด
    //
    // เปิดบรรทัดนี้แล้ว Upload 1 ครั้ง
    // หลังจากนั้นให้ Comment กลับและ Upload ใหม่
    //
    // clearAllLockerData();
    Serial.println();
    Serial.println("==============================");
    Serial.println("SMART LOCKER SYSTEM");
    Serial.println("==============================");
    Serial.println("UART     : READY");
    Serial.println("Relay    : READY");
    Serial.println("Keypad   : READY");
    Serial.println("LCD      : READY");
    Serial.println("NVS      : READY");
    Serial.println("==============================");
    Serial.print("Keypad Address : 0x");
    Serial.println(KEYPAD_PCF_ADDRESS, HEX);
    Serial.print("LCD Address    : 0x");
    Serial.println(LCD_ADDRESS, HEX);
    printLockerStatus();
    showIdleScreen();
}

// LOOP
void loop()
{
    handleKeypad();
    handleConfirm();
    handleArduinoUART();
    handleLockFeedback();
}