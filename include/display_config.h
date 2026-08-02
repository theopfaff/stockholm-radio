#pragma once

#include <Arduino.h>
#include <GxEPD2_BW.h>
#include <gdey/GxEPD2_750_GDEY075T7.h>

// Vorlaeufige SPI-Pinbelegung fuer das E-Ink-Display.
static constexpr uint8_t EINK_CS = 5;
static constexpr uint8_t EINK_DC = 17;
static constexpr uint8_t EINK_RST = 16;
static constexpr uint8_t EINK_BUSY = 4;

static constexpr int16_t DISPLAY_WIDTH = 800;
static constexpr int16_t DISPLAY_HEIGHT = 480;
static constexpr uint8_t DISPLAY_ROTATION = 2;

static constexpr int16_t VISIBLE_X = 0;
static constexpr int16_t VISIBLE_Y = 40;
static constexpr int16_t VISIBLE_WIDTH = 800;
static constexpr int16_t VISIBLE_HEIGHT = 420;

using EinkDisplay = GxEPD2_BW<GxEPD2_750_GDEY075T7, GxEPD2_750_GDEY075T7::HEIGHT>;

extern EinkDisplay display;

void setDisplayCoordinates();
