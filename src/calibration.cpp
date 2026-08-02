#include "calibration.h"

#include "display_config.h"

#include <Fonts/FreeMonoBold12pt7b.h>
#include <Fonts/TomThumb.h>

namespace
{
int16_t atLeast(int16_t value, int16_t lower)
{
  return value < lower ? lower : value;
}

int16_t atMost(int16_t value, int16_t upper)
{
  return value > upper ? upper : value;
}

void drawCenteredText(const char *text, int16_t centerX, int16_t centerY)
{
  int16_t textX;
  int16_t textY;
  uint16_t textWidth;
  uint16_t textHeight;
  display.getTextBounds(text, 0, 0, &textX, &textY, &textWidth, &textHeight);
  display.setCursor(centerX - textWidth / 2, centerY + textHeight / 2);
  display.print(text);
}

void drawHatchedRect(int16_t x, int16_t y, int16_t w, int16_t h)
{
  if (w <= 0 || h <= 0)
  {
    return;
  }

  display.drawRect(x, y, w, h, GxEPD_BLACK);
  for (int16_t offset = -h; offset < w; offset += 8)
  {
    const int16_t x0 = x + atLeast(offset, 0);
    const int16_t y0 = y + atLeast(-offset, 0);
    const int16_t x1 = atMost(x + offset + h - 1, x + w - 1);
    const int16_t y1 = atMost(y + h - 1 - atLeast(offset, 0), y + h - 1);
    if (x0 <= x1 && y0 <= y1)
    {
      display.drawLine(x0, y0, x1, y1, GxEPD_BLACK);
    }
  }
}

void drawCalibrationGrid()
{
  display.drawRect(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT, GxEPD_BLACK);

  for (int16_t x = 0; x < DISPLAY_WIDTH; x += 10)
  {
    const bool major = (x % 50) == 0;
    display.drawLine(x, 0, x, DISPLAY_HEIGHT - 1, GxEPD_BLACK);
    if (major && x + 1 < DISPLAY_WIDTH)
    {
      display.drawLine(x + 1, 0, x + 1, DISPLAY_HEIGHT - 1, GxEPD_BLACK);
    }
  }

  for (int16_t y = 0; y < DISPLAY_HEIGHT; y += 10)
  {
    const bool major = (y % 50) == 0;
    display.drawLine(0, y, DISPLAY_WIDTH - 1, y, GxEPD_BLACK);
    if (major && y + 1 < DISPLAY_HEIGHT)
    {
      display.drawLine(0, y + 1, DISPLAY_WIDTH - 1, y + 1, GxEPD_BLACK);
    }
  }

  display.drawLine(DISPLAY_WIDTH / 2, 0, DISPLAY_WIDTH / 2, DISPLAY_HEIGHT - 1, GxEPD_BLACK);
  display.drawLine(DISPLAY_WIDTH / 2 + 1, 0, DISPLAY_WIDTH / 2 + 1, DISPLAY_HEIGHT - 1, GxEPD_BLACK);
  display.drawLine(0, DISPLAY_HEIGHT / 2, DISPLAY_WIDTH - 1, DISPLAY_HEIGHT / 2, GxEPD_BLACK);
  display.drawLine(0, DISPLAY_HEIGHT / 2 + 1, DISPLAY_WIDTH - 1, DISPLAY_HEIGHT / 2 + 1, GxEPD_BLACK);
}

void drawCalibrationLabels()
{
  display.setFont(&TomThumb);
  display.setTextColor(GxEPD_BLACK);

  char label[8];
  for (int16_t x = 0; x < DISPLAY_WIDTH; x += 50)
  {
    snprintf(label, sizeof(label), "%d", x);
    display.setCursor(atMost(x + 2, DISPLAY_WIDTH - 24), 7);
    display.print(label);
    display.setCursor(atMost(x + 2, DISPLAY_WIDTH - 24), DISPLAY_HEIGHT - 2);
    display.print(label);
  }

  for (int16_t y = 0; y < DISPLAY_HEIGHT; y += 20)
  {
    snprintf(label, sizeof(label), "%d", y);
    display.setCursor(2, atMost(y + 7, DISPLAY_HEIGHT - 2));
    display.print(label);
    display.setCursor(DISPLAY_WIDTH - 24, atMost(y + 7, DISPLAY_HEIGHT - 2));
    display.print(label);
  }
}

void drawMarkedYLine(int16_t y)
{
  display.drawLine(0, y, DISPLAY_WIDTH - 1, y, GxEPD_BLACK);
  if (y + 1 < DISPLAY_HEIGHT)
  {
    display.drawLine(0, y + 1, DISPLAY_WIDTH - 1, y + 1, GxEPD_BLACK);
  }

  char label[12];
  snprintf(label, sizeof(label), "y=%d", y);
  display.setFont(&TomThumb);
  display.setTextColor(GxEPD_BLACK);
  display.setCursor(36, atLeast(y - 2, 7));
  display.print(label);
  display.setCursor(DISPLAY_WIDTH - 64, atLeast(y - 2, 7));
  display.print(label);
}
} // namespace

void showViewportCalibration()
{
  setDisplayCoordinates();
  display.setFullWindow();
  display.firstPage();
  do
  {
    display.fillScreen(GxEPD_WHITE);
    drawCalibrationGrid();
    drawCalibrationLabels();

    const int16_t markedYLines[] = {20, 30, 40, 50, 60, 70, 409, 419, 429, 439, 449, 459};
    for (uint8_t i = 0; i < sizeof(markedYLines) / sizeof(markedYLines[0]); ++i)
    {
      drawMarkedYLine(markedYLines[i]);
    }

    display.drawRect(VISIBLE_X, VISIBLE_Y, VISIBLE_WIDTH, VISIBLE_HEIGHT, GxEPD_BLACK);
    display.drawRect(VISIBLE_X + 2, VISIBLE_Y + 2, VISIBLE_WIDTH - 4, VISIBLE_HEIGHT - 4, GxEPD_BLACK);

    display.setFont(&FreeMonoBold12pt7b);
    display.setTextColor(GxEPD_BLACK);
    drawCenteredText("800x480 VIEWPORT CALIBRATION", DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2);
  } while (display.nextPage());
}

void showHorizontalStripCalibration()
{
  setDisplayCoordinates();
  display.setFullWindow();
  display.firstPage();
  do
  {
    display.fillScreen(GxEPD_WHITE);
    display.setFont(&TomThumb);

    for (int16_t y = 0; y < DISPLAY_HEIGHT; y += 10)
    {
      const uint8_t pattern = (y / 10) % 3;
      if (pattern == 0)
      {
        display.fillRect(0, y, DISPLAY_WIDTH, 10, GxEPD_BLACK);
        display.setTextColor(GxEPD_WHITE);
      }
      else
      {
        display.setTextColor(GxEPD_BLACK);
        if (pattern == 2)
        {
          for (int16_t x = -10; x < DISPLAY_WIDTH; x += 8)
          {
            display.drawLine(x, y + 9, x + 9, y, GxEPD_BLACK);
          }
        }
      }

      char label[8];
      snprintf(label, sizeof(label), "%d", y);
      display.setCursor(2, y + 8);
      display.print(label);
      display.setCursor(DISPLAY_WIDTH - 24, y + 8);
      display.print(label);
    }
  } while (display.nextPage());
}

void showVerticalStripCalibration()
{
  setDisplayCoordinates();
  display.setFullWindow();
  display.firstPage();
  do
  {
    display.fillScreen(GxEPD_WHITE);
    display.setFont(&TomThumb);

    for (int16_t x = 0; x < DISPLAY_WIDTH; x += 10)
    {
      const uint8_t pattern = (x / 10) % 3;
      if (pattern == 0)
      {
        display.fillRect(x, 0, 10, DISPLAY_HEIGHT, GxEPD_BLACK);
        display.setTextColor(GxEPD_WHITE);
      }
      else
      {
        display.setTextColor(GxEPD_BLACK);
        if (pattern == 2)
        {
          for (int16_t y = -10; y < DISPLAY_HEIGHT; y += 8)
          {
            display.drawLine(x, y + 9, x + 9, y, GxEPD_BLACK);
          }
        }
      }

      char label[8];
      snprintf(label, sizeof(label), "%d", x);
      display.setCursor(x + 1, 8);
      display.print(label);
      display.setCursor(x + 1, DISPLAY_HEIGHT - 2);
      display.print(label);
    }
  } while (display.nextPage());
}

void showVisibleAreaTest()
{
  setDisplayCoordinates();
  display.setFullWindow();
  display.firstPage();
  do
  {
    display.fillScreen(GxEPD_WHITE);

    drawHatchedRect(0, 0, DISPLAY_WIDTH, VISIBLE_Y);
    drawHatchedRect(0, VISIBLE_Y + VISIBLE_HEIGHT, DISPLAY_WIDTH, DISPLAY_HEIGHT - VISIBLE_Y - VISIBLE_HEIGHT);
    drawHatchedRect(0, VISIBLE_Y, VISIBLE_X, VISIBLE_HEIGHT);
    drawHatchedRect(VISIBLE_X + VISIBLE_WIDTH, VISIBLE_Y, DISPLAY_WIDTH - VISIBLE_X - VISIBLE_WIDTH, VISIBLE_HEIGHT);

    display.drawRect(VISIBLE_X, VISIBLE_Y, VISIBLE_WIDTH, VISIBLE_HEIGHT, GxEPD_BLACK);
    display.drawRect(VISIBLE_X + 2, VISIBLE_Y + 2, VISIBLE_WIDTH - 4, VISIBLE_HEIGHT - 4, GxEPD_BLACK);

    display.setFont(&FreeMonoBold12pt7b);
    display.setTextColor(GxEPD_BLACK);
    char text[48];
    snprintf(text, sizeof(text), "X=%d Y=%d W=%d H=%d", VISIBLE_X, VISIBLE_Y, VISIBLE_WIDTH, VISIBLE_HEIGHT);
    drawCenteredText(text, DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2);
  } while (display.nextPage());
}
