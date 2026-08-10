#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include "WEBPAGE.h"

/* =====================================================
   BLUETOOTH ON/OFF SWITCH
   - Bỏ comment dòng dưới để BẬT Bluetooth (Classic + BLE)
   - Giữ comment để TẮT Bluetooth → tiết kiệm ~100KB RAM
     cho WiFi/WebSocket hoạt động ổn định hơn
   ===================================================== */
// #define ENABLE_BLUETOOTH

#ifdef ENABLE_BLUETOOTH
  #include <BluetoothSerial.h>
  #include "esp_bt_main.h"
  #include "esp_bt_device.h"
  #include <BLEDevice.h>
  #include <BLEServer.h>
  #include <BLEUtils.h>
  #include <BLE2902.h>
#endif

/* =====================================================
   SPIDERBOT LIBRARY (ESP32 + PCA9685)
   Robot code by Strobosven, originally createt by Regis Hsu and Sunflower inspired by various sources
   Date: 2026-05-01
   Fight routine inspired by RobotLk body_dance
   ===================================================== */

#ifdef ENABLE_BLUETOOTH
  BluetoothSerial SerialBT;
#else
  // ---- Khi tắt Bluetooth, tạo object giả để không phải sửa 100+ dòng SerialBT ----
  class DummySerial {
  public:
    void println(const char* s = "") {}
    void println(const String &s) {}
    void print(const char* s) {}
    void print(const String &s) {}
    void begin(const char* name) {}
    void setTimeout(int t) {}
    void register_callback(void* cb) {}
    int available() { return 0; }
    char read() { return 0; }
  };
  DummySerial SerialBT;
#endif


#ifdef ENABLE_BLUETOOTH
  #define BLE_NUS_SERVICE_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
  #define BLE_NUS_RX_UUID      "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
  #define BLE_NUS_TX_UUID      "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

  BLEServer *pBLEServer = NULL;
  BLECharacteristic *pTxCharacteristic = NULL;
  bool bleDeviceConnected = false;
  String bleCommandBuffer = "";
#else
  bool bleDeviceConnected = false;
#endif

Adafruit_PWMServoDriver pca = Adafruit_PWMServoDriver(0x40);

#define SERVO_MIN  102
#define SERVO_MAX  512


int servo_channel[4][3] = {
  { 0,  1,  2},
  { 4,  5,  6},
  { 8,  9, 10},
  {12, 13, 14}
};



const float length_a = 50;
const float length_b = 80;
const float length_c = 36;
const float length_side = 65;

const float z_default = -55;
const float z_up      = -10;
const float z_dance   = -30;
const float z_boot    = -27;
const float z_down    = -100;


const float z_wave         = 90;
const float z_wave_sitting = 90;
const float x_wave         = 90;

const float x_default = 70;
const float x_offset  = 0;
const float x_offset_turn = 0;
const float x_step = 50;

const float y_default = 0;
const float y_step    = 50;

const float pi   = 3.1415926;
const float KEEP = 255;


const float spot_turn_speed  = 4;
const float leg_move_speed   = 6;
const float body_move_speed  = 4;
const float stand_seat_speed = 2;
const float wave_move_speed  = 4;
const float watchout_move_speed = 0.3f;



#define SWING_STEPS 25

const int SWING_STEPS_MIN = 20;
const int SWING_STEPS_MAX = 60;



int swing_steps_runtime = SWING_STEPS;



float easing_strength = 1.0f;



float accel_multiplier = 1.0f;



float decel_multiplier = 1.0f;

const float EASING_STRENGTH_MIN = 0.8f;
const float EASING_STRENGTH_MAX = 1.6f;
const float ACCEL_MULTIPLIER_MIN = 0.8f;
const float ACCEL_MULTIPLIER_MAX = 1.4f;
const float DECEL_MULTIPLIER_MIN = 0.9f;
const float DECEL_MULTIPLIER_MAX = 1.6f;



const float DECEL_TO_ACCEL_MIN = 1.0f;
const float DECEL_TO_ACCEL_MAX = 1.4f;

float move_speed = leg_move_speed;

float site_now[4][3];
float site_expect[4][3];
float temp_speed[4][3];


float site_start[4][3];
float move_t[4];
float move_dt[4];

volatile bool moving = false;
float current_angles[4][3];


enum RobotState {
  IDLE,
  INIT,
  STANDING,
  SITTING,
  STEP_FORWARD,
  STEP_BACKWARD,
  TURN_LEFT,
  TURN_RIGHT,
  FIGHT,
  DANCE,
  HANDWAVE,
  ROLL,
  WATCHOUT,
  CALIBRATE,
  ERROR_STATE
};

RobotState currentState  = INIT;
RobotState previousState = INIT;
RobotState pendingState  = IDLE;

unsigned long stateStartTime = 0;
const unsigned long STATE_TIMEOUT = 40000;

int globalStepCounter = 0;
int targetSteps       = 1;
const int MAX_STEPS   = 15;
/*************** WIFI CONFIG ***************/
const char* ssid = "SpiderBot";
const char* password = "66666666";
extern const char WEBPAGE[];
WebServer server(80);
WebSocketsServer webSocket(81);
int turnRepeatCounter = 0;
int turnRepeatTarget  = 0;
// new //
const unsigned long SERVO_INTERVAL = 10;
unsigned long lastServoUpdate = 0;
unsigned long lastAngleDisplay = 0;
const unsigned long ANGLE_DISPLAY_INTERVAL = 500;

int forwardPhase   = 0;
int backwardPhase  = 0;
int turnLeftPhase  = 0;
int turnRightPhase = 0;
int handwavePhase = 0;
int handwaveCount = 0;
int rollPhase = 0;
int rollCount = 0;
int watchoutPhase = 0;
int dancePhase     = 0;
int danceCount     = 0;
int danceTarget    = 2;
unsigned long dancePauseStart = 0;
unsigned long rollPauseStart = 0;
unsigned long watchoutPauseStart = 0;
const unsigned long DANCE_PAUSE_MS = 100;
const unsigned long WATCHOUT_PAUSE_MS = 3000;

bool stiltModeActive = false;
float z_ground_active = z_default;
float z_lift_active   = z_up;
const float z_ground_stilt = z_down;
const float z_lift_stilt   = z_default;
String deferredCommand = "";

const float temp_a = sqrt(pow(2 * x_default + length_side, 2) + pow(y_step, 2));
const float temp_b = 2 * (y_default + y_step) + length_side;
const float temp_c = sqrt(pow(2 * x_default + length_side, 2) + pow(2 * y_default + y_step + length_side, 2));
const float temp_alpha_arg = constrain((pow(temp_a, 2) + pow(temp_b, 2) - pow(temp_c, 2)) / 2 / temp_a / temp_b, -1.0f, 1.0f);
const float temp_alpha = acos(temp_alpha_arg);

const float turn_x1 = (temp_a - length_side) / 2;
const float turn_y1 = y_default + y_step / 2;
const float turn_x0 = turn_x1 - temp_b * cos(temp_alpha);
const float turn_y0 = temp_b * sin(temp_alpha) - turn_y1 - length_side;

bool turnLeftUseCaseA  = false;
bool turnRightUseCaseA = false;

bool forwardUseSeq2  = false;
bool backwardUseSeq2 = false;

/* =====================================================
   ULTRASONIC OBSTACLE SAFETY (HC-SR04)
   This layer only schedules the existing movement states.
   It does not change gait, IK, or servo-motion functions.

   Wiring default:
   - TRIG -> GPIO 25
   - ECHO -> GPIO 26 through a 5V-to-3.3V level shifter/divider
   ===================================================== */
const int ULTRASONIC_TRIG_PIN = 25;
const int ULTRASONIC_ECHO_PIN = 26;
const unsigned long ULTRASONIC_SAMPLE_INTERVAL = 130;
const unsigned long ULTRASONIC_ECHO_TIMEOUT_US = 25000;
const unsigned long OBSTACLE_TELEMETRY_INTERVAL = 250;

const float OBSTACLE_DANGER_CM = 12.0f;
const float OBSTACLE_BLOCK_CM = 20.0f;
const float TURN_CLEARANCE_CM = 35.0f;
const float ULTRASONIC_CLEAR_FALLBACK_CM = 430.0f;
const uint8_t OBSTACLE_CONFIRM_SAMPLES = 2;
const uint8_t MAX_AUTO_RETREAT_STEPS = 2;
const uint8_t MAX_AUTO_SCAN_TURNS = 8;

enum ObstacleZone {
  SENSOR_UNAVAILABLE,
  SENSOR_CLEAR,
  SENSOR_WARNING,
  SENSOR_BLOCKED,
  SENSOR_DANGER
};

enum ObstacleMode {
  OBSTACLE_IDLE,
  OBSTACLE_WAIT_FOR_STOP,
  OBSTACLE_RETREAT,
  OBSTACLE_WAIT_FOR_RETREAT,
  OBSTACLE_SCAN_RIGHT,
  OBSTACLE_WAIT_FOR_SCAN,
  OBSTACLE_PATH_FOUND,
  OBSTACLE_MANUAL_REQUIRED
};

bool obstacleSafetyEnabled = true;
bool obstacleForwardLocked = true;
bool obstacleAutoActive = false;
bool ultrasonicHasValidReading = false;
bool ultrasonicReadingAvailable = false;
float ultrasonicDistanceCm = -1.0f;
uint8_t obstacleCloseSamples = 0;
uint8_t obstacleClearSamples = 0;
uint8_t obstacleRetreatSteps = 0;
uint8_t obstacleScanTurns = 0;
unsigned long lastUltrasonicSample = 0;
unsigned long lastObstacleTelemetry = 0;
ObstacleZone obstacleZone = SENSOR_UNAVAILABLE;
ObstacleMode obstacleMode = OBSTACLE_IDLE;
const char* obstacleLastAction = "SENSOR_STARTING";

struct DemoRoutineStep {
  const char* command;
  unsigned long pauseMs;
};


const DemoRoutineStep demoRoutine0[] = {
  {"sit", 200},
  {"stand", 300},
  {"wave", 1000},
  {"turn_left1", 1000},
  {"wave", 1000},
  {"h_turn_right2", 300},
  {"backward1", 450},
  {"turn_right1", 300},
  {"backward1", 450},
  {"sit", 500},
  {"dance", 500},
  {"wave", 1000},
  {"forward1", 450},
  {"turn_left1", 500},
  {"h_forward1", 1000},
  {"h_turn_left1", 300},
  {"sit", 500}

};


const DemoRoutineStep demoRoutine1[] = {
  {"sit", 200},
  {"forward2", 100},
  {"wave", 1000},
  {"turn_right8", 1000},
  {"h_forward2", 1000},
  {"stand", 100},
  {"wave", 1000},
  {"backward2", 1000},
  {"turn_left8", 1000},
  {"backward2", 1000},
  {"sit", 500}
};


const DemoRoutineStep demoRoutine2[] = {
  {"sit", 200},
  {"watchout", 100},
  {"turn_left2", 100},
  {"forward1", 1000},
  {"turn_left2", 100},
  {"forward1", 1000},
  {"turn_left2", 100},
  {"forward1", 1000},
  {"turn_left2", 100},
  {"forward1", 1000},
  {"watchout", 100},
  {"wave", 1000},
  {"sit", 500}
};

const DemoRoutineStep* const demoRoutines[] = {demoRoutine0, demoRoutine1, demoRoutine2};
const int demoRoutineSizes[] = {
  (int)(sizeof(demoRoutine0) / sizeof(demoRoutine0[0])),
  (int)(sizeof(demoRoutine1) / sizeof(demoRoutine1[0])),
  (int)(sizeof(demoRoutine2) / sizeof(demoRoutine2[0]))
};
const char* const demoRoutineNames[] = {"R1", "R2", "R3"};
const int DEMO_ROUTINE_COUNT = 3;
const unsigned long DEMO_BETWEEN_ROUTINES_PAUSE_MS = 5UL * 60UL * 1000UL;

bool demoRunnerActive = false;
bool demoRunnerStopRequested = false;
bool demoRunnerAwaitSit = false;
bool demoRunnerAwaitPause = false;
bool demoRunnerAwaitIntermission = false;
int demoRunnerRoutineIndex = -1;
int demoRunnerStepIndex = 0;
unsigned long demoRunnerPauseUntil = 0;
unsigned long demoRunnerPendingPauseMs = 0;
unsigned long demoRunnerIntermissionUntil = 0;



String command   = "";
bool   cmd_ready = false;
bool   stopRequested = false;
bool   commandInProgress = false;

#ifdef ENABLE_BLUETOOTH
bool btConnected = false;
unsigned long lastKeepalive = 0;
const unsigned long KEEPALIVE_INTERVAL = 3000;
#endif


const int BATTERY_ADC_PIN = 34;
const float BATTERY_DIVIDER_RATIO = 5.0f;
const float BATTERY_CALIBRATION = 1.00f;
const float BATTERY_ADC_REF_V = 3.3f;
const int BATTERY_ADC_MAX = 4095;
const int BATTERY_ADC_SAMPLES = 12;
const float BATTERY_FILTER_ALPHA = 0.25f;

const float BATTERY_PACK_CRITICAL_V = 6.20f;
const float BATTERY_PACK_RECOVER_V  = 6.40f;
const float BATTERY_PACK_PERCENT_100_V = 7.40f;

const unsigned long BATTERY_SAMPLE_INTERVAL = 1000;
const unsigned long BATTERY_WARN_INTERVAL = 5000;

float batteryPackVoltage = 0.0f;
int batteryPercent = 0;
bool batteryHasSample = false;
bool batteryCriticalActive = false;
bool batteryAutoSitPending = false;
unsigned long lastBatterySample = 0;
unsigned long lastBatteryWarn = 0;

#ifdef ENABLE_BLUETOOTH
// ---- Classic Bluetooth SPP callback ----
void btCallback(esp_spp_cb_event_t event, esp_spp_cb_param_t *param) {
  if (event == ESP_SPP_SRV_OPEN_EVT) {
    btConnected = true;
    Serial.println("[BT] Verbunden!");
  } else if (event == ESP_SPP_CLOSE_EVT) {
    btConnected = false;
    Serial.println("[BT] Getrennt!");
  }
}

// ---- BLE Server callbacks ----
class BLEServerCallbacks_Spider : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    bleDeviceConnected = true;
    Serial.println("[BLE] Verbunden!");
  }
  void onDisconnect(BLEServer* pServer) {
    bleDeviceConnected = false;
    Serial.println("[BLE] Getrennt!");

    pServer->startAdvertising();
  }
};

// ---- BLE RX callbacks ----
class BLERxCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    String rxValue = pCharacteristic->getValue().c_str();
    if (rxValue.length() > 0) {
      for (int i = 0; i < rxValue.length(); i++) {
        char c = rxValue[i];
        if (c == '\n' || c == '\r') {
          if (bleCommandBuffer.length() > 0) {
            bleCommandBuffer.trim();
            bleCommandBuffer.toLowerCase();
            command = bleCommandBuffer;
            cmd_ready = true;
            Serial.print("BLE RX CMD: ");
            Serial.println(command);
            bleCommandBuffer = "";
          }
        } else {
          bleCommandBuffer += c;
        }
      }
    }
  }
};

// ---- BLE send function ----
void bleSend(String msg) {
  if (bleDeviceConnected && pTxCharacteristic != NULL) {

    msg += "\n";
    int len = msg.length();
    int offset = 0;
    while (offset < len) {
      int chunkSize = min(20, len - offset);
      pTxCharacteristic->setValue((uint8_t*)msg.c_str() + offset, chunkSize);
      pTxCharacteristic->notify();
      offset += chunkSize;
      delay(3);
    }
  }
}
#else
// ---- Bluetooth TẮT: bleSend không làm gì ----
void bleSend(String msg) {}
#endif


void sendStatusWithBattery(const String &status);

void markCommandStarted() {
  if (commandInProgress) return;
  commandInProgress = true;
  sendStatusWithBattery("BUSY");
}

void markCommandFinished() {
  if (!commandInProgress) return;
  commandInProgress = false;
  sendStatusWithBattery("DONE");
}

void setServoAngle(int channel, float angle);
void set_site(int leg, float x, float y, float z);
bool allReached();
void servo_service();
float tuned_ease(float t);
float bezier3(float t, float p0, float p1, float p2, float p3);
void swing_leg(int leg, float x_to, float y_to, float z_floor, float z_peak);
void set_body_sync(float x0, float y0, float z0,
                  float x1, float y1, float z1,
                  float x2, float y2, float z2,
                  float x3, float y3, float z3);
void cartesian_to_polar(float &a, float &b, float &g, float x, float y, float z);
void polar_to_servo(int leg, float a, float b, float g);
void showAnglesCompact();
void showAnglesDetailed();
String getStateName(RobotState state);
void printHelp();
void read_command();
void handleCommand();
void updateStateMachine();
void stateStanding();
void stateSitting();
void stateStepForward();
void stateStepBackward();
void stateTurnLeft();
void stateTurnRight();
void stateFight();
void stateDance();
void stateHandwave();
void roll();
void watchout();
void stateCalibrate();
void requestGracefulStop();
bool isStiltMovementCommand(const String &cmd);
void resetDemoRunner();
void startDemoRunner();
void pickNextDemoRoutine();
void serviceDemoRunner();
float readBatteryPackVoltage();
int batteryPercentFromPackVoltage(float packVoltage);
String batteryLevelFromPackVoltage(float packVoltage);
String batteryStatusText();
void updateBatteryStatus(bool forceRead = false);
bool isCriticalBatteryCommandAllowed(const String &cmd);
void handleCriticalBatteryAutoSit();
float readUltrasonicDistanceCm();
void updateObstacleZoneAndLock();
void serviceUltrasonicSensor();
void serviceObstacleManager();
bool handleObstacleCommand(const String &cmd);
void startObstacleBackwardStep();
void startObstacleRightTurn();
void cancelObstacleAvoidance(const char* action);
void broadcastObstacleTelemetry(bool force = false);
const char* getObstacleZoneName(ObstacleZone zone);
const char* getObstacleModeName(ObstacleMode mode);

/* =====================================================
   setServoAngle
   ===================================================== */
const int JOINT_LIMITS[3][2] = {
  {  5, 175},
  { 35, 145},
  { 15, 165},
};

void setServoAngle(int channel, float angle)
{
  if (angle < 0)   angle = 0;
  if (angle > 180) angle = 180;
  int pulse = map((int)angle, 0, 180, SERVO_MIN, SERVO_MAX);
  pca.setPWM(channel, 0, pulse);
}


float applyJointLimit(int jointIndex, float angle)
{
  float mn = JOINT_LIMITS[jointIndex][0];
  float mx = JOINT_LIMITS[jointIndex][1];
  if (angle < mn) {
    Serial.printf("[LIMIT] Joint %d: %.1f -> %.1f (MIN)\n", jointIndex, angle, mn);
    angle = mn;
  }
  if (angle > mx) {
    Serial.printf("[LIMIT] Joint %d: %.1f -> %.1f (MAX)\n", jointIndex, angle, mx);
    angle = mx;
  }
  return angle;
}
// fix batery
// float readBatteryPackVoltage()
// {
//   long adcSum = 0;
//   for (int i = 0; i < BATTERY_ADC_SAMPLES; i++) {
//     adcSum += analogRead(BATTERY_ADC_PIN);
//     delayMicroseconds(250);
//   }

//   float adcAvg = adcSum / (float)BATTERY_ADC_SAMPLES;
//   float pinVoltage = (adcAvg * BATTERY_ADC_REF_V) / (float)BATTERY_ADC_MAX;
//   float packVoltage = pinVoltage * BATTERY_DIVIDER_RATIO * BATTERY_CALIBRATION;
//   if (packVoltage < 0.0f) packVoltage = 0.0f;
//   return packVoltage;
// }
float readBatteryPackVoltage()
{
    return 7.4f;
}
int batteryPercentFromPackVoltage(float packVoltage)
{


  float pct = (packVoltage - BATTERY_PACK_CRITICAL_V) /
              (BATTERY_PACK_PERCENT_100_V - BATTERY_PACK_CRITICAL_V) * 100.0f;
  pct = constrain(pct, 0.0f, 100.0f);
  return (int)(pct + 0.5f);
}

String batteryLevelFromPackVoltage(float packVoltage)
{
  if (packVoltage <= BATTERY_PACK_CRITICAL_V) return "CRITICAL";
  if (batteryPercent <= 20) return "LOW";
  return "OK";
}

String batteryStatusText()
{
  if (!batteryHasSample) {
    updateBatteryStatus(true);
  }
  float batteryRatio = batteryPercent / 100.0f;
  String ratioText = String(batteryRatio, 2);
  ratioText.replace(".", ",");

  return "BAT " + String(batteryPackVoltage, 2) + "V / " +
         ratioText + " / " +
         batteryLevelFromPackVoltage(batteryPackVoltage);
}

void updateBatteryStatus(bool forceRead)
{
  unsigned long now = millis();
  if (!forceRead && (now - lastBatterySample < BATTERY_SAMPLE_INTERVAL)) {
    return;
  }

  float rawPackVoltage = readBatteryPackVoltage();
  if (!batteryHasSample) {
    batteryPackVoltage = rawPackVoltage;
    batteryHasSample = true;
  } else {
    batteryPackVoltage = batteryPackVoltage * (1.0f - BATTERY_FILTER_ALPHA) +
                         rawPackVoltage * BATTERY_FILTER_ALPHA;
  }
  batteryPercent = batteryPercentFromPackVoltage(batteryPackVoltage);

  bool wasCritical = batteryCriticalActive;
  if (batteryCriticalActive) {
    if (batteryPackVoltage >= BATTERY_PACK_RECOVER_V) {
      batteryCriticalActive = false;
      String recoverMsg = "Akku wieder im sicheren Bereich: " + batteryStatusText();
      Serial.println(recoverMsg);
      SerialBT.println(recoverMsg);
      bleSend(recoverMsg);
    }
  } else if (batteryPackVoltage <= BATTERY_PACK_CRITICAL_V) {
    batteryCriticalActive = true;
  }

  if (!wasCritical && batteryCriticalActive) {
    String criticalMsg = "AKKU KRITISCH <=6.2V -> setze hin";
    Serial.println(criticalMsg);
    SerialBT.println(criticalMsg);
    bleSend(criticalMsg);
    batteryAutoSitPending = true;
    lastBatteryWarn = now;

    if (currentState != IDLE && currentState != ERROR_STATE) {
      requestGracefulStop();
    }
  }

  if (batteryCriticalActive && (now - lastBatteryWarn >= BATTERY_WARN_INTERVAL)) {
    String warnMsg = "Akku gesperrt: " + batteryStatusText();
    Serial.println(warnMsg);
    SerialBT.println(warnMsg);
    bleSend(warnMsg);
    lastBatteryWarn = now;
  }

  lastBatterySample = now;
}

void sendStatusWithBattery(const String &status)
{
  updateBatteryStatus(true);
  String msg = status + " / " + batteryStatusText();
  Serial.println(msg);
  SerialBT.println(msg);
  bleSend(msg);
}

bool isCriticalBatteryCommandAllowed(const String &cmd)
{
  return (cmd == "sit" || cmd == "state" || cmd == "help" || cmd == "h" ||
          cmd == "angles" || cmd == "battery" || cmd == "batt" ||
          cmd == "reset");
}

void handleCriticalBatteryAutoSit()
{
  if (!batteryCriticalActive || !batteryAutoSitPending) return;
  if (currentState != IDLE || moving) return;

  bool alreadySitting = (site_now[0][2] > (z_ground_active + z_boot) / 2.0f);
  if (alreadySitting) {
    batteryAutoSitPending = false;
    return;
  }

  stopRequested = false;
  pendingState  = IDLE;
  currentState  = SITTING;
  batteryAutoSitPending = false;
  markCommandStarted();
}

/* =====================================================
   HC-SR04 obstacle-safety layer
   ===================================================== */
const char* getObstacleZoneName(ObstacleZone zone)
{
  switch (zone) {
    case SENSOR_CLEAR:       return "CLEAR";
    case SENSOR_WARNING:     return "WARNING";
    case SENSOR_BLOCKED:     return "BLOCKED";
    case SENSOR_DANGER:      return "DANGER";
    case SENSOR_UNAVAILABLE:
    default:                 return "UNAVAILABLE";
  }
}

const char* getObstacleModeName(ObstacleMode mode)
{
  switch (mode) {
    case OBSTACLE_WAIT_FOR_STOP:    return "STOPPING";
    case OBSTACLE_RETREAT:          return "RETREAT";
    case OBSTACLE_WAIT_FOR_RETREAT: return "RETREATING";
    case OBSTACLE_SCAN_RIGHT:       return "SCAN_RIGHT";
    case OBSTACLE_WAIT_FOR_SCAN:    return "TURNING_RIGHT";
    case OBSTACLE_PATH_FOUND:       return "PATH_FOUND";
    case OBSTACLE_MANUAL_REQUIRED:  return "MANUAL_REQUIRED";
    case OBSTACLE_IDLE:
    default:                        return "IDLE";
  }
}

void broadcastObstacleTelemetry(bool force)
{
  unsigned long now = millis();
  if (!force && (now - lastObstacleTelemetry < OBSTACLE_TELEMETRY_INTERVAL)) {
    return;
  }

  char payload[128];
  snprintf(payload, sizeof(payload),
           "SENSOR|%.1f|%s|%d|%d|%s|%s",
           ultrasonicReadingAvailable ? ultrasonicDistanceCm : -1.0f,
           getObstacleZoneName(obstacleZone),
           obstacleForwardLocked ? 1 : 0,
           obstacleSafetyEnabled ? 1 : 0,
           getObstacleModeName(obstacleMode),
           obstacleLastAction);
  webSocket.broadcastTXT(payload);
  lastObstacleTelemetry = now;
}

float readUltrasonicDistanceCm()
{
  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(ULTRASONIC_TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ULTRASONIC_ECHO_PIN, HIGH,
                                   ULTRASONIC_ECHO_TIMEOUT_US);
  if (duration == 0) {
    return -1.0f;
  }

  float distance = duration * 0.0343f * 0.5f;
  if (distance < 2.0f || distance > ULTRASONIC_CLEAR_FALLBACK_CM) {
    return -1.0f;
  }
  return distance;
}

void updateObstacleZoneAndLock()
{
  if (!ultrasonicReadingAvailable) {
    obstacleZone = SENSOR_UNAVAILABLE;
    obstacleCloseSamples = 0;
    obstacleClearSamples = 0;
    if (obstacleSafetyEnabled) {
      obstacleForwardLocked = true;
    }
    return;
  }

  if (ultrasonicDistanceCm < OBSTACLE_DANGER_CM) {
    obstacleZone = SENSOR_DANGER;
  } else if (ultrasonicDistanceCm < OBSTACLE_BLOCK_CM) {
    obstacleZone = SENSOR_BLOCKED;
  } else if (ultrasonicDistanceCm < TURN_CLEARANCE_CM) {
    obstacleZone = SENSOR_WARNING;
  } else {
    obstacleZone = SENSOR_CLEAR;
  }

  if (!obstacleSafetyEnabled) {
    obstacleForwardLocked = false;
    obstacleCloseSamples = 0;
    obstacleClearSamples = 0;
    return;
  }

  if (ultrasonicDistanceCm < OBSTACLE_BLOCK_CM) {
    if (obstacleCloseSamples < OBSTACLE_CONFIRM_SAMPLES) {
      obstacleCloseSamples++;
    }
    obstacleClearSamples = 0;
  } else if (ultrasonicDistanceCm >= TURN_CLEARANCE_CM) {
    if (obstacleClearSamples < OBSTACLE_CONFIRM_SAMPLES) {
      obstacleClearSamples++;
    }
    obstacleCloseSamples = 0;
  } else {
    obstacleCloseSamples = 0;
    obstacleClearSamples = 0;
  }

  // A very close obstacle locks FORWARD immediately; normal blocking uses
  // consecutive samples so one noisy HC-SR04 read cannot trigger avoidance.
  if (ultrasonicDistanceCm < OBSTACLE_DANGER_CM ||
      obstacleCloseSamples >= OBSTACLE_CONFIRM_SAMPLES) {
    obstacleForwardLocked = true;
  }

  if (obstacleAutoActive) {
    obstacleForwardLocked = true;
  } else if (obstacleClearSamples >= OBSTACLE_CONFIRM_SAMPLES) {
    obstacleForwardLocked = false;
  }
}

void serviceUltrasonicSensor()
{
  unsigned long now = millis();
  if (now - lastUltrasonicSample < ULTRASONIC_SAMPLE_INTERVAL) {
    return;
  }
  lastUltrasonicSample = now;

  float reading = readUltrasonicDistanceCm();
  if (reading >= 0.0f) {
    ultrasonicDistanceCm = reading;
    ultrasonicReadingAvailable = true;
    ultrasonicHasValidReading = true;
  } else if (ultrasonicHasValidReading) {
    // Once the sensor has proven it is connected, a timeout means its range
    // is clear beyond the HC-SR04 measurement window.
    ultrasonicDistanceCm = ULTRASONIC_CLEAR_FALLBACK_CM;
    ultrasonicReadingAvailable = true;
  } else {
    ultrasonicReadingAvailable = false;
  }

  updateObstacleZoneAndLock();
  broadcastObstacleTelemetry(false);
}

void startObstacleBackwardStep()
{
  globalStepCounter = 0;
  targetSteps = 1;
  backwardPhase = 0;
  stopRequested = false;
  pendingState = IDLE;
  currentState = STEP_BACKWARD;
  obstacleLastAction = "AUTO_BACK_1";
  markCommandStarted();
}

void startObstacleRightTurn()
{
  turnRepeatCounter = 0;
  turnRepeatTarget = 1;
  turnRightPhase = 0;
  stopRequested = false;
  pendingState = IDLE;
  currentState = TURN_RIGHT;
  obstacleLastAction = "TURN_RIGHT_1";
  markCommandStarted();
}

void cancelObstacleAvoidance(const char* action)
{
  bool wasAutoActive = obstacleAutoActive;
  obstacleAutoActive = false;
  obstacleMode = OBSTACLE_IDLE;
  obstacleRetreatSteps = 0;
  obstacleScanTurns = 0;
  obstacleLastAction = action;

  if (wasAutoActive && currentState != IDLE && currentState != ERROR_STATE) {
    requestGracefulStop();
  }
  broadcastObstacleTelemetry(true);
}

void serviceObstacleManager()
{
  if (!obstacleSafetyEnabled) {
    return;
  }

  if (!obstacleAutoActive && currentState == STEP_FORWARD &&
      obstacleForwardLocked &&
      (obstacleZone == SENSOR_DANGER ||
       obstacleCloseSamples >= OBSTACLE_CONFIRM_SAMPLES)) {
    obstacleAutoActive = true;
    obstacleMode = OBSTACLE_WAIT_FOR_STOP;
    obstacleRetreatSteps = 0;
    obstacleScanTurns = 0;
    obstacleLastAction = "FORWARD_STOP_REQUESTED";
    requestGracefulStop();
    broadcastObstacleTelemetry(true);
  }

  if (!obstacleAutoActive) {
    return;
  }

  if (!ultrasonicReadingAvailable) {
    obstacleAutoActive = false;
    obstacleMode = OBSTACLE_MANUAL_REQUIRED;
    obstacleForwardLocked = true;
    obstacleLastAction = "SENSOR_UNAVAILABLE";
    broadcastObstacleTelemetry(true);
    return;
  }

  switch (obstacleMode) {
    case OBSTACLE_WAIT_FOR_STOP:
      if (currentState == IDLE && !moving) {
        obstacleMode = OBSTACLE_RETREAT;
        obstacleLastAction = "CHECK_TURN_CLEARANCE";
      }
      break;

    case OBSTACLE_RETREAT:
      if (currentState != IDLE || moving) {
        break;
      }
      if (ultrasonicDistanceCm >= TURN_CLEARANCE_CM) {
        obstacleMode = OBSTACLE_SCAN_RIGHT;
        obstacleLastAction = "TURN_CLEARANCE_OK";
      } else if (obstacleRetreatSteps >= MAX_AUTO_RETREAT_STEPS) {
        obstacleAutoActive = false;
        obstacleMode = OBSTACLE_MANUAL_REQUIRED;
        obstacleForwardLocked = true;
        obstacleLastAction = "RETREAT_LIMIT_REACHED";
      } else {
        obstacleRetreatSteps++;
        obstacleMode = OBSTACLE_WAIT_FOR_RETREAT;
        startObstacleBackwardStep();
      }
      break;

    case OBSTACLE_WAIT_FOR_RETREAT:
      if (currentState == IDLE && !moving) {
        obstacleMode = OBSTACLE_RETREAT;
      }
      break;

    case OBSTACLE_SCAN_RIGHT:
      if (currentState != IDLE || moving) {
        break;
      }
      if (ultrasonicDistanceCm >= TURN_CLEARANCE_CM) {
        obstacleAutoActive = false;
        obstacleMode = OBSTACLE_PATH_FOUND;
        obstacleForwardLocked = false;
        obstacleLastAction = "PATH_FOUND_FORWARD_READY";
      } else if (obstacleScanTurns >= MAX_AUTO_SCAN_TURNS) {
        obstacleAutoActive = false;
        obstacleMode = OBSTACLE_MANUAL_REQUIRED;
        obstacleForwardLocked = true;
        obstacleLastAction = "SCAN_LIMIT_REACHED";
      } else {
        obstacleScanTurns++;
        obstacleMode = OBSTACLE_WAIT_FOR_SCAN;
        startObstacleRightTurn();
      }
      break;

    case OBSTACLE_WAIT_FOR_SCAN:
      if (currentState == IDLE && !moving) {
        obstacleMode = OBSTACLE_SCAN_RIGHT;
      }
      break;

    case OBSTACLE_PATH_FOUND:
    case OBSTACLE_MANUAL_REQUIRED:
    case OBSTACLE_IDLE:
    default:
      break;
  }

  broadcastObstacleTelemetry(false);
}

bool handleObstacleCommand(const String &cmd)
{
  if (cmd == "obstacle_safety_toggle" ||
      cmd == "obstacle_safety_on" ||
      cmd == "obstacle_safety_off") {
    bool enableSafety = (cmd == "obstacle_safety_on") ||
                        (cmd == "obstacle_safety_toggle" &&
                         !obstacleSafetyEnabled);

    if (!enableSafety) {
      cancelObstacleAvoidance("SAFETY_OFF");
      obstacleSafetyEnabled = false;
      obstacleForwardLocked = false;
    } else {
      obstacleSafetyEnabled = true;
      obstacleForwardLocked = true;
      obstacleLastAction = "SAFETY_ON_WAITING_SENSOR";
    }
    updateObstacleZoneAndLock();
    broadcastObstacleTelemetry(true);
    return true;
  }

  if (cmd == "obstacle_status") {
    broadcastObstacleTelemetry(true);
    return true;
  }

  if (cmd == "stop" && obstacleAutoActive) {
    cancelObstacleAvoidance("AUTO_AVOID_CANCELLED");
    return false;
  }

  bool isForwardCommand = (cmd == "f" || cmd.startsWith("forward") ||
                           cmd == "h_f" || cmd.startsWith("h_forward"));
  if (isForwardCommand && obstacleSafetyEnabled && obstacleForwardLocked) {
    obstacleLastAction = "FORWARD_LOCKED";
    if (demoRunnerActive) {
      demoRunnerStopRequested = true;
      obstacleLastAction = "DEMO_FORWARD_LOCKED";
    }
    Serial.println("Obstacle safety: FORWARD gesperrt.");
    SerialBT.println("Obstacle safety: FORWARD gesperrt.");
    broadcastObstacleTelemetry(true);
    return true;
  }

  return false;
}

/* =====================================================
   setup
   ===================================================== */
void setup()
{
  // Initialize serial, RNG, and ADC configuration for battery monitoring.
  Serial.begin(115200);
  delay(1000);
  randomSeed((uint32_t)micros());

  // ---- WiFi Access Point setup ----
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);
  Serial.println();
  Serial.print("SSID : ");
  Serial.println(ssid);
  Serial.print("IP : ");
  Serial.println(WiFi.softAPIP());
  server.on("/", handleRoot);
  server.begin();
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);

  pinMode(BATTERY_ADC_PIN, INPUT);
#if defined(ARDUINO_ARCH_ESP32)
  analogReadResolution(12);
#ifdef ADC_11db
  analogSetPinAttenuation(BATTERY_ADC_PIN, ADC_11db);
#endif
#endif

  pinMode(ULTRASONIC_TRIG_PIN, OUTPUT);
  pinMode(ULTRASONIC_ECHO_PIN, INPUT);
  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);

#ifdef ENABLE_BLUETOOTH
  // ---- Classic Bluetooth (SPP) setup ----
  SerialBT.register_callback(btCallback);
  SerialBT.begin("ESP32_Spider");
  SerialBT.setTimeout(10);
  Serial.println("Bluetooth gestartet (SPP)");

  // ---- BLE Nordic UART Service (NUS) setup ----
  BLEDevice::init("ESP32_Spider_BLE");
  pBLEServer = BLEDevice::createServer();
  pBLEServer->setCallbacks(new BLEServerCallbacks_Spider());

  BLEService *pService = pBLEServer->createService(BLE_NUS_SERVICE_UUID);

  pTxCharacteristic = pService->createCharacteristic(
    BLE_NUS_TX_UUID,
    BLECharacteristic::PROPERTY_NOTIFY
  );
  pTxCharacteristic->addDescriptor(new BLE2902());

  BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(
    BLE_NUS_RX_UUID,
    BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR
  );
  pRxCharacteristic->setCallbacks(new BLERxCallbacks());

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(BLE_NUS_SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  BLEDevice::startAdvertising();
  Serial.println("BLE NUS gestartet (ESP32_Spider_BLE)");

  Serial.println("\n=================================");
  Serial.println("ESP32 Spider Robot - PCA9685");
  Serial.println("Servo: [Femur, Tibia, Coxa]");
  Serial.println("MIT BLUETOOTH + ALLE BEWEGUNGEN");
  Serial.println("=================================");
  Serial.println("Bluetooth Name: ESP32_Spider");
  Serial.println("=================================\n");

  SerialBT.println("\n=================================");
  SerialBT.println("ESP32 Spider Robot - PCA9685");
  SerialBT.println("BEREIT!");
  SerialBT.println("=================================\n");
#else
  Serial.println("\n=================================");
  Serial.println("ESP32 Spider Robot - PCA9685");
  Serial.println("WiFi/WebSocket Mode (BT OFF)");
  Serial.println("=================================");
#endif

  // PCA9685 PWM driver init for 12 servos.
  Serial.println("Initialisiere PCA9685...");
  SerialBT.println("Initialisiere PCA9685...");

  Wire.begin(21, 22);
  pca.begin();
  pca.setOscillatorFrequency(25000000);
  pca.setPWMFreq(50);
  delay(10);

  Serial.println("PCA9685 initialisiert!");
  SerialBT.println("PCA9685 OK!");

  // Move legs into the neutral boot pose before accepting commands.
  Serial.println("Fahre in Stand-Position...");
  SerialBT.println("Fahre in Stand-Position...");

  set_site(0, x_default, y_default + y_step, z_boot);
  set_site(1, x_default, y_default + y_step, z_boot);
  set_site(2, x_default, y_default,          z_boot);
  set_site(3, x_default, y_default,          z_boot);

  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 3; j++)
      site_now[i][j] = site_expect[i][j];



  // Sync interpolation state to avoid a jump on the first servo tick.
  for (int i = 0; i < 4; i++) {
    for (int j = 0; j < 3; j++)
      site_start[i][j] = site_expect[i][j];
    move_t[i]  = 1.0f;
    move_dt[i] = 0.0f;
  }

  move_speed = stand_seat_speed;

  // Converge to the boot pose with a bounded loop.
  for (int repeat = 0; repeat < 1000; repeat++)
  {
    servo_service();
    delay(5);
    if (allReached()) break;
  }

  currentState = IDLE;
  updateBatteryStatus(true);

  Serial.println("BEREIT FUER BEFEHLE!");
  SerialBT.println("BEREIT!");
  SerialBT.println("Tippe 'help' fuer Hilfe");

  printHelp();
}

/* =====================================================
   loop
   ===================================================== */
void loop()
{
  // Periodic status, input handling, and state machine execution.
  updateBatteryStatus();
  handleCriticalBatteryAutoSit();
  serviceUltrasonicSensor();
  serviceObstacleManager();

  read_command();

  if (cmd_ready) {
    if (!handleObstacleCommand(command)) {
      handleCommand();
    }
    cmd_ready = false;
    command   = "";
  }


#ifdef ENABLE_BLUETOOTH
  // Keepalive prevents idle BT disconnects.
  if (btConnected && (millis() - lastKeepalive >= KEEPALIVE_INTERVAL)) {
    SerialBT.print("");
    lastKeepalive = millis();
  }
#endif

  updateStateMachine();

  if (currentState != IDLE && currentState != INIT) {
    if (millis() - stateStartTime > STATE_TIMEOUT) {
      Serial.println("\nTIMEOUT! Zurueck zu IDLE");
      SerialBT.println("\nTIMEOUT!");
      moving       = false;
      currentState = IDLE;
    }
  }

  if (commandInProgress && currentState == IDLE && !cmd_ready && !demoRunnerActive) {
    markCommandFinished();
  }

  if (demoRunnerActive) {
    serviceDemoRunner();
  }

if (moving && (millis() - lastServoUpdate >= SERVO_INTERVAL)) {
    servo_service();
    lastServoUpdate = millis();

    if (millis() - lastAngleDisplay >= ANGLE_DISPLAY_INTERVAL) {
      showAnglesCompact();
      lastAngleDisplay = millis();
    }
  }
  server.handleClient();
  webSocket.loop();
}

void resetDemoRunner()
{
  demoRunnerActive = false;
  demoRunnerStopRequested = false;
  demoRunnerAwaitSit = false;
  demoRunnerAwaitPause = false;
  demoRunnerAwaitIntermission = false;
  demoRunnerRoutineIndex = -1;
  demoRunnerStepIndex = 0;
  demoRunnerPauseUntil = 0;
  demoRunnerPendingPauseMs = 0;
  demoRunnerIntermissionUntil = 0;
}

void startDemoRunner()
{
  resetDemoRunner();
  demoRunnerActive = true;
  pickNextDemoRoutine();
  Serial.println("Random-Demo gestartet.");
  SerialBT.println("Random-Demo gestartet.");
  markCommandStarted();
}

void pickNextDemoRoutine()
{
  demoRunnerRoutineIndex = random(0, DEMO_ROUTINE_COUNT);
  demoRunnerStepIndex = 0;
  String msg = "[DEMO] Routine " + String(demoRoutineNames[demoRunnerRoutineIndex]);
  Serial.println(msg);
  SerialBT.println(msg);
}

void serviceDemoRunner()
{
  if (!demoRunnerActive) return;

  if (demoRunnerStopRequested) {
    if (currentState != IDLE || moving || cmd_ready) return;

    if (!demoRunnerAwaitSit) {
      demoRunnerAwaitSit = true;
      demoRunnerAwaitPause = false;
      demoRunnerPauseUntil = 0;
      demoRunnerPendingPauseMs = 0;
      command = "sit";
      cmd_ready = true;
      Serial.println("[DEMO] Stop erkannt -> sit");
      SerialBT.println("[DEMO] Stop -> sit");
      return;
    }

    resetDemoRunner();
    Serial.println("[DEMO] Gestoppt.");
    SerialBT.println("[DEMO] Gestoppt.");
    SerialBT.println("Bereit");
    return;
  }

  if (currentState != IDLE || moving || cmd_ready) return;

  if (demoRunnerAwaitPause) {
    if (demoRunnerPauseUntil == 0) {
      demoRunnerPauseUntil = millis() + demoRunnerPendingPauseMs;
    }
    if ((long)(millis() - demoRunnerPauseUntil) < 0) {
      return;
    }
    demoRunnerAwaitPause = false;
    demoRunnerPauseUntil = 0;
    demoRunnerPendingPauseMs = 0;
  }

  if (demoRunnerRoutineIndex < 0 || demoRunnerRoutineIndex >= DEMO_ROUTINE_COUNT ||
      demoRunnerStepIndex >= demoRoutineSizes[demoRunnerRoutineIndex]) {
    if (!demoRunnerAwaitIntermission) {
      demoRunnerAwaitIntermission = true;
      demoRunnerIntermissionUntil = millis() + DEMO_BETWEEN_ROUTINES_PAUSE_MS;
      Serial.println("[DEMO] Pause 5 min bis zur naechsten Routine.");
      SerialBT.println("[DEMO] Pause 5 min");
      return;
    }

    if ((long)(millis() - demoRunnerIntermissionUntil) < 0) {
      return;
    }

    demoRunnerAwaitIntermission = false;
    demoRunnerIntermissionUntil = 0;
    pickNextDemoRoutine();
  }

  const DemoRoutineStep &step = demoRoutines[demoRunnerRoutineIndex][demoRunnerStepIndex];
  int humanStep = demoRunnerStepIndex + 1;
  int stepCount = demoRoutineSizes[demoRunnerRoutineIndex];
  demoRunnerStepIndex++;

  if (step.command != NULL && step.command[0] != '\0') {
    command = String(step.command);
    cmd_ready = true;
    String msg = "[DEMO] " + String(demoRoutineNames[demoRunnerRoutineIndex]) +
                 " S" + String(humanStep) + "/" + String(stepCount) +
                 " -> " + command;
    Serial.println(msg);
    SerialBT.println(msg);
  }

  if (step.pauseMs > 0) {
    demoRunnerAwaitPause = true;
    demoRunnerPauseUntil = 0;
    demoRunnerPendingPauseMs = step.pauseMs;
  }
}

/* =====================================================
   updateStateMachine
   ===================================================== */
void updateStateMachine()
{
  if (currentState != previousState) {
    String stateMsg = "\n[STATE] " + getStateName(previousState) +
                      " -> " + getStateName(currentState);
    Serial.println(stateMsg);
    SerialBT.println(stateMsg);

    previousState  = currentState;
    stateStartTime = millis();
  }

  switch (currentState)
  {
    case IDLE:        moving = false; break;
    case INIT:
      Serial.println("Init abgeschlossen");
      SerialBT.println("Init abgeschlossen");
      currentState = IDLE;
      break;
    case STANDING:       stateStanding();     break;
    case SITTING:        stateSitting();      break;
    case STEP_FORWARD:   stateStepForward();  break;
    case STEP_BACKWARD:  stateStepBackward(); break;
    case TURN_LEFT:      stateTurnLeft();     break;
    case TURN_RIGHT:     stateTurnRight();    break;
    case FIGHT:        stateFight();    break;
    case DANCE:          stateDance();        break;
    case HANDWAVE:       stateHandwave();     break;
    case ROLL:           roll();              break;
    case WATCHOUT:       watchout();          break;
    case CALIBRATE:      stateCalibrate();    break;
    case ERROR_STATE:
      Serial.println("[ERROR] Roboter gestoppt!");
      SerialBT.println("[ERROR] Gestoppt!");
      moving = false;
      break;
  }
}

/* =====================================================
   stateStanding
   ===================================================== */
void stateStanding()
{
  if (!moving) {
    Serial.println("Stand auf...");
    SerialBT.println("Stand auf...");
    // Final ground alignment for a clean stop.
    // Final ground alignment for a clean stop.
    // Final ground alignment after the last turn.
    // Final ground alignment after the last turn.
    move_speed = stand_seat_speed;

    set_body_sync(KEEP, KEEP, z_ground_active,
                  KEEP, KEEP, z_ground_active,
                  KEEP, KEEP, z_ground_active,
                  KEEP, KEEP, z_ground_active);

    moving = true;
  }

  if (allReached() || (millis() - stateStartTime > 1500)) {
    Serial.println("Stand-Position!");
    SerialBT.println("Stand!");
    showAnglesDetailed();
    moving = false;
    if (deferredCommand.length() > 0) {
      command = deferredCommand;
      deferredCommand = "";
      cmd_ready = true;
      currentState = IDLE;
      return;
    }
    if (pendingState != IDLE) {
      currentState = pendingState;
      pendingState = IDLE;
    } else {
      SerialBT.println("Bereit");
      currentState = IDLE;
    }
  }
}

void stateSitting()
{
  if (!moving) {
    Serial.println("Setze mich...");
    SerialBT.println("Setze mich...");
    move_speed = stand_seat_speed;

    set_body_sync(KEEP, KEEP, z_boot,
                  KEEP, KEEP, z_boot,
                  KEEP, KEEP, z_boot,
                  KEEP, KEEP, z_boot);

    moving = true;
  }

  if (millis() - stateStartTime > 2000) {
    Serial.println("Sitz-Position!");
    SerialBT.println("Sitze!");
    SerialBT.println("Bereit");

    for (int i = 0; i < 4; i++) {
      site_now[i][0]    = site_expect[i][0];
      site_now[i][1]    = site_expect[i][1];
      site_now[i][2]    = z_boot;
      site_expect[i][2] = z_boot;
      site_start[i][2]  = z_boot;
      move_t[i]         = 1.0f;
    }

    showAnglesDetailed();
    moving       = false;
    currentState = IDLE;
  }
}


/* =====================================================
   stateStepForward
   ===================================================== */
void stateStepForward()
{
  if (globalStepCounter >= targetSteps) {
    Serial.println("\n" + String(targetSteps) + " SCHRITTE FERTIG!");
    SerialBT.println("Bereit");




    move_speed = stand_seat_speed;
    for (int i = 0; i < 4; i++) {
      set_site(i, KEEP, KEEP, z_ground_active);
    }
    for (int k = 0; k < 50; k++) {
      servo_service();
      delay(10);
      if (allReached()) break;
    }

    for (int i = 0; i < 4; i++) {
      site_now[i][2]    = z_ground_active;
      site_expect[i][2] = z_ground_active;
      site_start[i][2]  = z_ground_active;
      move_t[i]         = 1.0f;
    }
    servo_service();

    globalStepCounter = 0;
    forwardPhase      = 0;
    stopRequested     = false;
    moving            = false;
    currentState      = IDLE;
    return;
  }

  if (!moving) {

    // Select the gait variant based on current stance.
    if (forwardPhase == 0) {
      forwardUseSeq2 = !(fabs(site_now[2][1] - y_default) < 1.0);
    }

    if (!forwardUseSeq2)
    {
      switch (forwardPhase) {
        case 0:
          move_speed = leg_move_speed;
          // Swing front-left leg forward.
          swing_leg(2, x_default + x_offset, y_default + 2 * y_step, z_ground_active, z_lift_active);
          break;
        case 1:
          move_speed = body_move_speed;
          // Shift body to move support polygon.
          set_body_sync(x_default, y_default,              z_ground_active,
                        x_default, y_default + 2 * y_step, z_ground_active,
                        x_default, y_default + y_step,     z_ground_active,
                        x_default, y_default + y_step,     z_ground_active);
          break;
        case 2:
          {
            move_speed = leg_move_speed;
            swing_leg(1, x_default + x_offset, y_default, z_ground_active, z_lift_active);
            globalStepCounter++;
            String stepMsg = "Schritt " + String(globalStepCounter) +
                             "/" + String(targetSteps);
            SerialBT.println(stepMsg);
            forwardPhase = -1;
          }
          break;
      }
    }
    else
    {
      switch (forwardPhase) {
        case 0:
          move_speed = leg_move_speed;
          // Swing front-right leg forward.
          swing_leg(0, x_default + x_offset, y_default + 2 * y_step, z_ground_active, z_lift_active);
          break;
        case 1:
          move_speed = body_move_speed;
          // Shift body to move support polygon.
          set_body_sync(x_default, y_default + y_step,     z_ground_active,
                        x_default, y_default + y_step,     z_ground_active,
                        x_default, y_default,              z_ground_active,
                        x_default, y_default + 2 * y_step, z_ground_active);
          break;
        case 2:
          {
            move_speed = leg_move_speed;
            swing_leg(3, x_default + x_offset, y_default, z_ground_active, z_lift_active);
            globalStepCounter++;
            String stepMsg = "Schritt " + String(globalStepCounter) +
                             "/" + String(targetSteps);
            SerialBT.println(stepMsg);
            forwardPhase = -1;
          }
          break;
      }
    }

    forwardPhase++;
    moving = true;
  }

  if (allReached()) {
    moving = false;
  }
}

/* =====================================================
   stateStepBackward
   ===================================================== */
void stateStepBackward()
{
  if (globalStepCounter >= targetSteps) {
    Serial.println("\n" + String(targetSteps) + " SCHRITTE FERTIG!");
    SerialBT.println("Bereit");




    move_speed = stand_seat_speed;
    for (int i = 0; i < 4; i++) {
      set_site(i, KEEP, KEEP, z_ground_active);
    }
    for (int k = 0; k < 50; k++) {
      servo_service();
      delay(10);
      if (allReached()) break;
    }

    for (int i = 0; i < 4; i++) {
      site_now[i][2]    = z_ground_active;
      site_expect[i][2] = z_ground_active;
      site_start[i][2]  = z_ground_active;
      move_t[i]         = 1.0f;
    }
    servo_service();

    globalStepCounter = 0;
    backwardPhase     = 0;
    stopRequested     = false;
    moving            = false;
    currentState      = IDLE;
    return;
  }

  if (!moving) {

    // Select the gait variant based on current stance.
    if (backwardPhase == 0) {
      backwardUseSeq2 = !(fabs(site_now[3][1] - y_default) < 1.0);
    }

    if (!backwardUseSeq2)
    {
      switch (backwardPhase) {
        case 0:
          move_speed = leg_move_speed;
          // Swing rear-right leg backward.
          swing_leg(3, x_default + x_offset, y_default + 2 * y_step, z_ground_active, z_lift_active);
          break;
        case 1:
          move_speed = body_move_speed;
          // Shift body to move support polygon.
          set_body_sync(x_default, y_default + 2 * y_step, z_ground_active,
                        x_default, y_default,              z_ground_active,
                        x_default, y_default + y_step,     z_ground_active,
                        x_default, y_default + y_step,     z_ground_active);
          break;
        case 2:
          {
            move_speed = leg_move_speed;
            swing_leg(0, x_default + x_offset, y_default, z_ground_active, z_lift_active);
            globalStepCounter++;
            String stepMsg = "Schritt " + String(globalStepCounter) +
                             "/" + String(targetSteps);
            SerialBT.println(stepMsg);
            backwardPhase = -1;
          }
          break;
      }
    }
    else
    {
      switch (backwardPhase) {
        case 0:
          move_speed = leg_move_speed;
          // Swing rear-left leg backward.
          swing_leg(1, x_default + x_offset, y_default + 2 * y_step, z_ground_active, z_lift_active);
          break;
        case 1:
          move_speed = body_move_speed;
          // Shift body to move support polygon.
          set_body_sync(x_default, y_default + y_step,     z_ground_active,
                        x_default, y_default + y_step,     z_ground_active,
                        x_default, y_default + 2 * y_step, z_ground_active,
                        x_default, y_default,              z_ground_active);
          break;
        case 2:
          {
            move_speed = leg_move_speed;
            swing_leg(2, x_default + x_offset, y_default, z_ground_active, z_lift_active);
            globalStepCounter++;
            String stepMsg = "Schritt " + String(globalStepCounter) +
                             "/" + String(targetSteps);
            SerialBT.println(stepMsg);
            backwardPhase = -1;
          }
          break;
      }
    }

    backwardPhase++;
    moving = true;
  }

  if (allReached()) {
    moving = false;
  }
}
/* =====================================================
   stateTurnLeft
   ===================================================== */
void stateTurnLeft()
{
  if (turnRepeatCounter >= turnRepeatTarget) {

    move_speed = stand_seat_speed;
    for (int i = 0; i < 4; i++) {
      set_site(i, KEEP, KEEP, z_ground_active);
    }
    for (int k = 0; k < 50; k++) {
      servo_service();
      delay(10);
      if (allReached()) break;
    }
    for (int i = 0; i < 4; i++) {
      site_now[i][2]    = z_ground_active;
      site_expect[i][2] = z_ground_active;
      site_start[i][2]  = z_ground_active;
      move_t[i]         = 1.0f;
    }
    servo_service();

    Serial.println("\nLinks-Drehung(en) fertig!");
    SerialBT.println("\nDrehung fertig!");
    SerialBT.println("Bereit");

    turnRepeatCounter = 0;
    turnRepeatTarget  = 0;
    turnLeftPhase     = 0;
    stopRequested     = false;
    moving            = false;
    currentState      = IDLE;
    return;
  }

  if (!moving) {
    move_speed = spot_turn_speed;

    // Pick turning sequence based on stance.
    if (turnLeftPhase == 0) {
      turnLeftUseCaseA = (fabs(site_now[3][1] - y_default) < 1.0);
    }

    if (turnLeftUseCaseA)
    {
      switch (turnLeftPhase) {
        case 0:
          set_site(3, x_default, y_default, z_lift_active);
          break;

        case 1:
          // Pre-position body while one leg is lifted.
            set_body_sync(turn_x1, turn_y1, z_ground_active,
                        turn_x0, turn_y0, z_ground_active,
                        turn_x1, turn_y1, z_ground_active,
                        turn_x0, turn_y0, z_lift_active);
          break;
        case 2:

          set_site(3, turn_x0 + x_offset_turn, turn_y0, z_ground_active);
          break;
        case 3:
          // Rotate body on the ground.
          set_body_sync(turn_x1, turn_y1, z_ground_active,
                        turn_x0, turn_y0, z_ground_active,
                        turn_x1, turn_y1, z_ground_active,
                        turn_x0, turn_y0, z_ground_active);
          break;
        case 4:
            set_site(1, turn_x0 + x_offset_turn, turn_y0, z_lift_active);
          break;
        case 5:
          set_body_sync(x_default, y_default, z_ground_active,
                        x_default, y_default, z_lift_active,
                        x_default, y_default + y_step,  z_ground_active,
                        x_default, y_default + y_step,  z_ground_active);
          break;
        case 6:

          set_site(1, x_default + x_offset_turn, y_default, z_ground_active);
          turnRepeatCounter++;
          turnLeftPhase = -1;
          break;
      }
    }
    else
    {
      switch (turnLeftPhase) {
        case 0:
          set_site(0, x_default, y_default, z_lift_active);
          break;
        case 1:
          // Pre-position body while one leg is lifted.
          set_body_sync(turn_x0, turn_y0,  z_lift_active,
                          turn_x1, turn_y1,  z_ground_active,
                          turn_x0, turn_y0,  z_ground_active,
                          turn_x1, turn_y1,  z_ground_active);
          break;
        case 2:

          set_site(0, turn_x0 + x_offset_turn, turn_y0, z_ground_active);
          break;
        case 3:
          // Rotate body on the ground.
          set_body_sync(turn_x0, turn_y0, z_ground_active,
                        turn_x1, turn_y1, z_ground_active,
                        turn_x0, turn_y0, z_ground_active,
                        turn_x1, turn_y1, z_ground_active);
          break;
        case 4:
            set_site(2, turn_x0 + x_offset_turn, turn_y0, z_lift_active);
            break;
        case 5:

          set_body_sync(x_default, y_default + y_step, z_ground_active,
                       x_default, y_default + y_step, z_ground_active,
                        x_default, y_default, z_lift_active,
                       x_default, y_default, z_ground_active);
          break;
        case 6:

          set_site(2, x_default + x_offset_turn, y_default, z_ground_active);
          turnRepeatCounter++;
          turnLeftPhase = -1;
          break;
      }
    }

    turnLeftPhase++;
    moving = true;
  }

  if (allReached()) {
    moving = false;
  }
}

/* =====================================================
   stateTurnRight
   ===================================================== */
void stateTurnRight()
{
  if (turnRepeatCounter >= turnRepeatTarget) {

    move_speed = stand_seat_speed;
    for (int i = 0; i < 4; i++) {
      set_site(i, KEEP, KEEP, z_ground_active);
    }
    for (int k = 0; k < 50; k++) {
      servo_service();
      delay(10);
      if (allReached()) break;
    }
    for (int i = 0; i < 4; i++) {
      site_now[i][2]    = z_ground_active;
      site_expect[i][2] = z_ground_active;
      site_start[i][2]  = z_ground_active;
      move_t[i]         = 1.0f;
    }
    servo_service();

    Serial.println("\nRechts-Drehung(en) fertig!");
    SerialBT.println("\nDrehung fertig!");
    SerialBT.println("Bereit");

    turnRepeatCounter = 0;
    turnRepeatTarget  = 0;
    turnRightPhase    = 0;
    stopRequested     = false;
    moving            = false;
    currentState      = IDLE;
    return;
  }

  if (!moving) {
    move_speed = spot_turn_speed;

    // Pick turning sequence based on stance.
    if (turnRightPhase == 0) {
      turnRightUseCaseA = (fabs(site_now[3][1] - y_default) < 1.0);
    }

    if (turnRightUseCaseA)
    {
      switch (turnRightPhase) {
        case 0:
          set_site(2, x_default, y_default, z_lift_active);
          break;
        case 1:
          // Pre-position body while one leg is lifted.
          set_body_sync(turn_x0, turn_y0, z_ground_active,
                        turn_x1, turn_y1, z_ground_active,
                        turn_x0, turn_y0, z_lift_active,
                        turn_x1, turn_y1, z_ground_active);
          break;
        case 2:

          set_site(2, turn_x0 + x_offset_turn, turn_y0, z_ground_active);
          break;
        case 3:
          // Rotate body on the ground.
          set_body_sync(turn_x0, turn_y0, z_ground_active,
                        turn_x1, turn_y1, z_ground_active,
                        turn_x0, turn_y0, z_ground_active,
                        turn_x1, turn_y1, z_ground_active);
          break;
        case 4:
          set_site(0, turn_x0 + x_offset_turn, turn_y0, z_lift_active);
          break;
        case 5:

          set_body_sync(x_default, y_default, z_lift_active,
                        x_default, y_default, z_ground_active,
                        x_default, y_default + y_step, z_ground_active,
                        x_default, y_default + y_step, z_ground_active);
          break;
        case 6:

          set_site(0, x_default + x_offset_turn, y_default, z_ground_active);
          turnRepeatCounter++;
          turnRightPhase = -1;
          break;
      }
    }
    else
    {
      switch (turnRightPhase) {
        case 0:
          set_site(1, x_default, y_default, z_lift_active);
          break;
        case 1:
          // Pre-position body while one leg is lifted.
          set_body_sync(turn_x1, turn_y1, z_ground_active,
                        turn_x0, turn_y0, z_lift_active,
                        turn_x1, turn_y1, z_ground_active,
                        turn_x0, turn_y0, z_ground_active);
          break;
        case 2:

          set_site(1, turn_x0 + x_offset_turn, turn_y0, z_ground_active);
          break;
        case 3:
          // Rotate body on the ground.
          set_body_sync(turn_x1, turn_y1, z_ground_active,
                        turn_x0, turn_y0, z_ground_active,
                        turn_x1, turn_y1, z_ground_active,
                        turn_x0, turn_y0, z_ground_active);
          break;
        case 4:
          set_site(3, turn_x0 + x_offset_turn, turn_y0, z_lift_active);
          break;
        case 5:

          set_body_sync(x_default, y_default + y_step, z_ground_active,
                        x_default, y_default + y_step, z_ground_active,
                        x_default, y_default, z_ground_active,
                        x_default, y_default, z_lift_active);
          break;
        case 6:

          set_site(3, x_default + x_offset_turn, y_default, z_ground_active);
          turnRepeatCounter++;
          turnRightPhase = -1;
          break;
      }
    }

    turnRightPhase++;
    moving = true;
  }

  if (allReached()) {
    moving = false;
  }
}

/* =====================================================
   stateFight
   ===================================================== */
void stateFight()
{
  const float y_dance        = y_step;
  const float z_dance        = z_default + 10;
  const float dance_sway     = 15;
  const float dance_tilt     = 20;
  const float dance_spd_base = 2.0f;
  const float y_normal_01    = y_default + y_step;
  const float y_normal_23    = y_default;

  if (!moving) {
    // Phase-driven pose sequence.
    switch (dancePhase) {
      case 0:

        move_speed = stand_seat_speed;
        set_body_sync(KEEP, KEEP, z_boot,
                      KEEP, KEEP, z_boot,
                      KEEP, KEEP, z_boot,
                      KEEP, KEEP, z_boot);
        break;

      case 1:

        move_speed = stand_seat_speed;
        set_body_sync(KEEP, KEEP, z_up,
                      KEEP, KEEP, z_up,
                      KEEP, KEEP, z_up,
                      KEEP, KEEP, z_up);
        break;

      case 2:

        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_dance, z_up,
                      x_default, y_dance, z_up,
                      x_default, y_dance, z_up,
                      x_default, y_dance, z_up);
        break;

      case 3:

        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_dance, z_boot,
                      x_default, y_dance, z_boot,
                      x_default, y_dance, z_boot,
                      x_default, y_dance, z_boot);
        break;

      case 4:

        move_speed = stand_seat_speed;
        set_body_sync(KEEP, KEEP, z_dance,
                      KEEP, KEEP, z_dance,
                      KEEP, KEEP, z_dance,
                      KEEP, KEEP, z_dance);
        break;

      case 5:

        move_speed = dance_spd_base;
        set_body_sync(KEEP, KEEP, z_dance - dance_tilt,
                      KEEP, KEEP, z_dance + dance_tilt,
                      KEEP, KEEP, z_dance - dance_tilt,
                      KEEP, KEEP, z_dance + dance_tilt);
        break;

      case 6:
        {
          // Accelerate sway as the routine progresses.
          float spd = dance_spd_base;
          if (danceCount > danceTarget / 4) spd = dance_spd_base * 2;
          if (danceCount > danceTarget / 2) spd = dance_spd_base * 3;
          move_speed = spd;
          set_body_sync(KEEP, y_dance - dance_sway, KEEP,
                        KEEP, y_dance + dance_sway, KEEP,
                        KEEP, y_dance - dance_sway, KEEP,
                        KEEP, y_dance + dance_sway, KEEP);
        }
        break;

      case 7:
        {
          // Mirror sway and advance cycle count.
          float spd = dance_spd_base;
          if (danceCount > danceTarget / 4) spd = dance_spd_base * 2;
          if (danceCount > danceTarget / 2) spd = dance_spd_base * 3;
          move_speed = spd;
          set_body_sync(KEEP, y_dance + dance_sway, KEEP,
                        KEEP, y_dance - dance_sway, KEEP,
                        KEEP, y_dance + dance_sway, KEEP,
                        KEEP, y_dance - dance_sway, KEEP);
          danceCount++;
          if (danceCount < danceTarget) {
            dancePhase = 5;
          }
        }
        break;

      case 8:

        move_speed = dance_spd_base;
        set_body_sync(KEEP, KEEP, z_dance,
                      KEEP, KEEP, z_dance,
                      KEEP, KEEP, z_dance,
                      KEEP, KEEP, z_dance);
        break;

      case 9:

        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_dance, z_boot,
                      x_default, y_dance, z_boot,
                      x_default, y_dance, z_boot,
                      x_default, y_dance, z_boot);
        break;

      case 10:

        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_dance, z_up,
                      x_default, y_dance, z_up,
                      x_default, y_dance, z_up,
                      x_default, y_dance, z_up);
      break;

      case 11:

        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_default + y_step, z_up,
                x_default, y_default + y_step, z_up,
                x_default, y_default,          z_up,
                x_default, y_default,          z_up);
        break;

      case 12:

        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_default + y_step, z_boot,
                x_default, y_default + y_step, z_boot,
                x_default, y_default,          z_boot,
                x_default, y_default,          z_boot);
      break;

      case 13:

        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_default + y_step, z_default,
                x_default, y_default + y_step, z_default,
                x_default, y_default,          z_default,
                x_default, y_default,          z_default);
        break;

      case 14:

        break;



      case 16:
        Serial.println("\\nFight fertig!");
        SerialBT.println("Fight fertig!");
        SerialBT.println("Bereit");
        dancePhase   = 0;
        danceCount   = 0;
        moving       = false;
        currentState = IDLE;
        break;
    }

    if (currentState == FIGHT) {
      dancePhase++;
      moving = true;
    }
  }

  if (allReached()) {
    moving = false;
  }
}

/* =====================================================
   stateDance
   ===================================================== */
void stateDance()
{
  const float y_center = y_step;
  const float y_inner  = y_center - y_step;
  const float x_inner  = x_default - x_step;
  const float y_normal_01 = y_default + y_step;
  const float y_normal_23 = y_default;

  switch (dancePhase)
  {
    case 0:
      if (!moving) {
        // Sit down (start pose).
        move_speed = stand_seat_speed;
        set_body_sync(KEEP, KEEP, z_boot,
                      KEEP, KEEP, z_boot,
                      KEEP, KEEP, z_boot,
                      KEEP, KEEP, z_boot);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        dancePhase++;
      }
      break;

    case 1:
      if (!moving) {
        // Lift body.
        move_speed = stand_seat_speed;
        set_body_sync(KEEP, KEEP, z_up,
                      KEEP, KEEP, z_up,
                      KEEP, KEEP, z_up,
                      KEEP, KEEP, z_up);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        dancePhase++;
      }
      break;

    case 2:
      if (!moving) {
        // Spread legs to dance stance.
        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_center, z_up,
                      x_default, y_center, z_up,
                      x_default, y_center, z_up,
                      x_default, y_center, z_up);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        dancePhase++;
      }
      break;

    case 3:
      if (!moving) {
        // Lower to boot height.
        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_center, z_boot,
                      x_default, y_center, z_boot,
                      x_default, y_center, z_boot,
                      x_default, y_center, z_boot);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        dancePhase++;
      }
      break;

    case 4:
      if (!moving) {
        move_speed = stand_seat_speed;
        set_body_sync(KEEP, KEEP, z_default,
                      KEEP, KEEP, z_default,
                      KEEP, KEEP, z_default,
                      KEEP, KEEP, z_default);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        dancePhase++;
      }
      break;

    case 5:
    case 7:
    case 9:
      // Short pauses to keep the sway rhythm.
      if (dancePauseStart == 0) {
        dancePauseStart = millis();
      }
      if (millis() - dancePauseStart >= DANCE_PAUSE_MS) {
        dancePauseStart = 0;
        if (dancePhase == 9) {
          danceCount++;
          String cyc = "Dance Zyklus " + String(danceCount) + "/" + String(danceTarget);
          SerialBT.println(cyc);
          if (danceCount < danceTarget) {
            dancePhase = 5;
            break;
          }
          dancePhase = 10;
          break;
        }
        dancePhase++;
      }
      break;

    case 6:
      if (!moving) {
        // Sway left.
        move_speed = body_move_speed;
        set_body_sync(x_default, y_inner, z_default,
                      x_inner, y_center, z_default,
                      x_inner, y_center, z_default,
                      x_default, y_inner, z_default);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        dancePhase++;
      }
      break;

    case 8:
      if (!moving) {
        // Sway right.
        move_speed = body_move_speed;
        set_body_sync(x_inner, y_center, z_default,
                      x_default, y_inner, z_default,
                      x_default, y_inner, z_default,
                      x_inner, y_center, z_default);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        dancePhase++;
      }
      break;

    case 10:
      if (!moving) {
        // Return to neutral stance.
        move_speed = body_move_speed;
        set_body_sync(x_default, y_center, z_default,
                      x_default, y_center, z_default,
                      x_default, y_center, z_default,
                      x_default, y_center, z_default);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        dancePhase++;
      }
      break;

    case 11:
      if (!moving) {
        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_center, z_boot,
                      x_default, y_center, z_boot,
                      x_default, y_center, z_boot,
                      x_default, y_center, z_boot);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        dancePhase++;
      }
      break;

    case 12:
      if (!moving) {
        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_center, z_up,
                      x_default, y_center, z_up,
                      x_default, y_center, z_up,
                      x_default, y_center, z_up);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        dancePhase++;
      }
      break;

    case 13:
      if (!moving) {
        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_default + y_step, z_up,
                      x_default, y_default + y_step, z_up,
                      x_default, y_default,          z_up,
                      x_default, y_default,          z_up);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        dancePhase++;
      }
      break;

    case 14:
      if (!moving) {
        move_speed = stand_seat_speed;
        set_body_sync(x_default, y_default + y_step, z_boot,
                      x_default, y_default + y_step, z_boot,
                      x_default, y_default,          z_boot,
                      x_default, y_default,          z_boot);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        dancePhase++;
      }
      break;

    case 15:
      Serial.println("\nDance fertig!");
      SerialBT.println("Dance fertig!");
      SerialBT.println("Bereit");
      dancePhase      = 0;
      danceCount      = 0;
      dancePauseStart = 0;
      moving          = false;
      currentState    = IDLE;
      break;

    default:
      dancePhase = 0;
      moving = false;
      currentState = IDLE;
      break;
  }
}

void stateHandwave()
{
  if (handwaveCount >= 3 && handwavePhase == 0) {
    Serial.println("\nHandwave fertig!");
    SerialBT.println("\nFertig!");
    SerialBT.println("Bereit");
    handwaveCount = 0;
    handwavePhase = 0;
    moving         = false;
    currentState   = IDLE;
    return;
  }

  if (!moving) {
    move_speed = wave_move_speed;

    static int waveLeg = 0;
    static float wave_y_base    = 0;
    static float wave_y_forward = 0;
    static float wave_z_return  = z_default;
    static float wave_z_target  = z_wave;
    static float wave_x_target  = x_wave;
    static bool waveFromSitting = false;
    static float tibiaBase      = 90.0f;
    const float tibiaDelta      = 20.0f;
    const int tibiaHoldMs       = 200;

    if (handwavePhase == 0 && handwaveCount == 0) {
      // Decide which leg to wave and whether we are sitting.
      wave_z_return = site_now[0][2];
      wave_x_target = x_wave;
      waveFromSitting = false;


      if (fabs(wave_z_return - z_boot) < 2.0) {
        waveFromSitting = true;
        wave_z_target = z_wave_sitting;
        wave_x_target = x_default + 8.0f;
        SerialBT.println("(sitzend)");
      } else {
        wave_z_target = z_wave;
        wave_x_target = x_wave;
        SerialBT.println("(stehend)");
      }

      if (fabs(site_now[0][1] - (y_default + y_step)) < 1.0) {
        waveLeg = 2;
        wave_y_base = site_now[2][1];
        SerialBT.println("Wave mit Bein 2");
      } else {
        waveLeg = 0;
        wave_y_base = site_now[0][1];
        SerialBT.println("Wave mit Bein 0");
      }
      wave_y_forward = wave_y_base + (waveFromSitting ? (0.6f * y_step) : y_step);
    }

    switch (handwavePhase) {
      case 0:
        // Lift and extend the wave leg.
        swing_leg(waveLeg, wave_x_target, wave_y_forward, wave_z_target, wave_z_target);
        tibiaBase = current_angles[waveLeg][1];
        break;

      case 1:
        {
          // Tibia flex.
          float tibiaTarget = applyJointLimit(1, tibiaBase - tibiaDelta);
          setServoAngle(servo_channel[waveLeg][1], tibiaTarget);
          current_angles[waveLeg][1] = tibiaTarget;
          delay(tibiaHoldMs);
        }
        break;

      case 2:
        {
          // Tibia extend.
          float tibiaTarget = applyJointLimit(1, tibiaBase + tibiaDelta);
          setServoAngle(servo_channel[waveLeg][1], tibiaTarget);
          current_angles[waveLeg][1] = tibiaTarget;

          handwaveCount++;
          String waveMsg = "Wave " + String(handwaveCount) + "/3";
          SerialBT.println(waveMsg);

          if (handwaveCount < 3) {

            handwavePhase = 0;
          }
          delay(tibiaHoldMs);
        }
        break;

      case 3:
        {
          // Return tibia to neutral.
          float tibiaTarget = applyJointLimit(1, tibiaBase);
          setServoAngle(servo_channel[waveLeg][1], tibiaTarget);
          current_angles[waveLeg][1] = tibiaTarget;
          delay(tibiaHoldMs);
        }
        break;

      case 4:
        {
          // Return leg to ground.
          float returnZ = wave_z_return;
          if (waveFromSitting && fabs(returnZ - z_boot) > 3.0f) {
            returnZ = z_boot;
          }
          swing_leg(waveLeg, x_default, wave_y_base, returnZ, wave_z_target);
        }
        break;
    }

    handwavePhase++;
    moving = true;
  }

  if (allReached()) {
    moving = false;

    if (handwavePhase > 4 && handwaveCount >= 3) {
      handwavePhase = 0;
    }
  }
}

void watchout()
{
  switch (watchoutPhase)
  {
    case 0:
      if (!moving) {
        // Raise rear body for first pose.
        SerialBT.println("Watchout Ph1");
        move_speed = stand_seat_speed;
        set_body_sync(KEEP, KEEP, KEEP,
                      KEEP, KEEP, KEEP,
                      KEEP, KEEP, z_dance,
                      KEEP, KEEP, z_dance);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        watchoutPauseStart = millis();
        watchoutPhase++;
      }
      break;

    case 1:
      if (watchoutPauseStart == 0) {
        watchoutPauseStart = millis();
      }
      if (millis() - watchoutPauseStart >= WATCHOUT_PAUSE_MS) {
        watchoutPauseStart = 0;
        watchoutPhase++;
      }
      break;

    case 2:
      if (!moving) {
        // Lower rear body for second pose.
        SerialBT.println("Watchout Ph2");
        move_speed = watchout_move_speed;
        set_body_sync(KEEP, KEEP, z_dance,
                      KEEP, KEEP, z_dance,
                      KEEP, KEEP, z_down,
                      KEEP, KEEP, z_down);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        watchoutPauseStart = millis();
        watchoutPhase++;
      }
      break;

    case 3:
      if (watchoutPauseStart == 0) {
        watchoutPauseStart = millis();
      }
      if (millis() - watchoutPauseStart >= WATCHOUT_PAUSE_MS) {
        watchoutPauseStart = 0;
        watchoutPhase++;
      }
      break;

    case 4:
      SerialBT.println("Watchout -> Stand");
      watchoutPhase = 0;
      watchoutPauseStart = 0;
      moving = false;
      currentState = STANDING;
      break;

    default:
      watchoutPhase = 0;
      watchoutPauseStart = 0;
      moving = false;
      currentState = IDLE;
      break;
  }
}

void roll()
{
  switch (rollPhase)
  {
    case 0:
      if (!moving) {
        // Tilt to one side.
        SerialBT.println("Roll Ph1");
        move_speed = leg_move_speed;
        set_body_sync(KEEP, KEEP, z_down,
                      KEEP, KEEP, z_down,
                      KEEP, KEEP, z_dance,
                      KEEP, KEEP, z_dance);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        rollPauseStart = millis();
        rollPhase++;
      }
      break;

    case 1:
      if (rollPauseStart == 0) {
        rollPauseStart = millis();
      }
      if (millis() - rollPauseStart >= DANCE_PAUSE_MS) {
        rollPauseStart = 0;
        rollPhase++;
      }
      break;

    case 2:
      if (!moving) {
        // Tilt to the other side.
        SerialBT.println("Roll Ph2");
        move_speed = leg_move_speed;
        set_body_sync(KEEP, KEEP, z_dance,
                      KEEP, KEEP, z_dance,
                      KEEP, KEEP, z_down,
                      KEEP, KEEP, z_down);
        moving = true;
      }
      if (moving && allReached()) {
        moving = false;
        rollPauseStart = millis();
        rollPhase++;
      }
      break;

    case 3:
      if (rollPauseStart == 0) {
        rollPauseStart = millis();
      }
      if (millis() - rollPauseStart >= DANCE_PAUSE_MS) {
        rollPauseStart = 0;
        rollCount++;
        String cyc = "Roll Zyklus " + String(rollCount) + "/" + String(danceTarget);
        SerialBT.println(cyc);

        if (rollCount < danceTarget) {
          rollPhase = 0;
        } else {
          rollPhase = 4;
        }
      }
      break;

    case 4:
      Serial.println("\nRoll fertig!");
      SerialBT.println("Roll fertig -> Stand");
      rollPhase = 0;
      rollCount = 0;
      rollPauseStart = 0;
      moving = false;
      currentState = STANDING;
      break;

    default:
      rollPhase = 0;
      rollCount = 0;
      rollPauseStart = 0;
      moving = false;
      currentState = IDLE;
      break;
  }
}

/* =====================================================
   stateCalibrate
   ===================================================== */
void stateCalibrate()
{
  Serial.println("Starte Servo-Kalibrierung: alle Servos auf 90 Grad...");
  SerialBT.println("Kalibrierung: alle Servos auf 90 Grad...");

  for (int i = 0; i < 4; i++) {
    for (int j = 0; j < 3; j++) {
      int ch = servo_channel[i][j];
      setServoAngle(ch, 90);
      current_angles[i][j] = 90;
      delay(80);
    }
  }

  Serial.println("Servo-Kalibrierung fertig. Alle 12 Servos stehen auf 90 Grad.");
  SerialBT.println("Kalibrierung fertig.");
  SerialBT.println("Bereit");

  moving = false;
  currentState = IDLE;
}

/* =====================================================
  isStiltMovementCommand
  ===================================================== */
bool isStiltMovementCommand(const String &cmd)
{
  return (cmd == "f" || cmd.startsWith("forward") ||
          cmd == "b" || cmd.startsWith("backward") ||
          cmd == "l" || cmd.startsWith("turn_left") ||
          cmd == "r" || cmd.startsWith("turn_right"));
}

/* =====================================================
  handleCommand
  ===================================================== */
void handleCommand()
{
  bool startsMotionCommand = false;
  String rawCommand = command;
  String cmd = rawCommand;
  bool isStiltRequest = false;

  // Stilt mode commands are prefixed with h_.
  if (cmd.startsWith("h_")) {
    isStiltRequest = true;
    cmd = cmd.substring(2);
  }

  String cmdMsg = "\n>>> " + rawCommand;
  Serial.println(cmdMsg);
  SerialBT.println(cmdMsg);

  if (rawCommand == "stop" && demoRunnerActive) {
    demoRunnerStopRequested = true;
    demoRunnerAwaitPause = false;
    demoRunnerPauseUntil = 0;
    demoRunnerPendingPauseMs = 0;
    demoRunnerAwaitIntermission = false;
    demoRunnerIntermissionUntil = 0;
    Serial.println("Stop erkannt: Demo endet nach aktuellem Teilschritt.");
    SerialBT.println("Demo stop nach Teilschritt...");
    return;
  }

  if (rawCommand == "stop" && (currentState == FIGHT || currentState == DANCE)) {
    Serial.println("Stop ignoriert: Tanz laeuft bis zum Ende.");
    SerialBT.println("Stop ignoriert waehrend Tanz.");
    return;
  }


  if (rawCommand == "stop") {
    requestGracefulStop();
    return;
  }

  if (currentState != IDLE && currentState != ERROR_STATE) {
    Serial.println("Roboter ist beschaeftigt!");
    SerialBT.println("Warte...");
    SerialBT.println("'stop' zum Abbrechen");
    return;
  }

  if (isStiltRequest && !isStiltMovementCommand(cmd)) {
    Serial.println("Unbekannt fuer Stelzenmodus: " + rawCommand);
    SerialBT.println("Unbekannt fuer Stelzenmodus: " + rawCommand);
    return;
  }

  if (batteryCriticalActive && !isCriticalBatteryCommandAllowed(cmd)) {
    String lockMsg = "Akku kritisch <=6.2V: neue Bewegung gesperrt";
    Serial.println(lockMsg);
    SerialBT.println(lockMsg);
    bleSend(lockMsg);
    batteryAutoSitPending = true;
    return;
  }

  bool needsNormalGround =
    isStiltMovementCommand(cmd) ||
    cmd == "stand" || cmd == "sit" ||
    cmd == "wave" || cmd == "handwave" ||
    cmd == "fight" || cmd == "dance" ||
    cmd == "roll" ||
    cmd == "watchout";

  // Leave stilt mode before normal ground movements.
  if (stiltModeActive && !isStiltRequest && needsNormalGround) {
    stiltModeActive = false;
    z_ground_active = z_default;
    z_lift_active = z_up;
    deferredCommand = cmd;
    stopRequested = false;
    pendingState = IDLE;
    currentState = STANDING;
    Serial.println("Stelzenmodus verlassen -> zuerst Normalstand");
    SerialBT.println("Stelzenmodus AUS -> Normalstand...");
    markCommandStarted();
    return;
  }

  // Enter stilt mode by moving to a high stand first.
  if (isStiltRequest && !stiltModeActive) {
    stiltModeActive = true;
    z_ground_active = z_ground_stilt;
    z_lift_active = z_lift_stilt;
    deferredCommand = rawCommand;
    stopRequested = false;
    pendingState = IDLE;
    currentState = STANDING;
    Serial.println("Stelzenmodus aktiv -> zuerst Hochstand");
    SerialBT.println("Stelzenmodus AN -> Hochstand...");
    markCommandStarted();
    return;
  }



  bool isSitting = (site_now[0][2] > (z_ground_active + z_boot) / 2.0f);

  if (cmd == "stand") {
    stopRequested = false;
    pendingState = IDLE;
    currentState = STANDING;
    startsMotionCommand = true;
  }
  else if (cmd == "sit") {
    stopRequested = false;
    currentState = SITTING;
    startsMotionCommand = true;
  }

  else if (cmd == "f" || cmd.startsWith("forward")) {
    stopRequested = false;
    int steps = 1;
    if (cmd.length() > 7)
      steps = cmd.substring(7).toInt();
    steps = constrain(steps, 1, MAX_STEPS);
    globalStepCounter = 0;
    targetSteps       = steps;
    forwardPhase      = 0;
    String msg = "-> " + String(steps) + " Schritt(e) vorwaerts";
    Serial.println(msg);
    SerialBT.println(msg);
    if (isSitting) {
      pendingState = STEP_FORWARD;
      currentState = STANDING;
      SerialBT.println("Stehe auf...");
    } else {
      currentState = STEP_FORWARD;
    }
    startsMotionCommand = true;
  }

  else if (cmd == "b" || cmd.startsWith("backward")) {
    stopRequested = false;
    int steps = 1;
    if (cmd.length() > 8)
      steps = cmd.substring(8).toInt();
    steps = constrain(steps, 1, MAX_STEPS);
    globalStepCounter = 0;
    targetSteps       = steps;
    backwardPhase     = 0;
    String msg = "<- " + String(steps) + " Schritt(e) rueckwaerts";
    Serial.println(msg);
    SerialBT.println(msg);
    if (isSitting) {
      pendingState = STEP_BACKWARD;
      currentState = STANDING;
      SerialBT.println("Stehe auf...");
    } else {
      currentState = STEP_BACKWARD;
    }
    startsMotionCommand = true;
  }

  else if (cmd == "l" || cmd.startsWith("turn_left")) {
    stopRequested = false;
    int turns = 1;
    if (cmd.length() > 9)
      turns = cmd.substring(9).toInt();
    turns = constrain(turns, 1, 10);
    turnRepeatCounter = 0;
    turnRepeatTarget  = turns;
    turnLeftPhase     = 0;
    String msg = String(turns) + "x links";
    Serial.println(msg);
    SerialBT.println(msg);
    if (isSitting) {
      pendingState = TURN_LEFT;
      currentState = STANDING;
      SerialBT.println("Stehe auf...");
    } else {
      currentState = TURN_LEFT;
    }
    startsMotionCommand = true;
  }

  else if (cmd == "r" || cmd.startsWith("turn_right")) {
    stopRequested = false;
    int turns = 1;
    if (cmd.length() > 10)
      turns = cmd.substring(10).toInt();
    turns = constrain(turns, 1, 10);
    turnRepeatCounter = 0;
    turnRepeatTarget  = turns;
    turnRightPhase    = 0;
    String msg = String(turns) + "x rechts";
    Serial.println(msg);
    SerialBT.println(msg);
    if (isSitting) {
      pendingState = TURN_RIGHT;
      currentState = STANDING;
      SerialBT.println("Stehe auf...");
    } else {
      currentState = TURN_RIGHT;
    }
    startsMotionCommand = true;
  }

  else if (cmd == "fight") {
    stopRequested = false;
    dancePhase    = 0;
    danceCount    = 0;
    danceTarget   = 10;
    dancePauseStart = 0;
    currentState  = FIGHT;
    Serial.println("Starte Fight!");
    SerialBT.println("Fight startet...");
    startsMotionCommand = true;
  }
  else if (cmd == "dance") {
    stopRequested = false;
    dancePhase    = 0;
    danceCount    = 0;
    if (danceTarget < 1) {
      danceTarget = 1;
    }
    dancePauseStart = 0;
    currentState  = DANCE;
    Serial.println("Starte Dance!");
    SerialBT.println("Dance startet...");
    startsMotionCommand = true;
  }
  else if (cmd == "demo") {
    if (demoRunnerActive) {
      Serial.println("Demo laeuft bereits.");
      SerialBT.println("Demo laeuft bereits.");
      return;
    }
    stopRequested = false;
    startDemoRunner();
  }
  else if (cmd == "wave" || cmd == "handwave") {
    stopRequested = false;
    handwaveCount = 0;
    handwavePhase = 0;
    currentState  = HANDWAVE;
    startsMotionCommand = true;
  }
  else if (cmd == "roll") {
    stopRequested = false;
    rollPhase = 0;
    rollCount = 0;
    rollPauseStart = 0;
    if (danceTarget < 1) {
      danceTarget = 1;
    }

    bool isStandingPose = true;
    for (int i = 0; i < 4; i++) {
      if (fabs(site_now[i][2] - z_ground_active) > 2.0f) {
        isStandingPose = false;
        break;
      }
    }

    if (!isStandingPose) {
      pendingState = ROLL;
      currentState = STANDING;
      SerialBT.println("Stehe auf...");
    } else {
      currentState = ROLL;
    }
    startsMotionCommand = true;
  }
  else if (cmd == "watchout") {
    stopRequested = false;
    watchoutPhase = 0;
    watchoutPauseStart = 0;

    bool isStandingPose = true;
    for (int i = 0; i < 4; i++) {
      if (fabs(site_now[i][2] - z_ground_active) > 2.0f) {
        isStandingPose = false;
        break;
      }
    }

    if (!isStandingPose) {
      pendingState = WATCHOUT;
      currentState = STANDING;
      SerialBT.println("Stehe auf...");
    } else {
      currentState = WATCHOUT;
    }
    startsMotionCommand = true;
  }
  else if (cmd == "calibrate_servos") {
    stopRequested = false;
    currentState  = CALIBRATE;
    startsMotionCommand = true;
  }
  else if (cmd == "reset") {
    globalStepCounter = 0;
    targetSteps       = 1;
    Serial.println("Reset!");
    SerialBT.println("Reset!");
  }
  else if (cmd == "battery" || cmd == "batt") {
    updateBatteryStatus(true);
    String msg = batteryStatusText();
    Serial.println(msg);
    SerialBT.println(msg);
    bleSend(msg);
  }
  else if (cmd == "state") {
    String msg  = "State: " + getStateName(currentState);
           msg += "\nSchritt: " + String(globalStepCounter) +
                  "/" + String(targetSteps);
    msg += "\nStelzen: " + String(stiltModeActive ? "AN" : "AUS");
    Serial.println(msg);
    SerialBT.println(msg);
  }
  else if (cmd == "angles") {
    showAnglesDetailed();
  }
  else if (cmd == "help" || cmd == "h") {
    printHelp();
  }
  else {
    Serial.println("Unbekannt: " + rawCommand);
    SerialBT.println("Unbekannt: " + rawCommand);
  }

  if (startsMotionCommand && currentState != IDLE && currentState != ERROR_STATE) {
    markCommandStarted();
  }
}

void requestGracefulStop()
{
  resetDemoRunner();


  if (currentState == IDLE || currentState == ERROR_STATE) {
    globalStepCounter  = 0;
    targetSteps        = 1;
    turnRepeatCounter  = 0;
    turnRepeatTarget   = 0;
    forwardPhase       = 0;
    backwardPhase      = 0;
    turnLeftPhase      = 0;
    turnRightPhase     = 0;
    handwavePhase      = 0;
    handwaveCount      = 0;
    rollPhase          = 0;
    rollCount          = 0;
    rollPauseStart     = 0;
    watchoutPhase      = 0;
    watchoutPauseStart = 0;
    dancePhase         = 0;
    danceCount         = 0;
    dancePauseStart    = 0;
    deferredCommand    = "";
    moving             = false;
    stopRequested      = false;
    currentState       = IDLE;
    Serial.println("Gestoppt!");
    SerialBT.println("Gestoppt!");
    return;
  }


  stopRequested = true;
  switch (currentState) {
    case STEP_FORWARD:
    case STEP_BACKWARD:
      targetSteps = globalStepCounter + 1;
      Serial.println("Stop erkannt -> Stop nach aktuellem Schritt.");
      SerialBT.println("Stop nach aktuellem Schritt...");
      break;

    case TURN_LEFT:
    case TURN_RIGHT:
      turnRepeatTarget = turnRepeatCounter + 1;
      Serial.println("Stop erkannt -> Stop nach aktueller Drehung.");
      SerialBT.println("Stop nach aktueller Drehung...");
      break;

    default:

      rollPhase = 0;
      rollCount = 0;
      rollPauseStart = 0;
      watchoutPhase = 0;
      watchoutPauseStart = 0;
      deferredCommand = "";
      moving       = false;
      stopRequested = false;
      currentState = IDLE;
      Serial.println("Gestoppt!");
      SerialBT.println("Gestoppt!");
      break;
  }
}

/* =====================================================
   set_site
   ===================================================== */
void set_site(int leg, float x, float y, float z)
{
  float length_x = 0, length_y = 0, length_z = 0;

  if (x != KEEP) length_x = x - site_now[leg][0];
  if (y != KEEP) length_y = y - site_now[leg][1];
  if (z != KEEP) length_z = z - site_now[leg][2];

  float length = sqrt(pow(length_x, 2) + pow(length_y, 2) + pow(length_z, 2));
  if (length < 0.1) return;

  temp_speed[leg][0] = length_x / length * move_speed;
  temp_speed[leg][1] = length_y / length * move_speed;
  temp_speed[leg][2] = length_z / length * move_speed;

  if (x != KEEP) site_expect[leg][0] = x;
  if (y != KEEP) site_expect[leg][1] = y;
  if (z != KEEP) site_expect[leg][2] = z;



  site_start[leg][0] = site_now[leg][0];
  site_start[leg][1] = site_now[leg][1];
  site_start[leg][2] = site_now[leg][2];
  move_t[leg]  = 0.0f;
  move_dt[leg] = move_speed / length;
}

/* =====================================================
   set_body_sync
   ===================================================== */
void set_body_sync(float x0, float y0, float z0,
                  float x1, float y1, float z1,
                  float x2, float y2, float z2,
                  float x3, float y3, float z3)
{
  float tx[4] = {x0, x1, x2, x3};
  float ty[4] = {y0, y1, y2, y3};
  float tz[4] = {z0, z1, z2, z3};


  float maxLen = 0;
  for (int i = 0; i < 4; i++) {
    float dx = (tx[i] != KEEP) ? tx[i] - site_now[i][0] : 0;
    float dy = (ty[i] != KEEP) ? ty[i] - site_now[i][1] : 0;
    float dz = (tz[i] != KEEP) ? tz[i] - site_now[i][2] : 0;
    float len = sqrt(dx*dx + dy*dy + dz*dz);
    if (len > maxLen) maxLen = len;
  }
  if (maxLen < 0.1f) return;


  // Use a shared step size so all legs arrive together.
  float sharedDt = move_speed / maxLen;

  for (int i = 0; i < 4; i++) {

    site_start[i][0] = site_now[i][0];
    site_start[i][1] = site_now[i][1];
    site_start[i][2] = site_now[i][2];

    if (tx[i] != KEEP) site_expect[i][0] = tx[i];
    if (ty[i] != KEEP) site_expect[i][1] = ty[i];
    if (tz[i] != KEEP) site_expect[i][2] = tz[i];

    move_t[i]  = 0.0f;
    move_dt[i] = sharedDt;
  }
}

bool allReached()
{
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 3; j++)
      if (fabs(site_now[i][j] - site_expect[i][j]) >= 0.5)
        return false;
  return true;
}



float smoothstep(float t)
{
  t = constrain(t, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}



float tuned_ease(float t)
{
  float tc = constrain(t, 0.0f, 1.0f);
  float accel = constrain(accel_multiplier, ACCEL_MULTIPLIER_MIN, ACCEL_MULTIPLIER_MAX);
  float decel = constrain(decel_multiplier, DECEL_MULTIPLIER_MIN, DECEL_MULTIPLIER_MAX);
  float strength = constrain(easing_strength, EASING_STRENGTH_MIN, EASING_STRENGTH_MAX);


  decel = constrain(decel, accel * DECEL_TO_ACCEL_MIN, accel * DECEL_TO_ACCEL_MAX);

  // Blend adjustable ease-in/out with smoothstep.
  float tw = tc;
  if (tc < 0.5f) {
    float u = tc * 2.0f;
    tw = 0.5f * pow(u, 1.0f / accel);
  } else {
    float u = (1.0f - tc) * 2.0f;
    tw = 1.0f - 0.5f * pow(u, 1.0f / decel);
  }

  float s3 = smoothstep(tw);
  if (strength <= 1.0f) {

    return tw + (s3 - tw) * strength;
  }


  float k = strength - 1.0f;
  float s5 = tw * tw * tw * (tw * (tw * 6.0f - 15.0f) + 10.0f);
  return s3 + (s5 - s3) * k;
}



float bezier3(float t, float p0, float p1, float p2, float p3)
{
  float u = 1.0f - t;
  return u*u*u*p0 + 3.0f*u*u*t*p1 + 3.0f*u*t*t*p2 + t*t*t*p3;
}

/* =====================================================
   swing_leg
   ===================================================== */
void swing_leg(int leg, float x_to, float y_to, float z_floor, float z_peak)
{
  float x0 = site_now[leg][0];
  float y0 = site_now[leg][1];
  float z0 = site_now[leg][2];
  int swingSteps = constrain(swing_steps_runtime, SWING_STEPS_MIN, SWING_STEPS_MAX);

  // Bezier arc for the swing leg while holding others.
  for (int k = 1; k <= swingSteps; k++)
  {
    float t  = (float)k / (float)swingSteps;

    float ts = tuned_ease(t);


    float bx = x0 + ts * (x_to - x0);
    float by = y0 + ts * (y_to - y0);


    float bz = bezier3(ts, z0, z_peak, z_peak, z_floor);


    site_now[leg][0]    = bx;
    site_now[leg][1]    = by;
    site_now[leg][2]    = bz;
    site_expect[leg][0] = bx;
    site_expect[leg][1] = by;
    site_expect[leg][2] = bz;
    site_start[leg][0]  = bx;
    site_start[leg][1]  = by;
    site_start[leg][2]  = bz;
    move_t[leg]         = 1.0f;

    float a, b, g;

    cartesian_to_polar(a, b, g, bx, by, bz);
    polar_to_servo(leg, a, b, g);


    // Refresh remaining legs to maintain support.
    for (int i = 0; i < 4; i++) {
      if (i == leg) continue;
      cartesian_to_polar(a, b, g,
                         site_now[i][0],
                         site_now[i][1],
                         site_now[i][2]);
      polar_to_servo(i, a, b, g);
    }

    delay(SERVO_INTERVAL);
  }
}

void servo_service()
{
  float a, b, g;

  // Interpolate each leg and apply IK each tick.
  for (int i = 0; i < 4; i++)
  {

    move_t[i] += move_dt[i];

    if (move_t[i] >= 1.0f) {

      move_t[i] = 1.0f;
      site_now[i][0] = site_expect[i][0];
      site_now[i][1] = site_expect[i][1];
      site_now[i][2] = site_expect[i][2];
    } else {

      float s = tuned_ease(move_t[i]);
      site_now[i][0] = site_start[i][0] + s * (site_expect[i][0] - site_start[i][0]);
      site_now[i][1] = site_start[i][1] + s * (site_expect[i][1] - site_start[i][1]);
      site_now[i][2] = site_start[i][2] + s * (site_expect[i][2] - site_start[i][2]);
    }

    cartesian_to_polar(a, b, g,
                       site_now[i][0],
                       site_now[i][1],
                       site_now[i][2]);

    polar_to_servo(i, a, b, g);
  }
}

void cartesian_to_polar(float &a, float &b, float &g,
                        float x,  float y,  float z)
{
  // Inverse kinematics: cartesian position to joint angles.
  float v, w;
  w = (x >= 0 ? 1 : -1) * sqrt(pow(x, 2) + pow(y, 2));
  v = w - length_c;

  float cosA = (pow(length_a, 2) - pow(length_b, 2) + pow(v, 2) + pow(z, 2)) /
               (2 * length_a * sqrt(pow(v, 2) + pow(z, 2)));
  cosA = constrain(cosA, -1.0f, 1.0f);
  a = atan2(z, v) + acos(cosA);

  float cosVal = (pow(length_a,2) + pow(length_b,2) - pow(v,2) - pow(z,2))
               / (2 * length_a * length_b);
  cosVal = constrain(cosVal, -1.0f, 1.0f);
  b = acos(cosVal);

  g = (w >= 0) ? atan2(y, x) : atan2(-y, -x);

  a = a / pi * 180;
  b = b / pi * 180;
  g = g / pi * 180;
}

/* =====================================================
   polar_to_servo
   ===================================================== */
void polar_to_servo(int leg, float a, float b, float g)
{
  if (leg == 0) {
    a = a + 90;
    b = 180 - b;
    g = 90 - g;
  }
  else if (leg == 1) {
    a = 90 - a;
    b = b;
    g = 90 + g;
  }
  else if (leg == 2) {
    a = 90 - a;
    b = b;
    g = 90 + g;
  }
  else if (leg == 3) {
    a = 90 + a;
    b = 180 - b;
    g = 90 - g;
  }


  a = applyJointLimit(0, a);
  b = applyJointLimit(1, b);
  g = applyJointLimit(2, g);

  current_angles[leg][0] = a;
  current_angles[leg][1] = b;
  current_angles[leg][2] = g;


  setServoAngle(servo_channel[leg][0], a);
  setServoAngle(servo_channel[leg][1], b);
  setServoAngle(servo_channel[leg][2], g);
}

/* =====================================================
   showAnglesCompact
   ===================================================== */
void showAnglesCompact()
{
  String msg = "| ";
  for (int i = 0; i < 4; i++) {
    msg += "L" + String(i) + ":" +
           String((int)current_angles[i][0]) + "," +
           String((int)current_angles[i][1]) + "," +
           String((int)current_angles[i][2]) + " ";
    if (i < 3) msg += "| ";
  }
  msg += "|";
  Serial.println(msg);
}

void showAnglesDetailed()
{
  Serial.println("\n==================================================");
  Serial.println("           SERVO-WINKEL (GRAD)                    ");
  Serial.println("==================================================");

  const char* jointNames[] = {"FEMUR", "TIBIA", "COXA "};

  for (int i = 0; i < 4; i++) {
    Serial.print(" Bein ");
    Serial.print(i);
    Serial.print(" | ");
    for (int j = 0; j < 3; j++) {
      Serial.print(jointNames[j]);
      Serial.print(": ");
      int angle = (int)current_angles[i][j];
      if (angle < 100) Serial.print(" ");
      if (angle < 10)  Serial.print(" ");
      Serial.print(angle);
      Serial.print(" ");
      if (j < 2) Serial.print("| ");
    }
    Serial.println();
  }

  Serial.println("==================================================\n");

  String btMsg = "\n--- WINKEL ---\n";
  for (int i = 0; i < 4; i++) {
    btMsg += "B" + String(i) + ": F=" +
             String((int)current_angles[i][0]) + " T=" +
             String((int)current_angles[i][1]) + " C=" +
             String((int)current_angles[i][2]) + "\n";
  }
  btMsg += "--------------\n";
  SerialBT.print(btMsg);
}

/* =====================================================
   getStateName
   ===================================================== */
String getStateName(RobotState state)
{
  switch (state) {
    case IDLE:          return "IDLE";
    case INIT:          return "INIT";
    case STANDING:      return "STANDING";
    case SITTING:       return "SITTING";
    case STEP_FORWARD:  return "FORWARD";
    case STEP_BACKWARD: return "BACKWARD";
    case TURN_LEFT:     return "LEFT";
    case TURN_RIGHT:    return "RIGHT";
    case FIGHT:       return "FIGHT";
    case DANCE:         return "DANCE";
    case HANDWAVE:      return "HANDWAVE";
    case ROLL:          return "ROLL";
    case WATCHOUT:      return "WATCHOUT";
    case CALIBRATE:     return "CALIBRATE";
    case ERROR_STATE:   return "ERROR";
    default:            return "UNKNOWN";
  }
}

/* =====================================================
   printHelp
   ===================================================== */
void printHelp()
{
  String help = "\n=======================\n";
  help += "   BEFEHLE UEBERSICHT  \n";
  help += "=======================\n";
  help += " BEWEGUNG:               \n";
  help += " forward/f   - 1 Schritt \n";
  help += " forward3    - 3 Schritte\n";
  help += " backward/b  - 1 zurueck \n";
  help += " backward3   - 3 zurueck \n";
  help += " l           - 1x links  \n";
  help += " turn_left3  - 3x links  \n";
  help += " r           - 1x rechts \n";
  help += " turn_right2 - 2x rechts \n";
  help += " h_forward3  - Stelzen vor\n";
  help += " h_backward2 - Stelzen rueck\n";
  help += " h_turn_left2  - Stelzen links\n";
  help += " h_turn_right2 - Stelzen rechts\n";
  help += " fight     - Dance-Show\n";
  help += " dance       - Sway-Dance\n";
  help += " demo        - Random-Routinen (bis stop)\n";
  help += " wave        - Tibia-Wave\n";
  help += " handwave    - Alias (auch im Sitzen)\n";
  help += " roll        - Seiten z_dance/z_down schaukeln (danceTarget)\n";
  help += " watchout    - Links z_dance -> Pause -> links z_down -> Stand\n";
  help += "                       \n";
  help += " BASIS:                \n";
  help += " stand      - Aufstehen\n";
  help += " sit        - Hinsetzen\n";
  help += "                       \n";
  help += " CONTROL:              \n";
  help += " calibrate_servos - alle Servos auf 90 Grad\n";
  help += " battery    - Akku-Status\n";
  help += " stop       - Stopp    \n";
  help += " reset      - Reset    \n";
  help += " state      - Status   \n";
  help += " angles     - Winkel   \n";
  help += " help       - Hilfe    \n";
  help += "=======================\n";

  Serial.print(help);
  SerialBT.print(help);
}

/* =====================================================
   read_command
   ===================================================== */
void read_command()
{

#ifdef ENABLE_BLUETOOTH
  // ---- Đọc lệnh từ Classic Bluetooth ----
  while (SerialBT.available())
  {
    char c = SerialBT.read();
    if (c == '\n' || c == '\r')
    {
      if (command.length() > 0)
      {
        command.trim();
        command.toLowerCase();
        cmd_ready = true;
        Serial.print("BT RX CMD: ");
        Serial.println(command);
      }
    }
    else
    {
      command += c;
    }
  }
#endif


  while (Serial.available())
  {
    char c = Serial.read();
    if (c == '\n' || c == '\r')
    {
      if (command.length() > 0)
      {
        command.trim();
        command.toLowerCase();
        cmd_ready = true;
        Serial.print("USB RX CMD: ");
        Serial.println(command);
      }
    }
    else
    {
      command += c;
    }
  }
}

/* =====================================================
   WiFi/WebSocket Handlers
   ===================================================== */
void handleRoot()
{
  server.send_P(200, "text/html", WEBPAGE);
}

void webSocketEvent(uint8_t num,
                    WStype_t type,
                    uint8_t * payload,
                    size_t length)
{
  switch(type)
  {
    case WStype_CONNECTED:
    {
      IPAddress ip = webSocket.remoteIP(num);
      Serial.println("-------------------------");
      Serial.println("Web Client Connected");
      Serial.println(ip);
      Serial.println("-------------------------");
      break;
    }

    case WStype_DISCONNECTED:
      Serial.println("Web Client Disconnected");
      break;

    case WStype_TEXT:
    {
      command = String((char*)payload, length);
      command.trim();
      command.toLowerCase();
      cmd_ready = true;
      Serial.print("WEB CMD : ");
      Serial.println(command);
      break;
    }

    default:
      break;
  }
}
