#include <Arduino.h>
#include <ArduinoJson.h>

#include "calibration.h"
#include "display_config.h"
#include "display_menu.h"
#include "input_config.h"

EinkDisplay display(GxEPD2_750_GDEY075T7(EINK_CS, EINK_DC, EINK_RST, EINK_BUSY));

void setDisplayCoordinates()
{
  display.setRotation(DISPLAY_ROTATION);
}

namespace
{
static constexpr unsigned long BUTTON_DEBOUNCE_MS = 35;
static constexpr unsigned long POWER_HOLD_MS = 2000;

enum class ControlEventType : uint8_t
{
  None,
  Rotate,
  Press,
  PowerHold
};

struct ControlEvent
{
  ControlEventType type;
  int8_t delta;

  ControlEvent(ControlEventType eventType = ControlEventType::None, int8_t eventDelta = 0)
      : type(eventType), delta(eventDelta) {}
};

bool isAssigned(int16_t pin)
{
  return pin != PIN_UNASSIGNED;
}

class RotaryEncoder
{
public:
  explicit RotaryEncoder(const EncoderPinConfig &pins) : pins_(pins) {}

  void begin()
  {
    enabled_ = isAssigned(pins_.pinA) && isAssigned(pins_.pinB) && isAssigned(pins_.buttonPin);
    if (!enabled_)
    {
      return;
    }

    pinMode(pins_.pinA, PIN_INPUT_PULLUP ? INPUT_PULLUP : INPUT);
    pinMode(pins_.pinB, PIN_INPUT_PULLUP ? INPUT_PULLUP : INPUT);
    pinMode(pins_.buttonPin, PIN_INPUT_PULLUP ? INPUT_PULLUP : INPUT);
    state_ = readState();
    buttonStableHigh_ = digitalRead(pins_.buttonPin) == HIGH;
    buttonRawHigh_ = buttonStableHigh_;
  }

  ControlEvent update(unsigned long now)
  {
    if (!enabled_)
    {
      return {};
    }

    const uint8_t current = readState();
    if (current != state_)
    {
      static constexpr int8_t transitions[16] = {
          0, -1, 1, 0,
          1, 0, 0, -1,
          -1, 0, 0, 1,
          0, 1, -1, 0};
      const int8_t change = transitions[(state_ << 2) | current];
      state_ = current;
      if (change != 0)
      {
        quarterSteps_ += change;
        if (quarterSteps_ >= 4)
        {
          quarterSteps_ = 0;
          return {ControlEventType::Rotate, 1};
        }
        if (quarterSteps_ <= -4)
        {
          quarterSteps_ = 0;
          return {ControlEventType::Rotate, -1};
        }
      }
    }

    const bool rawHigh = digitalRead(pins_.buttonPin) == HIGH;
    if (rawHigh != buttonRawHigh_)
    {
      buttonRawHigh_ = rawHigh;
      buttonChangedAt_ = now;
    }
    if (buttonStableHigh_ != buttonRawHigh_ && now - buttonChangedAt_ >= BUTTON_DEBOUNCE_MS)
    {
      buttonStableHigh_ = buttonRawHigh_;
      if (!buttonStableHigh_)
      {
        return {ControlEventType::Press, 0};
      }
    }
    return {};
  }

  bool hasButton() const
  {
    return enabled_;
  }

  bool buttonPressed() const
  {
    return enabled_ && !buttonStableHigh_;
  }

private:
  uint8_t readState() const
  {
    return static_cast<uint8_t>(((digitalRead(pins_.pinA) == HIGH) ? 2 : 0) |
                                ((digitalRead(pins_.pinB) == HIGH) ? 1 : 0));
  }

  EncoderPinConfig pins_;
  bool enabled_ = false;
  uint8_t state_ = 0;
  int8_t quarterSteps_ = 0;
  bool buttonRawHigh_ = true;
  bool buttonStableHigh_ = true;
  unsigned long buttonChangedAt_ = 0;
};

RotaryEncoder volumeEncoder(VOLUME_ENCODER_PINS);
RotaryEncoder menuEncoder(MENU_ENCODER_PINS);

String incomingLine;
bool powerButtonDown = false;
unsigned long powerButtonPressedAt = 0;
bool powerShutdownSent = false;

void sendInputEvent(const char *event, int delta = 0)
{
  StaticJsonDocument<128> doc;
  doc["type"] = "input";
  doc["event"] = event;
  if (delta != 0)
  {
    doc["delta"] = delta;
  }
  serializeJson(doc, Serial);
  Serial.println();
}

void sendShutdownRequest()
{
  StaticJsonDocument<96> doc;
  doc["type"] = "system";
  doc["command"] = "shutdown";
  serializeJson(doc, Serial);
  Serial.println();
}

void handleSerialLine(const String &line)
{
  if (line == "CALIBRATE")
  {
    showViewportCalibration();
  }
  else if (line == "STRIPES_H")
  {
    showHorizontalStripCalibration();
  }
  else if (line == "STRIPES_V")
  {
    showVerticalStripCalibration();
  }
  else if (line == "VISIBLE")
  {
    showVisibleAreaTest();
  }
  else if (line == "TEST")
  {
    showTextTest();
  }
  else if (line == "HOME")
  {
    showHomeDemo();
  }
  else if (line == "FONT12")
  {
    showFontDemo12();
  }
  else if (line == "FONT18")
  {
    showFontDemo18();
  }
  else if (line == "MENU_DEMO")
  {
    showLargeMenuDemo();
  }
  else if (line.length() > 0)
  {
    showDisplayJson(line);
  }
}

void readSerial()
{
  while (Serial.available() > 0)
  {
    const char character = static_cast<char>(Serial.read());
    if (character == '\n' || character == '\r')
    {
      if (incomingLine.length() > 0)
      {
        handleSerialLine(incomingLine);
        incomingLine = "";
      }
      continue;
    }

    if (incomingLine.length() < 2048)
    {
      incomingLine += character;
    }
    else
    {
      incomingLine = "";
    }
  }
}

void updatePowerButton(unsigned long now, bool pressed)
{
  if (powerShutdownSent)
  {
    return;
  }

  if (pressed && !powerButtonDown)
  {
    powerButtonDown = true;
    powerButtonPressedAt = now;
  }
  else if (!pressed)
  {
    powerButtonDown = false;
  }

  if (powerButtonDown && now - powerButtonPressedAt >= POWER_HOLD_MS)
  {
    powerShutdownSent = true;
    sendShutdownRequest();
  }
}
} // namespace

void setup()
{
  Serial.begin(115200);
  display.init(115200, true, 2, false);
  showWaitingForPi();

  volumeEncoder.begin();
  menuEncoder.begin();

  if (isAssigned(POWER_BUTTON_PIN))
  {
    pinMode(POWER_BUTTON_PIN, PIN_INPUT_PULLUP ? INPUT_PULLUP : INPUT);
  }
  if (isAssigned(PI_START_PIN))
  {
    pinMode(PI_START_PIN, OUTPUT);
    digitalWrite(PI_START_PIN, HIGH);
  }
}

void loop()
{
  readSerial();
  const unsigned long now = millis();

  const ControlEvent volumeEvent = volumeEncoder.update(now);
  if (volumeEvent.type == ControlEventType::Rotate)
  {
    sendInputEvent("volume", volumeEvent.delta);
  }

  const ControlEvent menuEvent = menuEncoder.update(now);
  if (menuEvent.type == ControlEventType::Rotate)
  {
    sendInputEvent("menu_rotate", menuEvent.delta);
  }
  else if (menuEvent.type == ControlEventType::Press)
  {
    sendInputEvent("menu_press");
  }

  const bool separatePowerPressed = isAssigned(POWER_BUTTON_PIN) && digitalRead(POWER_BUTTON_PIN) == LOW;
  updatePowerButton(now, volumeEncoder.buttonPressed() || separatePowerPressed);
}
