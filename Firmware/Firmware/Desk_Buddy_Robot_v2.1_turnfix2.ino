// ==================================================
// IRIS - COMPLETE WITH CHARMING FACE + ALL 4 MOTORS
// Features: 
//   - Charming water eyes mood (accessible via touch/mood change)
//   - All 4 motors work in every movement
//   - 8 different movement patterns
//   - Shake → Dizzy → Angry
//
// Fixed version (v2.1-fixed):
//   - Falls asleep by itself after SLEEP_INTERVAL awake, wakes after SLEEP_DURATION
//     (or on touch / shake / being picked up)
//   - Touch controls: single tap = charming face + happy wiggle (5 s),
//     double tap = next mood (cycles back to AUTO = weather mood),
//     triple tap = wandering ON/OFF, hold 4 s = next page
//   - Excited / Suspicious / Angry / Dizzy moods now have their own faces
//   - A mood picked by double tap is no longer overwritten by the weather
//   - Wiggle pattern really wiggles left/right
//   - Motor soft-start + short brake before reversing (fewer current spikes)
//   - Motors stop while weather is downloaded; HTTP timeouts added
//   - City / time zone set for Thailand
//   - Triple tap = wandering ON/OFF (parked: wheels stay still, faces still react)
//   - Eyes follow a tilt much more (and further when parked); gyro offset calibration
//   - Eyes: left/right direction fixed; own fast tilt filter so the eyes snap back
//     to the centre when IRIS is level; eye animation speed no longer depends on
//     how fast the screen refreshes
//   - Eyes (eyes-3): quicker tilt filter and crisper eye/pupil springs; eyes drift
//     back to the middle while dizzy/angry/scared instead of freezing; build tag
//     on the boot screen
//   - Eyes (eyes-4): eyes keep following the tilt while startled; parked IRIS is
//     no longer startled by tilting (PARKED_TILT_SCARE), tilting still wakes it
//   - Shake (shake-2): IRIS's own wheels no longer make it dizzy: jolts right after
//     a start/stop/reverse are ignored and a harder shake is needed while driving
//   - Turns (turns-1): ROTATE / CIRCLE / WIGGLE turn in arcs instead of spinning
//   - turns-2: WIGGLE removed from the random moves (6 moves now)
//     in place or locking one side, so IRIS no longer judders on smooth floors
//   - softstart: 200 ms brake + 250 ms ramp before driving, reset reason on boot
//   - turnfix: ROTATE spins on the spot again (CIRCLE stays a wide arc), and
//     shaking IRIS in your hand while it wanders makes it dizzy again
//   - turnfix2: no more DIZZY/SCARED by itself after a stop or a turn. The
//     tilt for edge/pick-up detection has its own filter that ignores pauses
//     (motor brake/ramp, WiFi, boot), and the MPU keeps updating while the
//     motors brake and ramp
// ==================================================

#define IRIS_BUILD "v2.1 turnfix2"   // shown on the boot screen and in the Serial Monitor

#include <WiFi.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <MPU6050_tockn.h>
#include <esp_system.h>   // esp_reset_reason(): shows why IRIS restarted

MPU6050 mpu6050(Wire);

// ==================================================
// WIFI CREDENTIALS
// ==================================================
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* OPENWEATHER_API_KEY = "YOUR_OPENWEATHER_API_KEY";
const char* CITY = "Bangkok";       // change to your city (English name used by OpenWeather)
const char* COUNTRY_CODE = "TH";
const char* TIMEZONE = "ICT-7";      // Thailand, UTC+7 (POSIX TZ format)

// ==================================================
// HARDWARE CONFIGURATION
// ==================================================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SDA_PIN D6
#define SCL_PIN D7
#define TOUCH_PIN D4

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ==================================================
// L298N MOTOR PINS - MATCHED TO robot.kicad_pcb v2.1
// ENA/ENB are hard-wired to 5V on the PCB.
// PWM is therefore applied to the IN pins.
// ==================================================
#define LEFT_FRONT_IN1   D3  // M1_IN1
#define LEFT_FRONT_IN2   D2  // M1_IN2
#define LEFT_BACK_IN1    D1  // M2_IN3
#define LEFT_BACK_IN2    D0  // M2_IN4
#define RIGHT_FRONT_IN1  D10 // M3_IN1
#define RIGHT_FRONT_IN2  D9  // M3_IN2
#define RIGHT_BACK_IN1   D8  // M4_IN3
#define RIGHT_BACK_IN2   D5  // M4_IN4

#define MOTOR_PWM_FREQ 20000
#define MOTOR_PWM_BITS 8
int motorSpeed = 180; // 0-255; 180 = about 70.6% duty

// Wandering: IRIS drives around by itself. Triple tap the touch sensor to
// turn it ON/OFF. When OFF (parked) the wheels never turn; faces still react.
#define WANDER_ON_BOOT true   // false = start parked after power-on
bool wanderEnabled = WANDER_ON_BOOT;
const char* toastText = nullptr;  // short message shown on the face page
unsigned long toastUntil = 0;

// Set one of these to true only if that physical wheel spins backward
// when the robot is commanded to move forward. Motor wiring/installation
// polarity cannot be inferred from the PCB net names alone.
#define LEFT_FRONT_INVERTED   false
#define LEFT_BACK_INVERTED    false
#define RIGHT_FRONT_INVERTED  true    // tested: right wheels spun backwards
#define RIGHT_BACK_INVERTED   true    // tested: right wheels spun backwards

// ==================================================
// MPU6050 MOTION VARIABLES
// ==================================================
#define CALIBRATION_SAMPLES 100
float calibAngleX = 0, calibAngleY = 0, calibAngleZ = 0;
float calibAccAngleX = 0, calibAccAngleY = 0;
bool isCalibrated = false;
float currentRoll = 0, currentPitch = 0;   // slow, steady tilt: used for table-edge detection
float lookRoll = 0, lookPitch = 0;         // fast tilt: used only for the eyes
unsigned long lastLookUpdate = 0;

// SHAKE DETECTION
float shakeIntensity = 0;
float shakeAccumulator = 0;
bool isShaking = false;
unsigned long shakeStartTime = 0;
unsigned long shakeEndTime = 0;
const int SHAKE_DURATION = 1500;

bool isAngry = false;
unsigned long angryEndTime = 0;
const int ANGRY_DURATION = 2500;
// Shake detection must not be fooled by IRIS's own wheels (start/stop clunks,
// wheels juddering while turning on a smooth floor).
const float SHAKE_THRESHOLD = 10.0;                     // wheels still: a normal shake
const float SHAKE_THRESHOLD_DRIVING = 25.0;             // wheels turning: needs a much harder shake
const unsigned long SHAKE_IGNORE_AFTER_MOTOR_MS = 400;  // ignore the jolt right after a start/stop/reverse
unsigned long lastMotorJolt = 0;
unsigned long lastBrakeTime = 0;  // when a moving wheel was last braked

bool isScared = false;
unsigned long scaredEndTime = 0;
const int SCARED_DURATION = 1500;
float tiltThreshold = 12.0;                // wandering: tilt this far = table edge -> scared
#define PARKED_TILT_SCARE false            // parked: tilting doesn't startle IRIS (no wheels, no edge)
const float PARKED_TILT_THRESHOLD = 30.0;  // used only if PARKED_TILT_SCARE is true

// Eye tracking: how much the eyes follow a tilt
const float PUPIL_PX_PER_DEG = 0.8;   // pupil reaches the edge of the eye at ~11 degrees
const float EYE_PX_PER_DEG = 0.35;    // the whole eye shifts a little too...
const float EYE_SHIFT_MAX_X = 10;     // ...at most this many pixels sideways
const float EYE_SHIFT_MAX_Y = 5;      // ...and up/down
// If the eyes move the wrong way, flip these (MOTION_DEBUG 1 helps):
#define TILT_SWAP_XY  true    // true: tilting left/right moves the eyes up/down
#define TILT_INVERT_X false   // flip if the eyes look the wrong way left/right
#define TILT_INVERT_Y true    // flip if the eyes look the wrong way up/down
// The eyes use their own fast tilt filter so they snap back to the centre
// when IRIS is level again (the library's filter can take several seconds).
const float LOOK_TAU_S = 0.06;          // seconds; smaller = quicker but more jittery
const float LOOK_TAU_MOVING_S = 0.15;   // steadier while the wheels are driving
const float LOOK_DEADBAND_DEG = 1.5;  // tilts smaller than this count as level
#define MOTION_DEBUG 0        // 1 = print roll/pitch in the Serial Monitor 4x per second
bool wasAtEdge = false;

bool isSleeping = false;
unsigned long sleepStartTime = 0;
unsigned long awakeSince = 0;                // when IRIS last woke up or was last touched
const unsigned long SLEEP_INTERVAL = 60000;  // awake this long (ms) -> falls asleep by itself
const unsigned long SLEEP_DURATION = 8000;   // sleeps this long (ms) -> wakes up by itself

float targetPupilX = 0, targetPupilY = 0;

float lastAccelX = 0, lastAccelY = 0, lastAccelZ = 0;

// MOVEMENT VARIABLES
unsigned long lastMoveChange = 0;
unsigned long currentMoveDuration = 3000;
int currentMoveType = 0;
bool isMoving = false;

// Wiggle pattern: flips rotation direction every WIGGLE_FLIP_MS
bool isWiggling = false;
int8_t wiggleDir = -1;
unsigned long nextWiggleFlip = 0;
const unsigned long WIGGLE_FLIP_MS = 350;

// ==================================================
// WEATHER ICONS
// ==================================================
const unsigned char bmp_clear[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x03, 0xc0, 0x80, 0x00, 0x0f, 0xf0, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0xff, 0xff, 0x00, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x00, 0xff, 0xff, 0x00, 0x3e, 0xff, 0xff, 0x7c, 0x3e, 0xff, 0xff, 0x7c, 0x3e, 0xff, 0xff, 0x7c, 0x00, 0xff, 0xff, 0x00, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x00, 0xff, 0xff, 0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x01, 0x0f, 0xf0, 0x80, 0x00, 0x03, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_clouds[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00, 0x1f, 0xfc, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x3f, 0xff, 0x00, 0x00, 0x7f, 0xff, 0x80, 0x00, 0xff, 0xff, 0xc0, 0x00, 0xff, 0xff, 0xe0, 0x01, 0xff, 0xff, 0xf0, 0x03, 0xff, 0xff, 0xf8, 0x07, 0xff, 0xff, 0xfc, 0x07, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xfe, 0x0f, 0xff, 0xff, 0xfe, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xfe, 0x07, 0xff, 0xff, 0xfc, 0x03, 0xff, 0xff, 0xf8, 0x00, 0xff, 0xff, 0xe0, 0x00, 0x3f, 0xff, 0x80, 0x00, 0x0f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_rain[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00, 0x1f, 0xfc, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x7f, 0xff, 0x80, 0x00, 0xff, 0xff, 0xc0, 0x01, 0xff, 0xff, 0xf0, 0x03, 0xff, 0xff, 0xf8, 0x07, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xfe, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xfe, 0x07, 0xff, 0xff, 0xfc, 0x03, 0xff, 0xff, 0xf8, 0x00, 0xff, 0xff, 0xe0, 0x00, 0x3f, 0xff, 0x80, 0x00, 0x0f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x0c, 0x00, 0x00, 0x60, 0x0c, 0x00, 0x00, 0xe0, 0x1c, 0x00, 0x00, 0xc0, 0x18, 0x00, 0x03, 0x80, 0x70, 0x00, 0x03, 0x80, 0x70, 0x00, 0x03, 0x00, 0x60, 0x00, 0x02, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_tiny_drop[] PROGMEM = { 0x10, 0x38, 0x7c, 0xfe, 0xfe, 0x7c, 0x38, 0x00 };
const unsigned char bmp_dizzy_stars[] PROGMEM = { 0x08, 0x20, 0x14, 0x50, 0x22, 0x88, 0x41, 0x04, 0x82, 0x02, 0x41, 0x04, 0x22, 0x88, 0x14, 0x50, 0x08, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_angry_mark[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x1c, 0x00, 0x3e, 0x00, 0x7f, 0x00, 0x3e, 0x00, 0x1c, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_heart[] PROGMEM = { 0x00, 0x00, 0x0c, 0x60, 0x1e, 0xf0, 0x3f, 0xf8, 0x7f, 0xfc, 0x7f, 0xfc, 0x7f, 0xfc, 0x3f, 0xf8, 0x1f, 0xf0, 0x0f, 0xe0, 0x07, 0xc0, 0x03, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_zzz[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7e, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00 };

// ==================================================
// GLOBALS
// ==================================================
int currentPage = 0;
int subPage = 0;
int tapCounter = 0;
unsigned long lastTapTime = 0;
bool lastPinState = false;
unsigned long pressStartTime = 0;
bool isLongPressHandled = false;
const unsigned long LONG_PRESS_TIME = 4000;
const unsigned long DOUBLE_TAP_DELAY = 300;

// MOODS - CHARMING added as MOOD_CHARMING (index 10)
#define MOOD_NORMAL 0
#define MOOD_HAPPY 1
#define MOOD_SURPRISED 2
#define MOOD_SLEEPY 3
#define MOOD_ANGRY 4
#define MOOD_SAD 5
#define MOOD_EXCITED 6
#define MOOD_LOVE 7
#define MOOD_SUSPICIOUS 8
#define MOOD_DIZZY 9
#define MOOD_CHARMING 10   // NEW! Charming water eyes mood

const char* const MOOD_NAMES[] = {
  "NORMAL", "HAPPY", "SURPRISED", "SLEEPY", "ANGRY", "SAD",
  "EXCITED", "LOVE", "SUSPICIOUS", "DIZZY", "CHARMING"
};

int currentMood = MOOD_HAPPY;
// weatherMood is the "base" mood IRIS returns to after a reaction
// (scared, angry, charming, waking up...). It follows the weather
// unless the user picked a mood with a double tap.
int weatherMood = MOOD_HAPPY;
int autoWeatherMood = MOOD_HAPPY;  // mood derived from the latest weather
bool userMoodLocked = false;       // true after the user picks a mood

// Charming face from a single tap lasts CHARMING_DURATION, then returns
// to the base mood. 0 = no timer (charming picked as a mood stays).
unsigned long charmingUntil = 0;
const unsigned long CHARMING_DURATION = 5000;

float temperature = 0.0;
float feelsLike = 0.0;
int humidity = 0;
String weatherMain = "Clear";
String weatherDesc = "Sunny";
unsigned long lastWeatherUpdate = 0;

// ==================================================
// EYE PHYSICS ENGINE
// ==================================================
struct Eye {
  float x, y;
  float w, h;
  float targetX, targetY, targetW, targetH;
  float pupilX, pupilY;
  float targetPupilX, targetPupilY;
  float velX, velY, velW, velH;
  float pVelX, pVelY;
  float k = 0.15;    // size spring (blink, mood shapes)
  float d = 0.65;
  float kp = 0.3;    // position spring (eyes sliding with a tilt)
  float dp = 0.5;
  float pk = 0.3;    // pupil spring
  float pd = 0.5;
  bool blinking;
  unsigned long lastBlink;
  unsigned long nextBlinkTime;

  void init(float _x, float _y, float _w, float _h) {
    x = targetX = _x;
    y = targetY = _y;
    w = targetW = _w;
    h = targetH = _h;
    pupilX = targetPupilX = 0;
    pupilY = targetPupilY = 0;
    nextBlinkTime = millis() + random(1000, 4000);
  }

  void update() {
    float ax = (targetX - x) * kp;
    float ay = (targetY - y) * kp;
    float aw = (targetW - w) * k;
    float ah = (targetH - h) * k;
    velX = (velX + ax) * dp;
    velY = (velY + ay) * dp;
    velW = (velW + aw) * d;
    velH = (velH + ah) * d;
    x += velX;
    y += velY;
    w += velW;
    h += velH;
    
    float pax = (targetPupilX - pupilX) * pk;
    float pay = (targetPupilY - pupilY) * pk;
    pVelX = (pVelX + pax) * pd;
    pVelY = (pVelY + pay) * pd;
    pupilX += pVelX;
    pupilY += pVelY;
  }
};

Eye leftEye, rightEye;
// The eye springs are stepped on a fixed clock so they move at the same speed
// whether the screen refreshes fast or slowly (e.g. I2C at 100 kHz).
const unsigned long EYE_STEP_MS = 25;
unsigned long eyePhysicsTime = 0;
float breathVal = 0;
int waterDropOffset = 0;

// ==================================================
// MOTOR CONTROL - FOUR L298N CHANNELS
// PCB: ENA/ENB are tied HIGH, so PWM is applied to IN1/IN2.
// With EN HIGH, IN1=IN2=LOW is the L298N brake/stop state,
// not a true coast (high-impedance) state.
// ==================================================
// Soft-start: when a wheel starts or reverses, IRIS first brakes it briefly
// and then ramps the PWM up in steps instead of jumping straight to full duty.
// This cuts the current spikes that can brown out the XIAO or trip the
// battery protection (DW01A) on the charger board.
// v2.1-softstart: on the floor a reversing/turning 4WD pulls so much current
// that the boost rail sagged and the XIAO reset, so the ramp is longer and the
// wheels get more time to stop before they are driven the other way.
#define MOTOR_RAMP_STEPS        10  // PWM steps from start duty to motorSpeed
#define MOTOR_RAMP_STEP_MS      25  // 10 steps x 25 ms ~= 250 ms ramp
#define MOTOR_REVERSE_BRAKE_MS  200 // brake this long before driving again (was 40)

// Turning: spinning in place makes a 4WD robot drag all four tyres sideways,
// which judders on smooth floors. IRIS turns in an arc instead: the outer
// wheels drive hard and the inner wheels keep rolling forward slowly.
#define TURN_IN_PLACE false          // true = old spin-in-place turns
const int TURN_OUTER_DUTY   = 255;   // outer wheels while turning (0-255)
const int ROTATE_INNER_DUTY = 140;   // inner wheels for ROTATE: tight arc (unused: ROTATE spins)
const int CIRCLE_INNER_DUTY = 190;   // inner wheels for CIRCLE: wide arc
// If the inner wheels stop and judder: raise the INNER values.
// If a turn is too wide: lower them (but keep above ~120 or they stall).

struct MotorChannel {
  uint8_t in1;
  uint8_t in2;
  bool inverted;
  int8_t direction;         // requested: +1 forward, -1 reverse, 0 brake/stop
  int8_t appliedDirection;  // what the IN pins are doing right now
  int appliedDuty;          // PWM currently on the active IN pin
  int targetDuty;           // PWM this wheel should ramp to (set by driveAll/driveSides)
};

MotorChannel motorChannels[4] = {
  { LEFT_FRONT_IN1,  LEFT_FRONT_IN2,  LEFT_FRONT_INVERTED,  0, 0, 0 },
  { LEFT_BACK_IN1,   LEFT_BACK_IN2,   LEFT_BACK_INVERTED,   0, 0, 0 },
  { RIGHT_FRONT_IN1, RIGHT_FRONT_IN2, RIGHT_FRONT_INVERTED, 0, 0, 0 },
  { RIGHT_BACK_IN1,  RIGHT_BACK_IN2,  RIGHT_BACK_INVERTED,  0, 0, 0 }
};

// Writes one wheel's IN pins. The opposite input is turned OFF before
// the selected input is driven (break-before-make).
bool updateEdgeAngles();  // defined further down (MPU6050 FUNCTIONS)

// turnfix2: wait while keeping the MPU6050 and the tilt filter up to date, so
// a motor brake/ramp no longer leaves a gap in the motion data.
void motorDelay(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    if (isCalibrated) {
      mpu6050.update();
      updateEdgeAngles();
    }
    delay(5);
  }
}

void writeMotorPins(MotorChannel &motor, int8_t direction, int duty) {
  int8_t outputDirection = motor.inverted ? -direction : direction;

  if (outputDirection > 0) {
    analogWrite(motor.in2, 0);
    analogWrite(motor.in1, duty);
  } else if (outputDirection < 0) {
    analogWrite(motor.in1, 0);
    analogWrite(motor.in2, duty);
  } else {
    analogWrite(motor.in1, 0);
    analogWrite(motor.in2, 0);
  }
  motor.appliedDirection = direction;
  motor.appliedDuty = (direction == 0) ? 0 : duty;
}

// Moves every wheel from what it is doing now to its requested direction.
// Blocks for up to ~130 ms (brake + ramp) only when a wheel starts or reverses.
void applyMotors() {
  // 1) Brake every wheel that must stop or change direction.
  bool braked = false;
  for (uint8_t i = 0; i < 4; i++) {
    MotorChannel &m = motorChannels[i];
    if (m.appliedDirection != 0 && m.appliedDirection != m.direction) {
      writeMotorPins(m, 0, 0);
      braked = true;
    }
  }
  if (braked) {
    lastMotorJolt = millis();
    lastBrakeTime = millis();
  }

  // 2) Anything left to drive?
  bool needsDrive = false;
  for (uint8_t i = 0; i < 4; i++) {
    MotorChannel &m = motorChannels[i];
    if (m.direction != 0 && (m.appliedDirection != m.direction || m.appliedDuty != constrain(m.targetDuty, 0, 255))) {
      needsDrive = true;
    }
  }
  if (!needsDrive) return;

  // Let braked wheels slow down before they are driven again. This also
  // covers stopAllMotors() followed straight away by a new move (the old
  // code skipped the brake time in that case).
  unsigned long sinceBrake = millis() - lastBrakeTime;
  if (lastBrakeTime != 0 && sinceBrake < MOTOR_REVERSE_BRAKE_MS) {
    motorDelay(MOTOR_REVERSE_BRAKE_MS - sinceBrake);
  }

  // 3) Ramp all running wheels together from their present duty to the target.
  int startDuty[4];
  for (uint8_t i = 0; i < 4; i++) {
    MotorChannel &m = motorChannels[i];
    startDuty[i] = (m.appliedDirection == m.direction) ? m.appliedDuty : 0;
  }
  for (int step = 1; step <= MOTOR_RAMP_STEPS; step++) {
    for (uint8_t i = 0; i < 4; i++) {
      MotorChannel &m = motorChannels[i];
      if (m.direction == 0) continue;
      int target = constrain(m.targetDuty, 0, 255);
      int duty = startDuty[i] + (target - startDuty[i]) * step / MOTOR_RAMP_STEPS;
      writeMotorPins(m, m.direction, duty);
    }
    if (step < MOTOR_RAMP_STEPS) motorDelay(MOTOR_RAMP_STEP_MS);
  }
  lastMotorJolt = millis();
}

// Sets all four wheels at once: +1 forward, -1 reverse, 0 brake.
void driveAll(int8_t leftFront, int8_t leftBack, int8_t rightFront, int8_t rightBack) {
  // Parked: the wheels never turn (every reaction still shows its face)
  if (!wanderEnabled) leftFront = leftBack = rightFront = rightBack = 0;
  motorChannels[0].direction = leftFront;
  motorChannels[1].direction = leftBack;
  motorChannels[2].direction = rightFront;
  motorChannels[3].direction = rightBack;
  for (uint8_t i = 0; i < 4; i++) motorChannels[i].targetDuty = motorSpeed;
  applyMotors();
}

// Left pair and right pair with their own direction and speed (for arc turns).
void driveSides(int8_t leftDir, int leftDuty, int8_t rightDir, int rightDuty) {
  if (!wanderEnabled) leftDir = rightDir = 0;  // parked: the wheels never turn
  motorChannels[0].direction = leftDir;
  motorChannels[1].direction = leftDir;
  motorChannels[2].direction = rightDir;
  motorChannels[3].direction = rightDir;
  motorChannels[0].targetDuty = leftDuty;
  motorChannels[1].targetDuty = leftDuty;
  motorChannels[2].targetDuty = rightDuty;
  motorChannels[3].targetDuty = rightDuty;
  applyMotors();
}

// Arc turn to the left (-1) or right (+1); inner wheels roll slowly forward
void arcTurn(int8_t dir, int innerDuty) {
  if (dir < 0) driveSides(1, innerDuty, 1, TURN_OUTER_DUTY);
  else         driveSides(1, TURN_OUTER_DUTY, 1, innerDuty);
}

// Spin on the spot to the left (-1) or right (+1)
void spinInPlace(int8_t dir) {
  if (dir < 0) driveAll(-1, -1, 1, 1);
  else         driveAll(1, 1, -1, -1);
}

void initMotorPwm() {
  const int pwmPins[] = {
    LEFT_FRONT_IN1, LEFT_FRONT_IN2,
    LEFT_BACK_IN1, LEFT_BACK_IN2,
    RIGHT_FRONT_IN1, RIGHT_FRONT_IN2,
    RIGHT_BACK_IN1, RIGHT_BACK_IN2
  };

  // XIAO ESP32-S3 supports PWM on these pins. All eight L298N inputs
  // use the same 20 kHz / 8-bit PWM configuration.
  for (int pin : pwmPins) {
    pinMode(pin, OUTPUT);
    analogWriteFrequency(pin, MOTOR_PWM_FREQ);
    analogWriteResolution(pin, MOTOR_PWM_BITS);
    analogWrite(pin, 0);
  }

  for (uint8_t i = 0; i < 4; i++) {
    motorChannels[i].direction = 0;
    motorChannels[i].appliedDirection = 0;
    motorChannels[i].appliedDuty = 0;
  }
}

// Changes PWM, including while the motors are already moving (ramped).
// Range: 0 (no drive) to 255 (full duty cycle).
void setMotorSpeed(int speed) {
  motorSpeed = constrain(speed, 0, 255);
  for (uint8_t i = 0; i < 4; i++) motorChannels[i].targetDuty = motorSpeed;
  applyMotors();
}

// Bookkeeping shared by every movement pattern.
void beginPattern(const char* label) {
  if (!wanderEnabled) {  // parked: nothing actually moves
    isWiggling = false;
    isMoving = false;
    return;
  }
  isWiggling = false;
  isMoving = true;
  lastMoveChange = millis();
  currentMoveDuration = 3000;
  Serial.println(label);
}

// Movement 1: Forward - ALL 4 MOTORS
void moveForward() {
  driveAll(1, 1, 1, 1);
  beginPattern("🚶 FORWARD (3 sec)");
}

// Movement 2: Backward - ALL 4 MOTORS
void moveBackward() {
  driveAll(-1, -1, -1, -1);
  beginPattern("🔙 BACKWARD (3 sec)");
}

// Movement 3: Rotate Left - ALL 4 MOTORS
// turnfix: a 4WD arc turn wastes the inner wheels' push (they drive forward
// against the turn), so on most floors it barely turned. Spinning on the spot
// uses all four wheels to turn IRIS for about the same battery current.
void rotateLeft() {
  spinInPlace(-1);
  beginPattern("⬅️ ROTATE LEFT (3 sec)");
}

// Movement 4: Rotate Right - ALL 4 MOTORS
void rotateRight() {
  spinInPlace(1);
  beginPattern("➡️ ROTATE RIGHT (3 sec)");
}

// Movement 5: Circle Left - wide arc (old: brake left pair, drive right pair)
void circleLeft() {
  if (TURN_IN_PLACE) driveAll(0, 0, 1, 1); else arcTurn(-1, CIRCLE_INNER_DUTY);
  beginPattern("🔘 CIRCLE LEFT (3 sec)");
}

// Movement 6: Circle Right - wide arc (old: drive left pair, brake right pair)
void circleRight() {
  if (TURN_IN_PLACE) driveAll(1, 1, 0, 0); else arcTurn(1, CIRCLE_INNER_DUTY);
  beginPattern("🔘 CIRCLE RIGHT (3 sec)");
}

// Movement 7: Wiggle - rotates left/right back and forth for 3 s.
// updateWiggle() flips the direction every WIGGLE_FLIP_MS.
void wiggle() {
  wiggleDir = -1;
  if (TURN_IN_PLACE) spinInPlace(wiggleDir); else arcTurn(wiggleDir, ROTATE_INNER_DUTY);
  beginPattern("🐛 WIGGLE (3 sec)");
  isWiggling = true;
  nextWiggleFlip = millis() + WIGGLE_FLIP_MS;
}

void updateWiggle() {
  if (!isWiggling || !isMoving) return;
  if ((long)(millis() - nextWiggleFlip) >= 0) {
    wiggleDir = -wiggleDir;
    if (TURN_IN_PLACE) spinInPlace(wiggleDir); else arcTurn(wiggleDir, ROTATE_INNER_DUTY);
    nextWiggleFlip = millis() + WIGGLE_FLIP_MS;
  }
}

// A conventional fixed-wheel 4WD chassis cannot strafe sideways.
// The old diagonal-opposed "crabWalk" command was removed from the
// automatic pattern list because it makes wheels on each side fight/scrub.

void stopAllMotors() {
  bool wasMoving = isMoving;
  isWiggling = false;
  driveAll(0, 0, 0, 0);
  isMoving = false;
  if (wasMoving) Serial.println("🛑 BRAKE / STOP");
}

// Seven valid patterns for a conventional fixed-wheel 4WD chassis.
typedef void (*MoveFunction)();
// WIGGLE was taken out of the random moves (it made IRIS jerk); wiggle() is kept but unused
MoveFunction movePatterns[] = { moveForward, moveBackward, rotateLeft, rotateRight, circleLeft, circleRight };
const int NUM_PATTERNS = sizeof(movePatterns) / sizeof(movePatterns[0]);

void randomMove() {
  if (!wanderEnabled) {
    stopAllMotors();
    return;
  }
  int moveType = random(NUM_PATTERNS);
  movePatterns[moveType]();
}

void exploreBehavior() {
  updateWiggle();
  if (!wanderEnabled) return;  // parked

  if (!isMoving && !isAngry && !isScared && !isShaking && !isSleeping && currentPage == 0) {
    randomMove();
    return;
  }
  
  if (isMoving && (millis() - lastMoveChange >= currentMoveDuration) && !isAngry && !isScared && !isShaking && !isSleeping) {
    randomMove();
  }
}

// ==================================================
// SLEEP / WAKE HELPERS
// ==================================================
void goToSleep() {
  isSleeping = true;
  sleepStartTime = millis();
  currentMood = MOOD_SLEEPY;
  stopAllMotors();
  Serial.println("💤 Sleeping...");
}

// Clears the sleep state and restarts the awake timer.
// Callers decide what mood/movement comes next.
void wakeUp() {
  if (isSleeping) Serial.println("✨ Waking up!");
  isSleeping = false;
  awakeSince = millis();
}

// ==================================================
// MPU6050 FUNCTIONS
// ==================================================
void calibrateMPU6050() {
  display.clearDisplay();
  display.setFont(NULL);
  display.setCursor(20, 20);
  display.print("Calibrating...");
  display.setCursor(10, 35);
  display.print("Keep device STILL");
  display.display();
  
  // 1) Gyro bias: average the gyro while IRIS sits still and cancel it,
  //    otherwise the tilt angles drift by several degrees.
  float gx = 0, gy = 0, gz = 0;
  for (int i = 0; i < CALIBRATION_SAMPLES; i++) {
    mpu6050.update();
    gx += mpu6050.getGyroX();
    gy += mpu6050.getGyroY();
    gz += mpu6050.getGyroZ();
    delay(5);
  }
  mpu6050.setGyroOffsets(gx / CALIBRATION_SAMPLES, gy / CALIBRATION_SAMPLES, gz / CALIBRATION_SAMPLES);

  // 2) Let the angle filter settle, then take the resting angles as "level"
  for (int i = 0; i < CALIBRATION_SAMPLES; i++) {
    mpu6050.update();
    delay(10);
  }

  float sumX = 0, sumY = 0, sumZ = 0;
  float sumAccX = 0, sumAccY = 0;
  for(int i = 0; i < CALIBRATION_SAMPLES; i++) {
    mpu6050.update();
    sumX += mpu6050.getAngleX();
    sumY += mpu6050.getAngleY();
    sumZ += mpu6050.getAngleZ();
    sumAccX += mpu6050.getAccAngleX();
    sumAccY += mpu6050.getAccAngleY();
    delay(10);
  }
  
  calibAngleX = sumX / CALIBRATION_SAMPLES;
  calibAngleY = sumY / CALIBRATION_SAMPLES;
  calibAngleZ = sumZ / CALIBRATION_SAMPLES;
  calibAccAngleX = sumAccX / CALIBRATION_SAMPLES;
  calibAccAngleY = sumAccY / CALIBRATION_SAMPLES;
  lookRoll = lookPitch = 0;
  lastLookUpdate = millis();
  isCalibrated = true;
  
  display.clearDisplay();
  display.setCursor(25, 30);
  display.print("Calibrated!");
  display.display();
  delay(1000);
}

// Fast tilt for the eyes: a time-based complementary filter.
// The gyro makes it quick, and the accelerometer pulls it back to the true
// angle within ~LOOK_TAU_S however slowly the loop runs, so the eyes never
// stay stuck off-centre after IRIS is put down level.
// turnfix2: tilt for table-edge / pick-up detection (currentRoll/currentPitch).
// MPU6050_tockn's getAngleX() multiplies ONE gyro reading by the whole time
// since its last update(), so after any pause (motor brake/ramp, WiFi, boot)
// a bit of wheel judder became a big fake tilt and IRIS turned scared or
// dizzy by itself. This filter just holds the last angle across a pause.
const float EDGE_TAU_S = 1.0f;       // about the same smoothing as MPU6050_tockn
unsigned long lastEdgeUpdate = 0;
// Returns true if there was a long pause since the last call.
bool updateEdgeAngles() {
  unsigned long now = millis();
  float dt = (now - lastEdgeUpdate) * 0.001f;
  bool first = (lastEdgeUpdate == 0);
  lastEdgeUpdate = now;
  float accRoll = mpu6050.getAccAngleX() - calibAccAngleX;
  float accPitch = mpu6050.getAccAngleY() - calibAccAngleY;
  if (first) {
    currentRoll = accRoll;
    currentPitch = accPitch;
    return true;
  }
  if (dt > 0.1f) return true;  // long pause: keep the last angle, skip this sample
  float a = EDGE_TAU_S / (EDGE_TAU_S + dt);
  currentRoll = a * (currentRoll + mpu6050.getGyroX() * dt) + (1 - a) * accRoll;
  currentPitch = a * (currentPitch + mpu6050.getGyroY() * dt) + (1 - a) * accPitch;
  return false;
}

void updateLookAngles() {
  unsigned long now = millis();
  float dt = (now - lastLookUpdate) * 0.001f;
  lastLookUpdate = now;
  float accRoll = mpu6050.getAccAngleX() - calibAccAngleX;
  float accPitch = mpu6050.getAccAngleY() - calibAccAngleY;
  if (dt <= 0 || dt > 0.25f) {  // first call or after a long pause: trust the accelerometer
    lookRoll = accRoll;
    lookPitch = accPitch;
    return;
  }
  float tau = isMoving ? LOOK_TAU_MOVING_S : LOOK_TAU_S;
  float a = tau / (tau + dt);
  lookRoll = a * (lookRoll + mpu6050.getGyroX() * dt) + (1 - a) * accRoll;
  lookPitch = a * (lookPitch + mpu6050.getGyroY() * dt) + (1 - a) * accPitch;
}

// Small tilts count as level, so the eyes rest exactly in the middle
float deadband(float deg) {
  if (deg > LOOK_DEADBAND_DEG) return deg - LOOK_DEADBAND_DEG;
  if (deg < -LOOK_DEADBAND_DEG) return deg + LOOK_DEADBAND_DEG;
  return 0;
}

void updateMotion() {
  if (!isCalibrated) return;
  
  mpu6050.update();
  
  bool longPause = updateEdgeAngles();  // turnfix2 (was mpu6050.getAngleX/Y)
  updateLookAngles();

#if MOTION_DEBUG
  static unsigned long lastMotionPrint = 0;
  static int motionFrames = 0;
  motionFrames++;
  if (millis() - lastMotionPrint > 250) {
    float fps = motionFrames * 1000.0f / (millis() - lastMotionPrint);
    motionFrames = 0;
    lastMotionPrint = millis();
    Serial.printf("fps=%.0f roll=%.1f pitch=%.1f look=%.1f/%.1f pupil=%.1f/%.1f shake=%.1f %s%s%s%s\n",
                  (double)fps, (double)currentRoll, (double)currentPitch,
                  (double)lookRoll, (double)lookPitch,
                  (double)leftEye.pupilX, (double)leftEye.pupilY, (double)shakeIntensity,
                  isShaking ? "DIZZY " : "", isAngry ? "ANGRY " : "",
                  isScared ? "SCARED " : "", isSleeping ? "SLEEP" : "");
  }
#endif
  
  float accelX = mpu6050.getAccX();
  float accelY = mpu6050.getAccY();
  float accelZ = mpu6050.getAccZ();
  
  float deltaX = fabs(accelX - lastAccelX);
  float deltaY = fabs(accelY - lastAccelY);
  float deltaZ = fabs(accelZ - lastAccelZ);
  
  float instantShake = (deltaX + deltaY + deltaZ) * 12;
  // turnfix2: an accel jump across a pause (WiFi, boot) is not a shake
  if (longPause) instantShake = 0;
  // The wheels starting, stopping or reversing jolt IRIS: that is not shaking
  if (millis() - lastMotorJolt < SHAKE_IGNORE_AFTER_MOTOR_MS) instantShake = 0;
  shakeAccumulator = shakeAccumulator * 0.7 + instantShake * 0.3;
  shakeIntensity = shakeAccumulator;
  bool wheelsTurning = false;
  for (uint8_t i = 0; i < 4; i++) {
    if (motorChannels[i].appliedDirection != 0) wheelsTurning = true;
  }
  // turnfix: picked up / tilted (or already scared) means the wheels are off
  // the floor, so floor judder can't be the cause: use the normal threshold.
  bool liftedUp = fabs(currentRoll) > tiltThreshold || fabs(currentPitch) > tiltThreshold;
  float shakeLimit = (wheelsTurning && !liftedUp && !isScared) ? SHAKE_THRESHOLD_DRIVING
                                                               : SHAKE_THRESHOLD;
  
  // SHAKE DETECTION
  // turnfix: shaking beats scared. Picking IRIS up tilts it, which used to
  // start SCARED and block DIZZY for as long as it was being shaken.
  if (shakeIntensity > shakeLimit && !isShaking && !isAngry && currentPage == 0) {
    isScared = false;   // a shake cancels SCARED
    wasAtEdge = true;   // no new SCARED until IRIS is put down level again
    wakeUp();  // shaking wakes a sleeping IRIS
    isShaking = true;
    shakeStartTime = millis();
    shakeEndTime = millis() + SHAKE_DURATION;
    currentMood = MOOD_DIZZY;
    stopAllMotors();
    Serial.print("🌀 DIZZY! Shake: ");
    Serial.println(shakeIntensity);
  }
  
  // DIZZY -> ANGRY
  if (isShaking && millis() >= shakeEndTime) {
    isShaking = false;
    isAngry = true;
    angryEndTime = millis() + ANGRY_DURATION;
    currentMood = MOOD_ANGRY;
    moveBackward();
    Serial.println("😠 ANGRY!");
  }
  
  // ANGRY ends
  if (isAngry && millis() >= angryEndTime) {
    isAngry = false;
    currentMood = weatherMood;
    stopAllMotors();
    Serial.println("😊 Calm down");
  }
  
  // Edge detection (scared)
  if (!isShaking && !isAngry && !isScared && currentPage == 0) {
    float tiltX = fabs(currentRoll);
    float tiltY = fabs(currentPitch);
    // Parked IRIS can't drive off the table, so by default tilting it in your
    // hand doesn't startle it (the eyes just follow the tilt).
    float edgeLimit = wanderEnabled ? tiltThreshold : PARKED_TILT_THRESHOLD;
    bool canScare = wanderEnabled || PARKED_TILT_SCARE;
    
    if (canScare && (tiltX > edgeLimit || tiltY > edgeLimit) && !wasAtEdge) {
      wasAtEdge = true;
      wakeUp();  // being tilted/picked up wakes a sleeping IRIS
      isScared = true;
      scaredEndTime = millis() + SCARED_DURATION;
      currentMood = MOOD_SURPRISED;
      stopAllMotors();
      moveBackward();
      Serial.println("😨 SCARED! Edge!");
    } else if (tiltX < edgeLimit && tiltY < edgeLimit) {
      wasAtEdge = false;
    }
    // Parked: being picked up / tilted still wakes a sleeping IRIS
    if (!canScare && isSleeping && (tiltX > tiltThreshold || tiltY > tiltThreshold)) wakeUp();
  }
  
  // Scared recovery
  if (isScared && millis() >= scaredEndTime) {
    isScared = false;
    currentMood = weatherMood;
    stopAllMotors();
    if (wanderEnabled) {  // parked: nothing to drive, so don't block the loop
      motorDelay(300);
      int turn = random(2);
      spinInPlace(turn == 0 ? -1 : 1);  // on the spot: never arc back toward the edge
      motorDelay(500);
      stopAllMotors();
      randomMove();
    }
  }
  
  // Eye tracking
  if (!isShaking && !isAngry && !isSleeping && currentPage == 0 && currentMood != MOOD_CHARMING) {
    float lookX = deadband(TILT_SWAP_XY ? lookPitch : lookRoll);
    float lookY = deadband(TILT_SWAP_XY ? lookRoll : lookPitch);
    if (TILT_INVERT_X) lookX = -lookX;
    if (TILT_INVERT_Y) lookY = -lookY;
    
    targetPupilX = constrain(lookX * PUPIL_PX_PER_DEG, -12, 12);
    targetPupilY = constrain(lookY * PUPIL_PX_PER_DEG, -10, 10);
    
    // (no extra smoothing here: the eye springs already make it smooth)
    leftEye.targetPupilX = targetPupilX;
    leftEye.targetPupilY = targetPupilY;
    rightEye.targetPupilX = targetPupilX;
    rightEye.targetPupilY = targetPupilY;
    
    float shiftX = constrain(lookX * EYE_PX_PER_DEG, -EYE_SHIFT_MAX_X, EYE_SHIFT_MAX_X);
    float shiftY = constrain(lookY * EYE_PX_PER_DEG, -EYE_SHIFT_MAX_Y, EYE_SHIFT_MAX_Y);
    leftEye.targetX = 28 + shiftX;
    leftEye.targetY = 14 + shiftY;
    rightEye.targetX = 80 + shiftX;
    rightEye.targetY = 14 + shiftY;
  } else {
    // Not following the tilt right now (dizzy, angry, asleep...):
    // go back to the middle instead of freezing wherever the eyes were.
    leftEye.targetPupilX = leftEye.targetPupilY = 0;
    rightEye.targetPupilX = rightEye.targetPupilY = 0;
    leftEye.targetX = 28;  leftEye.targetY = 14;
    rightEye.targetX = 80; rightEye.targetY = 14;
  }
  
  lastAccelX = accelX;
  lastAccelY = accelY;
  lastAccelZ = accelZ;
}

// ==================================================
// SLEEP MODE
// ==================================================
void handleSleepMode() {
  // Fall asleep after SLEEP_INTERVAL awake on the face page,
  // even while exploring (the old check needed the motors to be idle,
  // which never happened because exploreBehavior() keeps moving).
  if (!isSleeping && !isScared && !isShaking && !isAngry && currentPage == 0) {
    if (millis() - awakeSince > SLEEP_INTERVAL) {
      goToSleep();
    }
  }

  // Wake up by itself after SLEEP_DURATION.
  if (isSleeping && (millis() - sleepStartTime > SLEEP_DURATION)) {
    wakeUp();
    currentMood = weatherMood;
    randomMove();
  }
}

// ==================================================
// WEATHER FUNCTIONS
// ==================================================
const unsigned char* getBigIcon(String w) {
  if (w == "Clear") return bmp_clear;
  if (w == "Clouds") return bmp_clouds;
  if (w == "Rain" || w == "Drizzle") return bmp_rain;
  return bmp_clouds;
}

void updateWeatherMood() {
  if (weatherMain == "Clear") autoWeatherMood = MOOD_HAPPY;
  else if (weatherMain == "Rain" || weatherMain == "Drizzle") autoWeatherMood = MOOD_SAD;
  else if (weatherMain == "Thunderstorm") autoWeatherMood = MOOD_SURPRISED;
  else if (weatherMain == "Clouds") autoWeatherMood = MOOD_NORMAL;
  else if (temperature > 35) autoWeatherMood = MOOD_ANGRY;
  else if (temperature < 10) autoWeatherMood = MOOD_SLEEPY;
  else autoWeatherMood = MOOD_NORMAL;

  // A mood the user picked with a double tap wins over the weather.
  if (userMoodLocked) return;
  weatherMood = autoWeatherMood;

  if (!isShaking && !isAngry && !isScared && !isSleeping && currentMood != MOOD_CHARMING) {
    currentMood = weatherMood;
  }
}

void getWeatherAndForecast() {
  if (WiFi.status() != WL_CONNECTED) return;
  
  HTTPClient http;
  String url = "http://api.openweathermap.org/data/2.5/weather?q=" + String(CITY) + "," + String(COUNTRY_CODE) + "&appid=" + String(OPENWEATHER_API_KEY) + "&units=metric";
  http.begin(url);
  // Don't let a slow network freeze IRIS for long
  http.setConnectTimeout(3000);
  http.setTimeout(3000);
  int httpCode = http.GET();
  if (httpCode == 200) {
    String payload = http.getString();
    JSONVar myObject = JSON.parse(payload);
    if (JSON.typeof(myObject) != "undefined") {
      temperature = double(myObject["main"]["temp"]);
      feelsLike = double(myObject["main"]["feels_like"]);
      humidity = int(myObject["main"]["humidity"]);
      weatherMain = (const char*)myObject["weather"][0]["main"];
      weatherDesc = (const char*)myObject["weather"][0]["description"];
      if (weatherDesc.length() > 0) weatherDesc[0] = toupper(weatherDesc[0]);
      updateWeatherMood();
    }
  }
  http.end();
}

// ==================================================
// CHARMING WATER EYES DRAW FUNCTION
// ==================================================
void drawCharmingEye(Eye& e, bool isLeft) {
  int ix = (int)e.x;
  int iy = (int)e.y;
  int iw = (int)e.w;
  int ih = (int)e.h;
  
  // Bright sparkling white eyes
  display.fillRoundRect(ix, iy, iw, ih, 8, SH110X_WHITE);
  display.drawRoundRect(ix, iy, iw, ih, 8, SH110X_BLACK);
  
  // Large dilated pupils (charming look)
  int cx = ix + iw/2;
  int cy = iy + ih/2;
  int pupilSize = iw / 1.6;
  
  int px = cx + (int)e.pupilX - pupilSize/2;
  int py = cy + (int)e.pupilY - pupilSize/2;
  
  px = constrain(px, ix + 2, ix + iw - pupilSize - 2);
  py = constrain(py, iy + 2, iy + ih - pupilSize - 2);
  
  display.fillRoundRect(px, py, pupilSize, pupilSize, 4, SH110X_BLACK);
  
  // Double catchlights (sparkle)
  display.fillCircle(px + pupilSize - 4, py + 4, 3, SH110X_WHITE);
  display.fillCircle(px + pupilSize - 8, py + 8, 2, SH110X_WHITE);
  display.fillCircle(px + 4, py + 4, 2, SH110X_WHITE);
  
  // Happy arch
  display.fillRect(ix, iy + ih - 12, iw, 14, SH110X_BLACK);
  
  // Animated water drops (tears of joy)
  waterDropOffset = (millis() / 150) % 20;
  
  if (isLeft) {
    display.fillCircle(ix - 4 - (waterDropOffset / 8), iy + ih/2 + sin(millis()/200.0)*2, 2, SH110X_WHITE);
    display.fillCircle(ix - 2 - (waterDropOffset / 5), iy + ih/2 + 4, 1, SH110X_WHITE);
  } else {
    display.fillCircle(ix + iw + 4 + (waterDropOffset / 8), iy + ih/2 + sin(millis()/200.0)*2, 2, SH110X_WHITE);
    display.fillCircle(ix + iw + 2 + (waterDropOffset / 5), iy + ih/2 + 4, 1, SH110X_WHITE);
  }
  
  // Sparkle stars
  unsigned long now = millis();
  int sparkle = (now / 100) % 4;
  if (sparkle == 0 && isLeft) {
    display.fillCircle(ix + 4, iy - 3, 1, SH110X_WHITE);
    display.fillCircle(ix + iw - 4, iy - 3, 1, SH110X_WHITE);
  }
}

void drawCharmingMouth() {
  int mx = 64;
  int my = 54;
  
  // Big happy smile
  for(int i = -10; i <= 10; i++) {
    int y = my - (i*i / 14) - 2;
    if(y < my + 2) display.drawPixel(mx + i, y, SH110X_WHITE);
  }
  
  // Blush cheeks
  display.fillCircle(mx - 15, my + 2, 3, SH110X_WHITE);
  display.fillCircle(mx + 15, my + 2, 3, SH110X_WHITE);
  
  // Mouth sparkle
  unsigned long now = millis();
  if ((now / 200) % 2 == 0) {
    display.fillCircle(mx - 5, my - 4, 1, SH110X_WHITE);
    display.fillCircle(mx + 5, my - 4, 1, SH110X_WHITE);
  }
}

// ==================================================
// TOUCH HANDLER
// ==================================================
// Charming face for CHARMING_DURATION, then back to the base mood.
void startCharming() {
  currentMood = MOOD_CHARMING;
  charmingUntil = millis() + CHARMING_DURATION;
  if (charmingUntil == 0) charmingUntil = 1;  // 0 means "no timer"
  Serial.println("💧 CHARMING MODE - Water eyes!");
}

void updateCharming() {
  if (currentMood != MOOD_CHARMING) {
    charmingUntil = 0;  // something else (scared, shake, sleep...) took over
    return;
  }
  if (charmingUntil != 0 && (long)(millis() - charmingUntil) >= 0) {
    charmingUntil = 0;
    currentMood = weatherMood;
  }
}

// Quick left-right shimmy when IRIS is touched (~1 s).
void happyWiggle() {
  if (!wanderEnabled) return;  // parked: face only, no wiggle
  for (int i = 0; i < 2; i++) {
    driveAll(-1, -1, 1, 1);
    motorDelay(150);
    driveAll(1, 1, -1, -1);
    motorDelay(150);
  }
  stopAllMotors();
}

void showToast(const char* text, unsigned long ms) {
  toastText = text;
  toastUntil = millis() + ms;
}

// Triple tap: wandering ON <-> OFF (parked)
void toggleWander() {
  wanderEnabled = !wanderEnabled;
  awakeSince = millis();
  if (wanderEnabled) {
    Serial.println("🚗 Wander ON");
    showToast("WANDER ON", 1500);
    randomMove();
  } else {
    stopAllMotors();
    Serial.println("🅿️ Wander OFF (parked)");
    showToast("PARKED", 1500);
  }
}

// Double tap: AUTO (weather) -> NORMAL -> HAPPY -> ... -> CHARMING -> AUTO
void nextMood() {
  if (!userMoodLocked) {
    userMoodLocked = true;
    weatherMood = MOOD_NORMAL;
  } else if (weatherMood >= MOOD_CHARMING) {
    userMoodLocked = false;
    weatherMood = autoWeatherMood;
  } else {
    weatherMood++;
  }
  charmingUntil = 0;
  currentMood = weatherMood;

  Serial.print("Mood: ");
  if (!userMoodLocked) Serial.print("AUTO (weather) -> ");
  Serial.println(MOOD_NAMES[currentMood]);
}

// Touch controls (face page):
//   single tap   -> charming face + happy wiggle
//   double tap   -> next mood
//   triple tap   -> wandering ON/OFF (parked)
//   hold 4 s     -> next page (any page)
//   touch asleep -> wake up with a charming face
void handleTouch() {
  bool currentPinState = digitalRead(TOUCH_PIN);
  unsigned long now = millis();

  if (currentPinState && !lastPinState) {
    // Finger down
    pressStartTime = now;
    isLongPressHandled = false;
    awakeSince = now;  // playing with IRIS keeps it awake longer
    if (isSleeping) {
      wakeUp();
      startCharming();  // Wake up with charming face!
      randomMove();
      isLongPressHandled = true;  // this touch was used to wake up, not a tap
    }
  }
  else if (currentPinState && lastPinState) {
    // Finger held
    if ((now - pressStartTime > LONG_PRESS_TIME) && !isLongPressHandled) {
      currentPage++;
      if (currentPage > 2) currentPage = 0;
      if (currentPage != 0) stopAllMotors();
      else if (!isScared && !isSleeping && !isShaking && !isAngry) randomMove();
      awakeSince = now;  // returning to the face page starts a fresh awake period
      isLongPressHandled = true;
      tapCounter = 0;
      Serial.print("Page: ");
      Serial.println(currentPage);
    }
  }
  else if (!currentPinState && lastPinState) {
    // Finger up: count a tap unless it was a long press / wake-up touch
    if (!isLongPressHandled) {
      tapCounter++;
      lastTapTime = now;
    }
  }
  lastPinState = currentPinState;

  // Decide what the taps meant once no further tap arrives within DOUBLE_TAP_DELAY
  if (tapCounter > 0 && !currentPinState && (now - lastTapTime > DOUBLE_TAP_DELAY)) {
    if (currentPage == 0 && !isShaking && !isAngry && !isScared && !isSleeping) {
      if (tapCounter == 1) {
        startCharming();
        happyWiggle();
      } else if (tapCounter == 2) {
        nextMood();
      } else {
        toggleWander();
      }
    }
    tapCounter = 0;
  }
}

// ==================================================
// DRAW FUNCTIONS
// ==================================================
void drawDizzyEye(Eye& e, bool isLeft) {
  int ix = (int)e.x;
  int iy = (int)e.y;
  int iw = (int)e.w;
  int ih = (int)e.h;
  int cx = ix + iw/2;
  int cy = iy + ih/2;
  
  display.fillCircle(cx, cy, iw/2, SH110X_WHITE);
  
  unsigned long now = millis();
  float angle = (now - shakeStartTime) * 0.025;
  int radius = iw / 3;
  
  int pupilX = cx + cos(angle) * radius;
  int pupilY = cy + sin(angle) * radius;
  
  display.fillCircle(pupilX, pupilY, 4, SH110X_BLACK);
  display.fillCircle(pupilX + 2, pupilY - 2, 1, SH110X_WHITE);
  
  int pupilX2 = cx - cos(angle) * radius;
  int pupilY2 = cy - sin(angle) * radius;
  display.fillCircle(pupilX2, pupilY2, 3, SH110X_BLACK);
  
  int starOffset = (now / 80) % 4;
  display.drawBitmap(6 - starOffset, 0, bmp_dizzy_stars, 16, 16, SH110X_WHITE);
  display.drawBitmap(106 + starOffset, 0, bmp_dizzy_stars, 16, 16, SH110X_WHITE);
}

void drawAngryEye(Eye& e, bool isLeft) {
  int ix = (int)e.x;
  int iy = (int)e.y;
  int iw = (int)e.w;
  int ih = (int)e.h;
  
  display.fillRoundRect(ix, iy, iw, ih, 8, SH110X_WHITE);
  
  int cx = ix + iw/2;
  int cy = iy + ih/2;
  int pupilSize = iw / 2.5;
  
  int px = cx - 2;
  int py = cy;
  
  display.fillRoundRect(px - pupilSize/2, py - pupilSize/2, pupilSize, pupilSize, pupilSize/2, SH110X_BLACK);
  
  if (isLeft) {
    for(int i = 0; i < 8; i++) {
      display.drawLine(ix - 2, iy - 2 + i, ix + iw + 2, iy + 6 + i, SH110X_BLACK);
    }
    display.drawBitmap(ix - 12, iy - 6, bmp_angry_mark, 16, 16, SH110X_WHITE);
  } else {
    for(int i = 0; i < 8; i++) {
      display.drawLine(ix - 2, iy + 6 + i, ix + iw + 2, iy - 2 + i, SH110X_BLACK);
    }
    display.drawBitmap(ix + iw - 4, iy - 6, bmp_angry_mark, 16, 16, SH110X_WHITE);
  }
}

void drawNormalEye(Eye& e, bool isLeft) {
  int ix = (int)e.x;
  int iy = (int)e.y;
  int iw = (int)e.w;
  int ih = (int)e.h;

  int r = 8;
  if (iw < 20) r = 3;
  display.fillRoundRect(ix, iy, iw, ih, r, SH110X_WHITE);

  int cx = ix + iw / 2;
  int cy = iy + ih / 2;

  int pw = iw / 2.2;
  int ph = ih / 2.2;

  int px = cx + (int)e.pupilX - (pw / 2);
  int py = cy + (int)e.pupilY - (ph / 2);

  // Suspicious: side-eye glance
  if (currentMood == MOOD_SUSPICIOUS && !isSleeping) px += iw / 5;

  if (px < ix) px = ix;
  if (px + pw > ix + iw) px = ix + iw - pw;
  if (py < iy) py = iy;
  if (py + ph > iy + ih) py = iy + ih - ph;

  display.fillRoundRect(px, py, pw, ph, r / 2, SH110X_BLACK);

  if (iw > 15 && ih > 15) {
    display.fillCircle(px + pw - 4, py + 4, 2, SH110X_WHITE);
  }
  
  if (currentMood == MOOD_HAPPY || currentMood == MOOD_LOVE) {
    display.fillRect(ix, iy + ih - 10, iw, 12, SH110X_BLACK);
  }
  else if (currentMood == MOOD_SLEEPY || isSleeping) {
    display.fillRect(ix, iy, iw, ih/2, SH110X_BLACK);
  }
  else if (currentMood == MOOD_SAD) {
    if (isLeft) {
      for(int i = 0; i < 8; i++) display.drawLine(ix, iy + i, ix + iw, iy + 4 + i, SH110X_BLACK);
    } else {
      for(int i = 0; i < 8; i++) display.drawLine(ix, iy + 4 + i, ix + iw, iy + i, SH110X_BLACK);
    }
  }
  else if (currentMood == MOOD_SUSPICIOUS) {
    // Squinting lids, one eye narrower than the other
    int lid = isLeft ? (ih * 45) / 100 : (ih * 25) / 100;
    display.fillRect(ix, iy, iw, lid, SH110X_BLACK);
  }
  else if (currentMood == MOOD_EXCITED) {
    // Extra sparkle in the pupil + twinkling stars beside the eyes
    if (iw > 15 && ih > 15) display.fillCircle(px + 4, py + ph - 5, 2, SH110X_WHITE);
    if ((millis() / 150) % 2 == 0) {
      int sx = isLeft ? ix - 5 : ix + iw + 4;
      int sy = iy + 3;
      display.drawLine(sx - 2, sy, sx + 2, sy, SH110X_WHITE);
      display.drawLine(sx, sy - 2, sx, sy + 2, SH110X_WHITE);
    }
  }
}

void drawMouth() {
  int mx = 64;
  int my = 54;
  
  if (isScared) {
    display.fillCircle(mx, my + 2, 6, SH110X_BLACK);
    display.fillCircle(mx, my, 3, SH110X_WHITE);
    return;
  }
  
  if (currentMood == MOOD_DIZZY) {
    unsigned long now = millis();
    for(int i = -8; i <= 8; i++) {
      int y = my + sin(i * 0.8 + now * 0.03) * 4;
      display.drawPixel(mx + i, y, SH110X_WHITE);
    }
    return;
  }
  
  if (currentMood == MOOD_ANGRY) {
    display.fillRect(mx - 8, my - 2, 16, 5, SH110X_BLACK);
    for(int i = -5; i <= 5; i+=3) {
      display.drawLine(mx + i, my - 2, mx + i, my + 2, SH110X_WHITE);
    }
    return;
  }
  
  switch(currentMood) {
    case MOOD_HAPPY:
      for(int i = -6; i <= 6; i++) {
        int y = my - (i*i / 16);
        if(y < my + 2) display.drawPixel(mx + i, y, SH110X_WHITE);
      }
      break;
    case MOOD_SAD:
      for(int i = -6; i <= 6; i++) {
        int y = my + 2 + (i*i / 16);
        display.drawPixel(mx + i, y, SH110X_WHITE);
      }
      break;
    case MOOD_SURPRISED:
      display.fillCircle(mx, my + 1, 3, SH110X_BLACK);
      display.drawCircle(mx, my + 1, 3, SH110X_WHITE);
      break;
    case MOOD_SLEEPY:
      display.drawLine(mx - 4, my, mx + 4, my, SH110X_WHITE);
      break;
    case MOOD_LOVE:
      display.drawBitmap(mx - 6, my - 2, bmp_heart, 12, 12, SH110X_WHITE);
      break;
    case MOOD_EXCITED:
      // Big open grin (lower half of a filled circle)
      display.fillCircle(mx, my, 6, SH110X_WHITE);
      display.fillRect(mx - 6, my - 6, 13, 6, SH110X_BLACK);
      break;
    case MOOD_SUSPICIOUS:
      // Skeptical slanted mouth
      display.drawLine(mx - 5, my + 1, mx + 5, my - 1, SH110X_WHITE);
      break;
    default:
      display.drawLine(mx - 4, my, mx + 4, my, SH110X_WHITE);
      break;
  }
}

void stepEyes() {
  unsigned long now = millis();
  if (eyePhysicsTime == 0 || now - eyePhysicsTime > 10 * EYE_STEP_MS) {
    eyePhysicsTime = now - EYE_STEP_MS;  // first frame or after a long pause: one step
  }
  int steps = 0;
  while (now - eyePhysicsTime >= EYE_STEP_MS && steps < 6) {
    leftEye.update();
    rightEye.update();
    eyePhysicsTime += EYE_STEP_MS;
    steps++;
  }
}

void updateEyePhysics() {
  unsigned long now = millis();
  breathVal = sin(now / 800.0) * 1.5;
  
  // Skip blinking during charming mode
  if (currentMood == MOOD_CHARMING) {
    leftEye.blinking = false;
    rightEye.blinking = false;
    stepEyes();
    return;
  }
  
  int blinkDelay = (isShaking || isScared || isAngry) ? 60 : 120;
  int blinkMin = (isShaking || isScared || isAngry) ? 300 : 2000;
  int blinkMax = (isShaking || isScared || isAngry) ? 800 : 6000;
  
  if (now > leftEye.nextBlinkTime) {
    leftEye.blinking = true;
    rightEye.blinking = true;
    leftEye.lastBlink = now;
    leftEye.nextBlinkTime = now + random(blinkMin, blinkMax);
  }
  
  if (leftEye.blinking) {
    leftEye.targetH = 2;
    rightEye.targetH = 2;
    if (now - leftEye.lastBlink > blinkDelay) {
      leftEye.blinking = false;
      rightEye.blinking = false;
      leftEye.targetH = 32;
      rightEye.targetH = 32;
    }
  }
  
  stepEyes();
}

void drawEmoPage() {
  updateEyePhysics();
  
  if (currentMood == MOOD_CHARMING) {
    drawCharmingEye(leftEye, true);
    drawCharmingEye(rightEye, false);
    drawCharmingMouth();
  }
  else if (currentMood == MOOD_DIZZY) {
    drawDizzyEye(leftEye, true);
    drawDizzyEye(rightEye, false);
    drawMouth();
  }
  else if (currentMood == MOOD_ANGRY) {
    drawAngryEye(leftEye, true);
    drawAngryEye(rightEye, false);
    drawMouth();
  }
  else {
    drawNormalEye(leftEye, true);
    drawNormalEye(rightEye, false);
    drawMouth();
  }
  
  if (!isShaking && !isAngry && !isScared && currentMood != MOOD_CHARMING) {
    if (isSleeping || currentMood == MOOD_SLEEPY) {
      // Zzz bobs gently with the breathing animation while asleep
      display.drawBitmap(110, (int)breathVal, bmp_zzz, 16, 16, SH110X_WHITE);
    } else if (currentMood == MOOD_LOVE) {
      display.drawBitmap(56, 0, bmp_heart, 16, 16, SH110X_WHITE);
    }
  }

  // Short status message (e.g. after a triple tap)
  if (toastText && (long)(millis() - toastUntil) < 0) {
    int w = strlen(toastText) * 6;
    int x = (SCREEN_WIDTH - w) / 2;
    display.fillRect(x - 3, 0, w + 6, 10, SH110X_BLACK);
    display.setFont(NULL);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(x, 1);
    display.print(toastText);
  }
}

void drawClockPage() {
  struct tm t;
  if (!getLocalTime(&t)) {
    display.setFont(NULL);
    display.setCursor(30, 30);
    display.print("Syncing...");
    return;
  }
  
  String ampm = (t.tm_hour >= 12) ? "PM" : "AM";
  int h12 = t.tm_hour % 12;
  if (h12 == 0) h12 = 12;
  
  display.setTextColor(SH110X_WHITE);
  display.setFont(NULL);
  display.setCursor(114, 0);
  display.print(ampm);
  
  display.setFont(&FreeSansBold18pt7b);
  char timeStr[6];
  sprintf(timeStr, "%02d:%02d", h12, t.tm_min);
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(timeStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 42);
  display.print(timeStr);
  
  display.setFont(&FreeSans9pt7b);
  char dateStr[20];
  strftime(dateStr, 20, "%a, %b %d", &t);
  display.getTextBounds(dateStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 60);
  display.print(dateStr);
}

void drawWeatherPage() {
  if (WiFi.status() != WL_CONNECTED) {
    display.setFont(NULL);
    display.setCursor(0, 0);
    display.print("No WiFi");
    return;
  }
  
  display.drawBitmap(96, 0, getBigIcon(weatherMain), 32, 32, SH110X_WHITE);
  display.setFont(&FreeSansBold9pt7b);
  String c = CITY;
  c.toUpperCase();
  display.setCursor(0, 14);
  if (c.length() > 9) c = c.substring(0, 8) + ".";
  display.print(c);
  
  display.setFont(&FreeSansBold18pt7b);
  int tempInt = (int)temperature;
  display.setCursor(0, 48);
  display.print(tempInt);
  
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(String(tempInt).c_str(), 0, 48, &x1, &y1, &w, &h);
  display.fillCircle(x1 + w + 5, 26, 4, SH110X_WHITE);
  
  display.setFont(NULL);
  display.drawBitmap(88, 32, bmp_tiny_drop, 8, 8, SH110X_WHITE);
  display.setCursor(100, 32);
  display.print(humidity);
  display.print("%");
  display.setCursor(88, 45);
  display.print("~");
  display.print((int)feelsLike);
  display.drawLine(0, 52, 128, 52, SH110X_WHITE);
  display.setCursor(0, 55);
  String shortDesc = weatherDesc;
  if (shortDesc.length() > 15) shortDesc = shortDesc.substring(0, 13) + "..";
  display.print(shortDesc);
}

void playBootAnimation() {
  display.setTextColor(SH110X_WHITE);
  int cx = 64;
  int cy = 32;
  
  for (int r = 0; r < 80; r += 4) {
    display.clearDisplay();
    display.fillCircle(cx, cy, r, SH110X_WHITE);
    display.display();
    delay(8);
  }
  
  for (int r = 0; r < 80; r += 4) {
    display.clearDisplay();
    display.fillCircle(cx, cy, 80, SH110X_WHITE);
    display.fillCircle(cx, cy, r, SH110X_BLACK);
    display.display();
    delay(8);
  }
  
  display.setFont(&FreeSansBold9pt7b);
  String bootText = "IRIS";
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(bootText, 0, 0, &x1, &y1, &w, &h);
  display.clearDisplay();
  display.setCursor((SCREEN_WIDTH - w) / 2, 36);
  display.print(bootText);
  display.setFont(NULL);
  display.setCursor(0, 56);
  display.print(IRIS_BUILD);
  display.display();
  delay(2000);
}

// ==================================================
// SETUP
// ==================================================
// Shows for 2 s at boot why the XIAO restarted. After an unexpected reset:
// BROWNOUT  = supply dipped (motor current surge)
// POWER ON  = power was fully cut (or a normal switch-on)
// CRASH/WDT = a software problem, not power
void showResetReason() {
  esp_reset_reason_t why = esp_reset_reason();
  const char* name;
  switch (why) {
    case ESP_RST_POWERON:  name = "POWER ON"; break;
    case ESP_RST_BROWNOUT: name = "BROWNOUT"; break;
    case ESP_RST_PANIC:    name = "CRASH"; break;
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      name = "WATCHDOG"; break;
    case ESP_RST_SW:       name = "SOFTWARE"; break;
    case ESP_RST_EXT:      name = "EXT PIN"; break;
    default:
      // 11 = reset from the USB port (upload / Serial Monitor), on cores
      // built on ESP-IDF 5.x. This is NOT a power problem.
      name = ((int)why == 11) ? "USB" : "OTHER";
      break;
  }
  Serial.print("Reset reason: ");
  Serial.print(name);
  Serial.print(" (");
  Serial.print((int)why);
  Serial.println(")");
  display.clearDisplay();
  display.setFont(NULL);
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.print("Last reset:");
  display.setTextSize(2);
  display.setCursor(0, 36);
  display.print(name);
  display.setTextSize(1);
  display.display();
  delay(2000);
  display.clearDisplay();
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n╔════════════════════════════════╗");
  Serial.println("║       IRIS DESK BUDDY         ║");
  Serial.println("║  7 Motion Patterns (3 sec)   ║");
  Serial.println("║  Touch me for Charming Face!  ║");
  Serial.println("╚════════════════════════════════╝\n");
  
  initMotorPwm();
  stopAllMotors();
  
  // This PCB routes I2C on D6(GPIO43)/D7(GPIO44), not the XIAO defaults D4/D5.
  // Set Tools > USB CDC On Boot = Enabled so Serial uses USB CDC, not UART0
  // on GPIO43/GPIO44, which would conflict with this board's I2C wiring.
  Wire.begin(SDA_PIN, SCL_PIN);
  // TTP223 drives its output HIGH when touched. A pull-down keeps the pin LOW
  // (no phantom touches) if the module is unplugged.
  pinMode(TOUCH_PIN, INPUT_PULLDOWN);
  
  display.begin(0x3C, true);
  display.setTextColor(SH110X_WHITE);
  display.clearDisplay();
  showResetReason();
  
  mpu6050.begin();
  calibrateMPU6050();
  
  leftEye.init(28, 14, 32, 32);
  rightEye.init(80, 14, 32, 32);
  
  playBootAnimation();
  
  display.clearDisplay();
  display.setFont(NULL);
  display.setCursor(20, 30);
  display.print("Connecting WiFi");
  display.display();
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - wifiStart < 15000)) {
    delay(500);
    display.print(".");
    display.display();
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    display.clearDisplay();
    display.setCursor(25, 30);
    display.print("WiFi Connected!");
    display.display();
    delay(1000);
    
    configTime(0, 0, "pool.ntp.org");
    setenv("TZ", TIMEZONE, 1);
    tzset();
    getWeatherAndForecast();
    lastWeatherUpdate = millis();
  } else {
    display.clearDisplay();
    display.setCursor(15, 30);
    display.print("WiFi Failed!");
    display.display();
    delay(2000);
  }
  
  randomMove();
  awakeSince = millis();
  Serial.println("IRIS READY! Touch me for charming water eyes! 💧");
  Serial.println("Build: " IRIS_BUILD);
}

// ==================================================
// LOOP
// ==================================================
void loop() {
  handleTouch();
  updateMotion();
  
  if (!isSleeping && currentPage == 0 && !isShaking && !isAngry && !isScared) {
    exploreBehavior();
  } else if (currentPage != 0 && isMoving) {
    stopAllMotors();
  }
  
  handleSleepMode();
  updateCharming();

  if (millis() - lastWeatherUpdate > 600000 && WiFi.status() == WL_CONNECTED) {
    // The HTTP request blocks the loop (no edge detection), so don't drive blind
    if (isMoving) stopAllMotors();
    getWeatherAndForecast();
    lastWeatherUpdate = millis();
  }
  
  display.clearDisplay();
  
  if (currentPage == 0) {
    drawEmoPage();
  } 
  else if (currentPage == 1) {
    drawClockPage();
  } 
  else if (currentPage == 2) {
    drawWeatherPage();
  }
  
  display.display();
  delay(20);
}