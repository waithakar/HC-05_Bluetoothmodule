/* hc05_rc_drive.ino
*  Extra labor: drive the robot from a phone app (Arduino Bluetooth
*  Control, arrow keys) or the Serial Monitor.
*
*    f  tap: drive forward until x, another key or the run limit
*       hold: drive forward while held, stop when let go
*    b  the same, backward
*    l  tap: turn left TURN_STEP_DEG, then stop
*    r  tap: turn right TURN_STEP_DEG, then stop
*    x  stop now
*    1, 2, 3  slow, normal, fast (straight drives)
*
*  Tap or hold: the laptop sends one key per Enter, so f is a tap. The app
*  repeats the key while an arrow is held, so keys arriving less than
*  KEY_TIMEOUT_MS apart mean held.
*
*  Safety: a tap drive stops by itself RUN_LIMIT_MS after the last key,
*  and a held drive KEY_TIMEOUT_MS after it, so the robot cannot run away
*  if the phone disconnects or goes out of range.
*
*  Wiring: HC-05 on Serial (pins 0 and 1) with the STATE reset circuit,
*  same as hc05_drive_test. Upload over Bluetooth from the laptop.
*
*  @authors Nestor Castro, Isaac Waithaka, Mark Medina
*  @team AA Team 2
*/
#include <Encoder.h>
#include "motorcontrol.h"

const char SKETCH_VERSION[] = "rc3";
const long LINK_BAUD = 115200;   // HC-05 AT+UART setting, and the only speed the Mega bootloader uploads at

const char FORWARD_KEY = 'f';
const char BACK_KEY = 'b';
const char LEFT_KEY = 'l';
const char RIGHT_KEY = 'r';
const char STOP_KEY = 'x';

const long SLOW_SPEED = 800;      // [ticks/s] key 1
const long NORMAL_SPEED = 1500;   // [ticks/s] key 2,  milestone drive speed
const long FAST_SPEED = 2000;     // [ticks/s] key 3; full PWM tops out near 2300 (feedforward model)

/* Turn per tap [deg]. 0 = spin until the next tap instead (at
*  SPIN_FRACTION of the drive speed). */
const float TURN_STEP_DEG = 90.0;
const float SPIN_FRACTION = 0.6;

// Turn calibration from Milestone 1 (driving.ino, Oct 30)
const float COUNTS_PER_REV = 1632.7;                              // encoder counts per wheel turn
const float WHEEL_D_CM = 8.0;                                     // [cm] wheel diameter
const float COUNTS_PER_CM = COUNTS_PER_REV / (PI * WHEEL_D_CM);   // per cm of wheel travel
const float TRACK_WIDTH_CM = 17.2;      // [cm] effective wheel base
const long ROTATE_SPEED = 1000;         // [ticks/s] the speed the stop early value was measured at
const long TURN_STOP_EARLY = 60;        // [counts] the robot coasts this far after braking at ROTATE_SPEED

/* A tap drive stops by itself this long after the last key [ms]. 10 s at
*  1500 ticks/s (23 cm/s) is about 230 cm, more than the 150 cm arena, so
*  keep x ready. Tap again to keep going. */
const unsigned long RUN_LIMIT_MS = 10000;

/* Held f or b: keys arriving less than this far apart mean the arrow is
*  held, and the robot stops this long after the last one [ms]. Set the app
*  to repeat the key about every 100 ms while held. */
const unsigned long KEY_TIMEOUT_MS = 300;

const unsigned long STATUS_MS = 200;   // [ms] one data line while moving
const unsigned long READY_MS = 5000;   // [ms] repeat the key list while stopped

char motion = STOP_KEY;            // what the robot is doing now
long drive_speed = NORMAL_SPEED;   // [ticks/s]
unsigned long last_key_ms = 0;     // when the last driving key arrived
bool holding = false;              // f or b is being held (keys repeating fast)
long turn_start_diff = 0;          // [counts] enc_l minus enc_r when the turn began
long turn_target_counts = 0;       // [counts] wheel travel at which to brake
unsigned long last_status_ms = 0;
unsigned long last_ready_ms = 0;


int main() {
  init();
  Serial.begin(LINK_BAUD);
  initMotors();
  printReady();

  while (true) {
    readKeys();
    stopWhenRunEnds();
    driveCurrentMotion();
    printStatusOrReady();
  }
}


/* Act on every key waiting in the Bluetooth link. */
void readKeys() {
  while (Serial.available() > 0) {
    handleKey(tolower(Serial.read()));
  }
}


/* One key: a speed key changes the speed, a driving key starts a new
*  motion. Line endings and other keys are ignored.
*
*  @param key  the key received, lower case
*/
void handleKey(char key) {
  if (key >= '1' && key <= '3') {
    setSpeed(key);
    return;
  }
  if (!isDrivingKey(key)) {
    return;
  }
  unsigned long now = millis();
  unsigned long gap_ms = now - last_key_ms;
  last_key_ms = now;
  if (key == motion) {
    if (isStraightKey(key) && gap_ms < KEY_TIMEOUT_MS) {
      markHolding();
    }
    return;   // same key again: keep going (a tap restarts the run limit)
  }
  if (key == STOP_KEY) {
    stopMotors("x");
    return;
  }
  startMotion(key);
}


/* Begin a new motion from a standing start or straight from another one.
*
*  @param key  f, b, l or r
*/
void startMotion(char key) {
  motion = key;
  holding = false;
  resetPID();   // clear the integral from the last motion so it does not lurch
  if (isTurnKey(key) && TURN_STEP_DEG > 0) {
    startTurnStep();
  }
  Serial.print("GO ");
  Serial.println(motionName(key));
}


/* Fast repeats of f or b: the arrow is held, so the drive now ends when
*  the keys stop instead of at the run limit. */
void markHolding() {
  if (holding) {
    return;
  }
  holding = true;
  Serial.println("HOLD (stops when you let go)");
}


/* Remember where the turn starts and how far the wheels must travel.
*  Each wheel moves an arc of (angle / 360) * PI * TRACK_WIDTH_CM. */
void startTurnStep() {
  float arc_cm = (TURN_STEP_DEG / 360.0) * PI * TRACK_WIDTH_CM;
  turn_target_counts = (long)(arc_cm * COUNTS_PER_CM) - TURN_STOP_EARLY;
  turn_start_diff = enc_l.read() - enc_r.read();
}


/* @return true once the wheels have turned far enough for TURN_STEP_DEG */
bool turnStepDone() {
  long turned_counts = labs((enc_l.read() - enc_r.read()) - turn_start_diff) / 2;
  return turned_counts >= turn_target_counts;
}


/* Keep the PID speed control running for the current motion. It must be
*  called often, because updatePID() only acts every 20 ms when called. */
void driveCurrentMotion() {
  if (motion == STOP_KEY) {
    return;
  }
  if (isTurnKey(motion)) {
    driveTurn();
  } else if (motion == FORWARD_KEY) {
    updatePID(drive_speed, drive_speed, false);
  } else {
    updatePID(-drive_speed, -drive_speed, false);
  }
}


/* Spin in place: left wheel back for a left (counterclockwise) turn.
*  A turn step brakes when it reaches its angle. */
void driveTurn() {
  bool step_turn = TURN_STEP_DEG > 0;
  if (step_turn && turnStepDone()) {
    stopMotors("turn done");
    return;
  }
  long turn_speed = step_turn ? ROTATE_SPEED : (long)(drive_speed * SPIN_FRACTION);
  if (motion == LEFT_KEY) {
    updatePID(-turn_speed, turn_speed, false);
  } else {
    updatePID(turn_speed, -turn_speed, false);
  }
}


/* End the drive when its keys stop: a held drive KEY_TIMEOUT_MS after the
*  last key (the arrow was let go), a tap drive RUN_LIMIT_MS after it. The
*  run limit is also the safety stop if the phone disconnects. */
void stopWhenRunEnds() {
  if (motion == STOP_KEY) {
    return;
  }
  unsigned long quiet_ms = millis() - last_key_ms;
  if (holding && quiet_ms > KEY_TIMEOUT_MS) {
    stopMotors("let go");
  } else if (quiet_ms > RUN_LIMIT_MS) {
    stopMotors("time limit");
  }
}


/* Brake both wheels and say why.
*
*  @param reason  short text for the log, such as "x" or "turn done"
*/
void stopMotors(const char reason[]) {
  motion = STOP_KEY;
  holding = false;
  motorHalt(LMOTOR);
  motorHalt(RMOTOR);
  Serial.print("STOP (");
  Serial.print(reason);
  Serial.println(")");
  last_ready_ms = millis();   // wait a full READY_MS before listing the keys again
}


/* @param key  '1', '2' or '3' */
void setSpeed(char key) {
  if (key == '1') {
    drive_speed = SLOW_SPEED;
  } else if (key == '2') {
    drive_speed = NORMAL_SPEED;
  } else {
    drive_speed = FAST_SPEED;
  }
  Serial.print("SPEED ");
  Serial.println(drive_speed);
}


/* @return true for f, b, l, r and x */
bool isDrivingKey(char key) {
  return key == FORWARD_KEY || key == BACK_KEY || isTurnKey(key) || key == STOP_KEY;
}


/* @return true for f and b */
bool isStraightKey(char key) {
  return key == FORWARD_KEY || key == BACK_KEY;
}


/* @return true for l and r */
bool isTurnKey(char key) {
  return key == LEFT_KEY || key == RIGHT_KEY;
}


/* While moving, one data line every STATUS_MS; while stopped, the key
*  list every READY_MS. */
void printStatusOrReady() {
  unsigned long now = millis();
  if (motion == STOP_KEY) {
    if (now - last_ready_ms >= READY_MS) {
      printReady();
    }
    return;
  }
  if (now - last_status_ms < STATUS_MS) {
    return;
  }
  last_status_ms = now;
  Serial.print("time:");
  Serial.print(now);
  Serial.print(", v_l:");
  Serial.print(last_speed_l);
  Serial.print(", v_r:");
  Serial.println(last_speed_r);
}


/* @return a readable name for a motion key */
const char* motionName(char key) {
  if (key == FORWARD_KEY) {
    return "forward";
  }
  if (key == BACK_KEY) {
    return "back";
  }
  if (key == LEFT_KEY) {
    return "left";
  }
  return "right";
}


void printReady() {
  Serial.print(F("READY "));
  Serial.print(SKETCH_VERSION);
  Serial.println(F("  f b: tap to drive, hold to drive while held; l r turn; x stop; 1 2 3 speed"));
  last_ready_ms = millis();
}
