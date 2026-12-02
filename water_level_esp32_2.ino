/*
  อ่านค่า pH และความขุ่น (Turbidity) แล้วแสดงผลทาง Serial Monitor

  การต่อสาย (Arduino Uno/Nano, 5V):
    โมดูล pH        : VCC -> 5V, GND -> GND, PO (Analog out) -> A0
    เซนเซอร์ความขุ่น : VCC -> 5V, GND -> GND, Signal -> A1
*/

#include <Arduino.h>

// ---------- ขาที่ใช้ ----------
const int PH_PIN        = A0;
const int TURBIDITY_PIN = A1;

// ---------- ค่าของบอร์ด ----------
const float VREF    = 5.0;     // ESP32 ใช้ 3.3
const int   ADC_MAX = 1023;    // Uno = 1023, ESP32 = 4095

// ---------- ค่าสอบเทียบ pH (ต้องวัดใหม่กับเซนเซอร์ของคุณ) ----------
float V_PH7 = 2.50;   // แรงดันในน้ำยาบัฟเฟอร์ pH 7.00
float V_PH4 = 3.05;   // แรงดันในน้ำยาบัฟเฟอร์ pH 4.00

// ---------- ตั้งค่าการอ่าน ----------
const int SAMPLES = 20;
const unsigned long INTERVAL_MS = 1000;

// อ่านแรงดันแบบเฉลี่ย ตัดค่าสูงสุด/ต่ำสุดทิ้งเพื่อลดสัญญาณรบกวน
float readVoltage(int pin) {
  long sum = 0;
  int minV = ADC_MAX, maxV = 0;
  for (int i = 0; i < SAMPLES; i++) {
    int v = analogRead(pin);
    sum += v;
    if (v < minV) minV = v;
    if (v > maxV) maxV = v;
    delay(10);
  }
  float avg = (float)(sum - minV - maxV) / (SAMPLES - 2);
  return avg * VREF / ADC_MAX;
}

// แปลงแรงดันเป็น pH ด้วยสมการเส้นตรงจากจุดสอบเทียบ 2 จุด
float voltageToPH(float v) {
  float slope = (7.0 - 4.0) / (V_PH7 - V_PH4);
  float ph = 7.0 + slope * (v - V_PH7);
  return constrain(ph, 0.0, 14.0);
}

// แปลงแรงดันเป็น NTU (สูตรอ้างอิง DFRobot SEN0189 ที่ 5V)
float voltageToNTU(float v) {
  if (v < 2.5) return 3000.0;   // ขุ่นมากเกินช่วงวัด
  if (v > 4.2) v = 4.2;         // น้ำใสสุด
  float ntu = -1120.4 * v * v + 5742.3 * v - 4352.9;
  return max(ntu, 0.0f);
}

const char* turbidityLevel(float ntu) {
  if (ntu < 5)   return "ใส";
  if (ntu < 50)  return "ขุ่นเล็กน้อย";
  if (ntu < 500) return "ขุ่น";
  return "ขุ่นมาก";
}

void setup() {
  Serial.begin(9600);
  delay(500);
  Serial.println(F("เริ่มวัดค่า pH และความขุ่น"));
}

void loop() {
  float vPH   = readVoltage(PH_PIN);
  float vTurb = readVoltage(TURBIDITY_PIN);

  float ph  = voltageToPH(vPH);
  float ntu = voltageToNTU(vTurb);

  Serial.print(F("pH: "));
  Serial.print(ph, 2);
  Serial.print(F(" ("));
  Serial.print(vPH, 3);
  Serial.print(F(" V)  |  ความขุ่น: "));
  Serial.print(ntu, 0);
  Serial.print(F(" NTU ("));
  Serial.print(turbidityLevel(ntu));
  Serial.print(F(", "));
  Serial.print(vTurb, 3);
  Serial.println(F(" V)"));

  delay(INTERVAL_MS);
}