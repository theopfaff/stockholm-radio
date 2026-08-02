#pragma once

#include <Arduino.h>

/*
 * Pin configuration for the radio controls.
 *
 * Leave a pin at PIN_UNASSIGNED until the control is wired. This keeps the
 * firmware usable with only the display connected and prevents accidental use
 * of a GPIO whose electrical connection is not known yet.
 */
static constexpr int16_t PIN_UNASSIGNED = -1;

struct EncoderPinConfig
{
  int16_t pinA;
  int16_t pinB;
  int16_t buttonPin;
};

// First encoder: volume adjustment; holding its press requests Pi shutdown.
static constexpr EncoderPinConfig VOLUME_ENCODER_PINS = {
    PIN_UNASSIGNED,
    PIN_UNASSIGNED,
    PIN_UNASSIGNED};

// Second encoder: menu navigation and selection.
static constexpr EncoderPinConfig MENU_ENCODER_PINS = {
    PIN_UNASSIGNED,
    PIN_UNASSIGNED,
    PIN_UNASSIGNED};

// Optional separate power button and Pi-start output. Configure only after the
// respective circuit has been wired and tested.
static constexpr int16_t POWER_BUTTON_PIN = PIN_UNASSIGNED;
static constexpr int16_t PI_START_PIN = PIN_UNASSIGNED;

static constexpr bool PIN_INPUT_PULLUP = true;
