#include <Arduino.h>

namespace
{
constexpr uint32_t SERIAL_BAUD = 115200;
constexpr uint32_t BUTTON_DEBOUNCE_MS = 30;

struct ButtonConfig
{
  uint8_t number;
  uint8_t pin;
};

// All hardware assignments are kept together so they are easy to verify.
constexpr ButtonConfig BUTTON_CONFIGS[] = {
    {1, 13},
    {2, 12},
    {3, 14},
    {4, 27},
    {5, 26},
    {6, 25},
    {7, 18},
    {8, 33},
    {9, 32},
    {10, 19},
};

constexpr size_t BUTTON_COUNT = sizeof(BUTTON_CONFIGS) / sizeof(BUTTON_CONFIGS[0]);

class DebouncedButton
{
public:
  void begin(const ButtonConfig &config, uint32_t nowMs)
  {
    config_ = &config;
    pinMode(config_->pin, INPUT_PULLUP);

    const bool pressed = digitalRead(config_->pin) == LOW;
    rawPressed_ = pressed;
    stablePressed_ = pressed;
    rawChangedAtMs_ = nowMs;
  }

  // Returns true exactly once whenever the debounced state changes.
  bool update(uint32_t nowMs, bool &pressed)
  {
    const bool currentRawPressed = digitalRead(config_->pin) == LOW;

    if (currentRawPressed != rawPressed_)
    {
      rawPressed_ = currentRawPressed;
      rawChangedAtMs_ = nowMs;
    }

    // Subtraction is intentionally used so millis() overflow is harmless.
    if (stablePressed_ != rawPressed_ &&
        static_cast<uint32_t>(nowMs - rawChangedAtMs_) >= BUTTON_DEBOUNCE_MS)
    {
      stablePressed_ = rawPressed_;
      pressed = stablePressed_;
      return true;
    }

    return false;
  }

private:
  const ButtonConfig *config_ = nullptr;
  bool rawPressed_ = false;
  bool stablePressed_ = false;
  uint32_t rawChangedAtMs_ = 0;
};

DebouncedButton buttons[BUTTON_COUNT];

void printButtonEvent(const ButtonConfig &config, bool pressed)
{
  Serial.print(F("Taster "));
  Serial.print(config.number);
  Serial.print(pressed ? F(" gedrueckt (GPIO ") : F(" losgelassen (GPIO "));
  Serial.print(config.pin);
  Serial.println(F(")"));
}
} // namespace

void setup()
{
  Serial.begin(SERIAL_BAUD);

  const uint32_t nowMs = millis();
  for (size_t index = 0; index < BUTTON_COUNT; ++index)
  {
    buttons[index].begin(BUTTON_CONFIGS[index], nowMs);
  }

  Serial.println(F("Button-ESP gestartet"));
}

void loop()
{
  const uint32_t nowMs = millis();

  // Every button is checked on every pass, including simultaneous presses.
  for (size_t index = 0; index < BUTTON_COUNT; ++index)
  {
    bool pressed = false;
    if (buttons[index].update(nowMs, pressed))
    {
      printButtonEvent(BUTTON_CONFIGS[index], pressed);
    }
  }
}
