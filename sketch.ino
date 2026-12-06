#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>

// ---------- OLED ----------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ---------- Pins ----------
const int trigPin   = 18;
const int echoPin   = 5;
const int servoPin  = 13;
const int buzzerPin = 19;

// ---------- Settings ----------
const int maxDistance      = 40;   // cm, max range drawn on radar
const int alertDistance    = 30;   // cm, buzzer ONLY sounds at or closer than this
const int minAlertDistance = 2;    // cm, ignore bad/zero readings below this
const int beepFreq         = 2000; // Hz

Servo myServo;
bool buzzerAttached = false;

// ---------- Buzzer ----------
// Silent = pin released from PWM and held LOW
void buzzerOff() {
  if (buzzerAttached) {
    ledcWriteTone(buzzerPin, 0);
    ledcDetach(buzzerPin);
    buzzerAttached = false;
  }
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);
}

void buzzerOn() {
  if (!buzzerAttached) {
    ledcAttach(buzzerPin, beepFreq, 8);
    buzzerAttached = true;
  }
  ledcWriteTone(buzzerPin, beepFreq);
}

// Called once per radar step.
// Sounds ONLY when minAlertDistance <= dist <= alertDistance.
// Anywhere else (farther, or no echo) = silent. Closer = faster beeps.
void updateBuzzer(int dist) {
  static unsigned long last = 0;
  static bool on = false;

  bool inZone = (dist >= minAlertDistance && dist <= alertDistance);

  if (!inZone) {                 // outside the zone: force silence
    buzzerOff();
    on = false;
    return;
  }

  unsigned long gap = map(dist, minAlertDistance, alertDistance, 60, 300);
  if (millis() - last >= gap) {
    last = millis();
    on = !on;
    if (on) buzzerOn(); else buzzerOff();
  }
}

// ---------- Sensor ----------
int readDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000);  // 30 ms timeout
  if (duration == 0) return 999;                   // no echo
  return duration * 0.034 / 2;
}

// ---------- Radar display ----------
void drawRadar(int angle, int dist) {
  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("Ang:"); display.print(angle);
  display.setCursor(70, 0);
  display.print("Dist:");
  if (dist > maxDistance) display.print("--");
  else { display.print(dist); display.print("cm"); }

  const int cx = 64, cy = 63;
  display.drawCircle(cx, cy, 50, SSD1306_WHITE);
  display.drawCircle(cx, cy, 25, SSD1306_WHITE);
  display.drawLine(cx - 50, cy, cx + 50, cy, SSD1306_WHITE);

  float rad = angle * PI / 180.0;
  display.drawLine(cx, cy, cx + 50 * cos(rad), cy - 50 * sin(rad), SSD1306_WHITE);

  if (dist <= maxDistance) {
    int r = map(dist, 0, maxDistance, 0, 50);
    display.fillCircle(cx + r * cos(rad), cy - r * sin(rad), 3, SSD1306_WHITE);
  }

  display.display();
}

// ---------- One radar step ----------
void scanStep(int angle) {
  myServo.write(angle);
  delay(25);
  int dist = readDistance();
  drawRadar(angle, dist);
  updateBuzzer(dist);
  Serial.print(angle); Serial.print(","); Serial.print(dist); Serial.println(".");
}

// ---------- Main ----------
void setup() {
  Serial.begin(115200);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  buzzerOff();                  // start silent
  myServo.attach(servoPin);

  Wire.begin();
  Wire.setClock(400000);        // faster OLED refresh = smoother sweep
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found");
    while (true);
  }
  display.clearDisplay();
  display.display();
}

void loop() {
  for (int a = 15; a <= 165; a += 2) scanStep(a);
  for (int a = 165; a >= 15; a -= 2) scanStep(a);
}
