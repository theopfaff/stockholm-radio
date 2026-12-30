#include <Arduino.h>
#include <Wire.h>

namespace {
constexpr int SDA_PIN = 21, SCL_PIN = 22, LED_PIN = 25, PI_OFF = 26;
constexpr int PWM_CHANNEL = 0;
struct Monitor {
  const char *name;
  uint8_t address, alert;
  bool ready;
};
Monitor monitors[] = {{"U1 MAIN", 0x40, 32, false}, {"U2 AMP ", 0x41, 33, false},
                      {"U3 PI  ", 0x44, 27, false}};
int brightness = 0;
bool piOn = true, live = true;
uint32_t lastReport = 0;

bool readReg(uint8_t addr, uint8_t reg, uint16_t &result) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 ||
      Wire.requestFrom(addr, uint8_t(2)) != 2) return false;
  result = uint16_t(Wire.read()) << 8;
  result |= Wire.read();
  return true;
}

bool writeReg(uint8_t addr, uint8_t reg, uint16_t value) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(uint8_t(value >> 8));
  Wire.write(uint8_t(value));
  return Wire.endTransmission() == 0;
}

bool initMonitor(Monitor &m) {
  uint16_t vendor, device;
  return readReg(m.address, 0xFE, vendor) && vendor == 0x5449 &&
         readReg(m.address, 0xFF, device) && (device >> 4) == 0x226 &&
         writeReg(m.address, 0x06, 0) && // ALERT inactive by default
         writeReg(m.address, 0, 0x4527); // 16 samples, 1.1 ms each, continuous
}

void report() {
  Serial.printf("\nPI Soll=%s  LED=%d%%\n", piOn ? "EIN" : "AUS", brightness);
  for (auto &m : monitors) {
    Serial.printf("%s 0x%02X  ", m.name, m.address);
    if (!m.ready) {
      m.ready = initMonitor(m);
      if (m.ready) delay(50);
    }
    uint16_t bus, shunt;
    if (m.ready && readReg(m.address, 2, bus) && readReg(m.address, 1, shunt)) {
      const float volts = bus * 0.00125f;
      // R1, R3, R7: 2.5 uV per count / 5 milliohm = 0.5 mA per count.
      const float amps = int16_t(shunt) * 0.0005f;
      Serial.printf("%7.3f V %8.1f mA %8.3f W  ", volts, amps * 1000, volts * amps);
    } else {
      m.ready = false;
      Serial.print("INA226 fehlt oder I2C-Fehler  ");
    }
    Serial.println(digitalRead(m.alert) ? "ALERT=HIGH" : "ALERT=LOW");
  }
  lastReport = millis();
}

void testAlerts() {
  // Enable conversion-ready output on one device at a time, then restore.
  for (auto &m : monitors) {
    bool ok = m.ready && digitalRead(m.alert) && writeReg(m.address, 6, 0x0400);
    if (ok) {
      delay(80);
      for (auto &other : monitors)
        if (digitalRead(other.alert) != (&other == &m ? LOW : HIGH)) ok = false;
      if (!writeReg(m.address, 6, 0)) m.ready = false;
      delay(2);
      ok = ok && m.ready && digitalRead(m.alert);
    }
    Serial.printf("%s ALERT GPIO%d: %s\n", m.name, m.alert, ok ? "OK" : "pruefen");
  }
}

void setLed(int percent) {
  brightness = percent;
  ledcWrite(PWM_CHANNEL, (percent * 255 + 50) / 100);
}

void help() {
  Serial.println("Befehle mit Enter: status | live | pause | alert | led 0..100 | pi off | pi on | help");
  Serial.println("pi off trennt sofort die Versorgung. Nur ohne laufenden Raspberry Pi verwenden!");
}

void command(String s) {
  s.trim();
  s.toLowerCase();
  if (!s.length()) return;
  if (s == "pause") { live = false; Serial.println("Ausgabe pausiert"); return; }
  if (s == "live") live = true;
  else if (s == "alert") testAlerts();
  else if (s == "pi off" || s == "pi on") {
    setLed(0);
    piOn = s == "pi on";
    digitalWrite(PI_OFF, piOn ? LOW : HIGH);
    delay(300);
  } else if (s.startsWith("led ")) {
    String value = s.substring(4);
    int n = value.toInt();
    if (n < 0 || n > 100 || value != String(n) || (!piOn && n)) {
      Serial.println("LED: 0 bis 100 bei eingeschalteter Pi-Versorgung"); return;
    }
    setLed(n);
  } else if (s != "status") { help(); return; }
  report();
}
}

void setup() {
  pinMode(PI_OFF, OUTPUT);
  digitalWrite(PI_OFF, LOW);
  ledcSetup(PWM_CHANNEL, 1000, 8);
  ledcAttachPin(LED_PIN, PWM_CHANNEL);
  setLed(0);
  Serial.begin(115200);
  for (auto &m : monitors) pinMode(m.alert, INPUT);
  Wire.begin(SDA_PIN, SCL_PIN, 100000);
  Wire.setTimeOut(30);
  delay(400);
  Serial.println("Stockholm Radio - Power-PCB Test");
  help();
  report();
}

void loop() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      command(line);
      line = "";
    } else if (line.length() < 48) line += c;
  }
  if (live && millis() - lastReport >= 1000) report();
  delay(2);
}
