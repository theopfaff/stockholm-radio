#include <Arduino.h>
#include <esp32-hal-rmt.h>

namespace
{
constexpr uint32_t SERIAL_BAUD = 115200;
constexpr uint32_t BUTTON_DEBOUNCE_MS = 30;
constexpr uint8_t ONBOARD_RGB_DATA_PIN = 8;

enum class QuadratureStepMode : uint8_t
{
  HALF_STEP,
  FULL_STEP,
};

// The STEC11B01 has 15 pulses and 30 detents per revolution. One detent is
// therefore half a quadrature cycle, so HALF_STEP prints once per detent.
constexpr QuadratureStepMode ENCODER_STEP_MODE = QuadratureStepMode::HALF_STEP;

// Flip either value if the reported direction does not match the knob.
constexpr bool VOLUME_DIRECTION_INVERTED = false;
constexpr bool MENU_DIRECTION_INVERTED = false;

struct EncoderConfig
{
  uint8_t number;
  uint8_t pinA;
  uint8_t pinB;
  uint8_t buttonPin;
  bool directionInverted;
};

constexpr EncoderConfig ENCODER_CONFIGS[] = {
    {1, 4, 5, 6, VOLUME_DIRECTION_INVERTED},
    {2, 7, 8, 9, MENU_DIRECTION_INVERTED},
};

constexpr size_t ENCODER_COUNT = sizeof(ENCODER_CONFIGS) / sizeof(ENCODER_CONFIGS[0]);
constexpr int8_t TRANSITIONS_PER_OUTPUT =
    ENCODER_STEP_MODE == QuadratureStepMode::HALF_STEP ? 2 : 4;

class DebouncedInput
{
public:
  void begin(uint8_t pin, uint32_t nowMs)
  {
    pin_ = pin;
    pinMode(pin_, INPUT_PULLUP);

    const bool pressed = digitalRead(pin_) == LOW;
    rawPressed_ = pressed;
    stablePressed_ = pressed;
    rawChangedAtMs_ = nowMs;
  }

  // Returns true exactly once for a debounced press or release.
  bool update(uint32_t nowMs, bool &pressed)
  {
    const bool currentRawPressed = digitalRead(pin_) == LOW;

    if (currentRawPressed != rawPressed_)
    {
      rawPressed_ = currentRawPressed;
      rawChangedAtMs_ = nowMs;
    }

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
  uint8_t pin_ = 0;
  bool rawPressed_ = false;
  bool stablePressed_ = false;
  uint32_t rawChangedAtMs_ = 0;
};

class QuadratureEncoder
{
public:
  void begin(const EncoderConfig &config, uint32_t nowMs)
  {
    config_ = &config;
    pinMode(config_->pinA, INPUT_PULLUP);
    pinMode(config_->pinB, INPUT_PULLUP);
    button_.begin(config_->buttonPin, nowMs);

    previousState_ = readState();
    transitionAccumulator_ = 0;
  }

  // Returns -1/1 once the configured number of valid quadrature transitions
  // has completed, otherwise 0. Both A and B participate in every decision.
  int8_t updateRotation()
  {
    const uint8_t currentState = readState();
    if (currentState == previousState_)
    {
      return 0;
    }

    // Indexed by previous AB (high bits) and current AB (low bits).
    // Opposite corners (both contacts changed at once) are invalid and map to 0.
    static constexpr int8_t TRANSITION_TABLE[16] = {
        0, 1, -1, 0,
        -1, 0, 0, 1,
        1, 0, 0, -1,
        0, -1, 1, 0,
    };

    const int8_t transition =
        TRANSITION_TABLE[(previousState_ << 2U) | currentState];
    previousState_ = currentState;

    if (transition == 0)
    {
      // Do not combine transitions across an electrically invalid jump.
      transitionAccumulator_ = 0;
      return 0;
    }

    transitionAccumulator_ += transition;

    int8_t direction = 0;
    if (transitionAccumulator_ >= TRANSITIONS_PER_OUTPUT)
    {
      transitionAccumulator_ -= TRANSITIONS_PER_OUTPUT;
      direction = 1;
    }
    else if (transitionAccumulator_ <= -TRANSITIONS_PER_OUTPUT)
    {
      transitionAccumulator_ += TRANSITIONS_PER_OUTPUT;
      direction = -1;
    }

    if (config_->directionInverted)
    {
      direction = -direction;
    }
    return direction;
  }

  bool updateButton(uint32_t nowMs, bool &pressed)
  {
    return button_.update(nowMs, pressed);
  }

private:
  uint8_t readState() const
  {
    const uint8_t a = digitalRead(config_->pinA) == HIGH ? 1U : 0U;
    const uint8_t b = digitalRead(config_->pinB) == HIGH ? 1U : 0U;
    return static_cast<uint8_t>((a << 1U) | b);
  }

  const EncoderConfig *config_ = nullptr;
  DebouncedInput button_;
  uint8_t previousState_ = 0;
  int8_t transitionAccumulator_ = 0;
};

QuadratureEncoder encoders[ENCODER_COUNT];

void disableOnboardRgbLed()
{
  // GPIO8 also feeds the onboard WS2812-compatible RGB LED. Transmit black,
  // leave enough low time for the LED to latch it, then release the RMT
  // peripheral before GPIO8 becomes encoder 2's INPUT_PULLUP channel B.
  rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
  delayMicroseconds(100);
  rmtDeinit(ONBOARD_RGB_DATA_PIN);
}

void printRotationEventTo(Print &output, const EncoderConfig &config, int8_t direction)
{
  output.print(F("Drehgeber "));
  output.print(config.number);
  output.println(direction > 0 ? F(": rechts") : F(": links"));
}

void printRotationEvent(const EncoderConfig &config, int8_t direction)
{
  printRotationEventTo(Serial, config, direction);
  printRotationEventTo(Serial0, config, direction);
}

void printButtonEventTo(Print &output, const EncoderConfig &config, bool pressed)
{
  output.print(F("Drehgeber "));
  output.print(config.number);
  output.println(pressed ? F(": Taster gedrueckt") : F(": Taster losgelassen"));
}

void printButtonEvent(const EncoderConfig &config, bool pressed)
{
  printButtonEventTo(Serial, config, pressed);
  printButtonEventTo(Serial0, config, pressed);
}

void printStartupMessage()
{
  Serial.println(F("Control-ESP gestartet"));
  Serial0.println(F("Control-ESP gestartet"));
}
} // namespace

void setup()
{
  Serial.begin(SERIAL_BAUD);
  Serial0.begin(SERIAL_BAUD);

  disableOnboardRgbLed();

  const uint32_t nowMs = millis();
  for (size_t index = 0; index < ENCODER_COUNT; ++index)
  {
    encoders[index].begin(ENCODER_CONFIGS[index], nowMs);
  }

  printStartupMessage();
}

void loop()
{
  const uint32_t nowMs = millis();

  // There is deliberately no delay: frequent polling preserves fast turns.
  for (size_t index = 0; index < ENCODER_COUNT; ++index)
  {
    const int8_t direction = encoders[index].updateRotation();
    if (direction != 0)
    {
      printRotationEvent(ENCODER_CONFIGS[index], direction);
    }

    bool pressed = false;
    if (encoders[index].updateButton(nowMs, pressed))
    {
      printButtonEvent(ENCODER_CONFIGS[index], pressed);
    }
  }
}
