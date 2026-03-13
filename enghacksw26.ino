#include <Wire.h>
#include "Adafruit_TCS34725.h"
#include <Servo.h>

#define FORCE_PIN A0
//#define IR_PIN A3
#define RGB_PIN_1 A5
#define RGB_PIN_2 A4
//#define ULTRASOUND_TRIG 10
//#define ULTRASOUND_ECHO 9
#define TEMP_PIN A3
#define SPIKES_PIN 5
#define BUZZ_IN1 6
#define BUZZ_IN2 7
#define BUZZ_ENA 8

float red = 0;
float green = 0;
float blue = 0;


Servo spikeServo;

Adafruit_TCS34725 tcs = Adafruit_TCS34725(
  TCS34725_INTEGRATIONTIME_50MS,
  TCS34725_GAIN_4X);
  struct RGBSample {
  uint16_t r, g, b, c;
};

RGBSample readAveragedRaw() {
  const int N = 6;
  uint32_t rSum = 0, gSum = 0, bSum = 0, cSum = 0;
  uint16_t r, g, b, c;

  for (int i = 0; i < N; i++) {
    tcs.getRawData(&r, &g, &b, &c);
    rSum += r;
    gSum += g;
    bSum += b;
    cSum += c;
    delay(30);
  }

  RGBSample s;
  s.r = rSum / N;
  s.g = gSum / N;
  s.b = bSum / N;
  s.c = cSum / N;
  return s;
}

bool isWhite(const RGBSample& s) {
  int sumRGB = s.r + s.g + s.b;
  if (sumRGB <= 0) return false;

  float rn = (float)s.r / sumRGB;
  float gn = (float)s.g / sumRGB;
  float bn = (float)s.b / sumRGB;

  float maxv = max(rn, max(gn, bn));
  float minv = min(rn, min(gn, bn));
  float spread = maxv - minv;

  // Make these strict
  const int WHITE_C_THRESHOLD = 120;
  const float WHITE_SPREAD_THRESHOLD = 0.10;

  return (s.c >= WHITE_C_THRESHOLD) && (spread <= WHITE_SPREAD_THRESHOLD);
}

// Function to deal with Force Sensor Data
bool ForceDetection() {
  int raw = analogRead(FORCE_PIN);  // 0–1023
  if (raw <= 100)
    return false;
  return true;
}

float readTemperature() {
  int raw = analogRead(TEMP_PIN);
  float voltage = raw * (5.0 / 1023.0);      // convert to voltage
  float tempC = (voltage - 0.5) * 100.0;     // convert to celsius
  return tempC;
}

bool snowDetect() {
  
  RGBSample s = readAveragedRaw();

  return isWhite(s) ? true : false;

  delay(300);
 
}

bool detectAbnormal(){
  float temp = readTemperature();
  if(temp <= 0) return true;
  
  return false;
}

void buzz(){
  digitalWrite(BUZZ_IN1, HIGH);
  digitalWrite(BUZZ_IN2, LOW);
  analogWrite(BUZZ_ENA, 200);   // speed 0–255

}
void noBuzz(){
  analogWrite(BUZZ_ENA, 0);
  delay(1000);
}
void spikes(int spikes_angle){
  spikeServo.write(spikes_angle);
}

void snowConditions(){
  buzz();
  Serial.print("Buzzing");
  Serial.println();
}
void iceConditions(){
  buzz();
  spikes(90);
  Serial.println("Ice");
}
void noConditions(){
  noBuzz();
  spikes(0);
}

void setup() {
  Serial.begin(9600);
  delay(2000);  // give Serial time to connect
  Serial.println("Starting...");

  spikeServo.attach(SPIKES_PIN);
  pinMode(BUZZ_IN1, OUTPUT);
  pinMode(BUZZ_IN2, OUTPUT);


  if (!tcs.begin()) {
    Serial.println("No TCS34725 found");
    while (1);
  }
}

void loop() {
  delay(50);
  bool snow = snowDetect();
  bool ab = detectAbnormal();
  bool stepping = ForceDetection();

  if(stepping && ab) {
      if(snow) snowConditions();
      else iceConditions();
  } 
  else noConditions();
  
}
