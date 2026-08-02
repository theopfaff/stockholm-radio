#include "display_menu.h"

#include "display_config.h"

#include <ArduinoJson.h>
#include <Fonts/FreeMonoBold18pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSerifBold18pt7b.h>
#include <Fonts/FreeSerifBold12pt7b.h>
#include <Fonts/TomThumb.h>
#include <cstring>

namespace
{
static constexpr int16_t CONTENT_X = VISIBLE_X + 12;
static constexpr int16_t CONTENT_Y = VISIBLE_Y + 18;
static constexpr int16_t CONTENT_WIDTH = VISIBLE_WIDTH - 24;
static constexpr int16_t CONTENT_HEIGHT = VISIBLE_HEIGHT - 36;
static constexpr uint8_t MAX_VISIBLE_MENU_ITEMS = 6;

void drawTextLine(const char *text, int16_t x, int16_t y)
{
  display.setCursor(x, y);
  display.print(text);
}

void drawTextWithin(const char *text, int16_t x, int16_t y, int16_t maxWidth)
{
  if (text == nullptr)
  {
    return;
  }

  char original[96];
  strncpy(original, text, sizeof(original) - 1);
  original[sizeof(original) - 1] = '\0';
  char clipped[96];
  strcpy(clipped, original);

  int16_t textX;
  int16_t textY;
  uint16_t textWidth;
  uint16_t textHeight;
  display.getTextBounds(clipped, 0, 0, &textX, &textY, &textWidth, &textHeight);
  if (textWidth <= static_cast<uint16_t>(maxWidth))
  {
    drawTextLine(clipped, x, y);
    return;
  }

  const size_t length = strlen(original);
  for (size_t keep = length; keep > 0; --keep)
  {
    if (keep + 3 >= sizeof(clipped))
    {
      continue;
    }
    memcpy(clipped, original, keep);
    strcpy(clipped + keep, "...");
    display.getTextBounds(clipped, 0, 0, &textX, &textY, &textWidth, &textHeight);
    if (textWidth <= static_cast<uint16_t>(maxWidth))
    {
      drawTextLine(clipped, x, y);
      return;
    }
  }
  drawTextLine("...", x, y);
}

void drawLabeledSample(const char *label, const char *sample, const GFXfont *font, int16_t y)
{
  display.setFont(&TomThumb);
  display.setTextColor(GxEPD_BLACK);
  drawTextLine(label, CONTENT_X, y - 28);
  display.setFont(font);
  drawTextLine(sample, CONTENT_X, y);
}

void clearDisplay()
{
  display.fillScreen(GxEPD_WHITE);
  display.drawRect(VISIBLE_X, VISIBLE_Y, VISIBLE_WIDTH, VISIBLE_HEIGHT, GxEPD_BLACK);
}

void drawVolumeBar(int volume, int16_t x, int16_t y, int16_t width)
{
  const int clamped = constrain(volume, 0, 100);
  display.drawRect(x, y, width, 14, GxEPD_BLACK);
  display.fillRect(x + 2, y + 2, (width - 4) * clamped / 100, 10, GxEPD_BLACK);
}

void drawSectionLabel(const char *text, int16_t x, int16_t y)
{
  display.setFont(&TomThumb);
  display.setTextColor(GxEPD_BLACK);
  drawTextLine(text, x, y);
}

void drawCenteredText(const char *text, int16_t centerX, int16_t baselineY)
{
  int16_t textX;
  int16_t textY;
  uint16_t textWidth;
  uint16_t textHeight;
  display.getTextBounds(text, 0, 0, &textX, &textY, &textWidth, &textHeight);
  drawTextLine(text, centerX - static_cast<int16_t>(textWidth / 2), baselineY);
}

void drawNowPlaying(const char *title, const char *subtitle, int volume, const char *status)
{
  setDisplayCoordinates();
  display.setFullWindow();
  display.firstPage();
  do
  {
    clearDisplay();

    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeSansBold18pt7b);
    drawTextWithin(title, CONTENT_X, CONTENT_Y + 46, CONTENT_WIDTH);

    display.setFont(&FreeSansBold12pt7b);
    drawTextWithin(subtitle, CONTENT_X, CONTENT_Y + 100, CONTENT_WIDTH);
    drawTextWithin(status, CONTENT_X, VISIBLE_Y + VISIBLE_HEIGHT - 18, CONTENT_WIDTH);
    drawTextLine("VOL", CONTENT_X, CONTENT_Y + 160);
    drawVolumeBar(volume, CONTENT_X + 72, CONTENT_Y + 141, CONTENT_WIDTH - 90);
  } while (display.nextPage());
}

void drawMenu(JsonArrayConst items, const char *title, int selected, int volume, const char *status)
{
  setDisplayCoordinates();
  display.setFullWindow();
  display.firstPage();
  do
  {
    clearDisplay();

    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeSansBold18pt7b);
    drawTextWithin(title, CONTENT_X, CONTENT_Y + 38, CONTENT_WIDTH);

    display.setFont(&FreeSansBold12pt7b);
    int16_t y = CONTENT_Y + 92;
    const int itemCount = items.size();
    const int clampedSelected = constrain(selected, 0, itemCount > 0 ? itemCount - 1 : 0);
    const int firstItem = clampedSelected >= MAX_VISIBLE_MENU_ITEMS ? clampedSelected - MAX_VISIBLE_MENU_ITEMS + 1 : 0;
    int index = 0;
    uint8_t visibleItems = 0;
    for (JsonVariantConst item : items)
    {
      if (index++ < firstItem)
      {
        continue;
      }
      if (visibleItems >= MAX_VISIBLE_MENU_ITEMS)
      {
        break;
      }

      if (index - 1 == clampedSelected)
      {
        display.fillRect(CONTENT_X, y - 24, CONTENT_WIDTH, 34, GxEPD_BLACK);
        display.setTextColor(GxEPD_WHITE);
      }
      else
      {
        display.setTextColor(GxEPD_BLACK);
      }

      drawTextWithin(item.as<const char *>() ? item.as<const char *>() : "", CONTENT_X + 8, y, CONTENT_WIDTH - 16);
      y += 44;
      ++visibleItems;
    }

    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeSansBold12pt7b);
    drawTextWithin(status, CONTENT_X, VISIBLE_Y + VISIBLE_HEIGHT - 18, CONTENT_WIDTH - 220);
    drawVolumeBar(volume, VISIBLE_X + VISIBLE_WIDTH - 210, VISIBLE_Y + VISIBLE_HEIGHT - 36, 190);
  } while (display.nextPage());
}
} // namespace

void showWaitingForPi()
{
  setDisplayCoordinates();
  display.setFullWindow();
  display.firstPage();
  do
  {
    clearDisplay();
    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeSansBold18pt7b);
    drawCenteredText("RADIO", VISIBLE_X + VISIBLE_WIDTH / 2, VISIBLE_Y + 150);
    display.setFont(&FreeSansBold12pt7b);
    drawCenteredText("Warte auf Raspberry Pi", VISIBLE_X + VISIBLE_WIDTH / 2, VISIBLE_Y + 215);
    display.setFont(&TomThumb);
    drawCenteredText("Display bereit", VISIBLE_X + VISIBLE_WIDTH / 2, VISIBLE_Y + 250);
  } while (display.nextPage());
}

void showTextTest()
{
  drawNowPlaying("E-Ink Display", "Texttest", 40, "Bereit");
}

bool showDisplayJson(const String &jsonLine)
{
  StaticJsonDocument<1024> doc;
  const DeserializationError error = deserializeJson(doc, jsonLine);
  if (error)
  {
    Serial.print("JSON Fehler: ");
    Serial.println(error.c_str());
    return false;
  }

  if (doc["type"] != "display")
  {
    Serial.println("JSON ignoriert: type ist nicht display.");
    return false;
  }

  const char *screen = doc["screen"] | "status";
  const char *title = doc["title"] | "";
  const char *subtitle = doc["subtitle"] | "";
  const char *status = doc["status"] | "";
  const int volume = doc["volume"] | 0;

  if (strcmp(screen, "now_playing") == 0 || strcmp(screen, "status") == 0)
  {
    drawNowPlaying(title, subtitle, volume, status);
    return true;
  }

  if (strcmp(screen, "menu") == 0)
  {
    JsonArrayConst items = doc["items"].as<JsonArrayConst>();
    const int selected = doc["selected"] | 0;
    drawMenu(items, title, selected, volume, status);
    return true;
  }

  Serial.print("Unbekannter display screen: ");
  Serial.println(screen);
  return false;
}

void showFontDemo12()
{
  setDisplayCoordinates();
  display.setFullWindow();
  display.firstPage();
  do
  {
    clearDisplay();
    drawLabeledSample("FreeSansBold12pt", "Deutschlandfunk", &FreeSansBold12pt7b, CONTENT_Y + 62);
    drawLabeledSample("FreeMonoBold12pt", "Deutschlandfunk", &FreeMonoBold12pt7b, CONTENT_Y + 160);
    drawLabeledSample("FreeSerifBold12pt", "Deutschlandfunk", &FreeSerifBold12pt7b, CONTENT_Y + 258);
    display.setFont(&TomThumb);
    drawTextLine("FONT_DEMO_12", CONTENT_X, VISIBLE_Y + VISIBLE_HEIGHT - 14);
  } while (display.nextPage());
}

void showFontDemo18()
{
  setDisplayCoordinates();
  display.setFullWindow();
  display.firstPage();
  do
  {
    clearDisplay();
    drawLabeledSample("FreeSansBold18pt", "Sender", &FreeSansBold18pt7b, CONTENT_Y + 76);
    drawLabeledSample("FreeMonoBold18pt", "Sender", &FreeMonoBold18pt7b, CONTENT_Y + 184);
    drawLabeledSample("FreeSerifBold18pt", "Sender", &FreeSerifBold18pt7b, CONTENT_Y + 292);
    display.setFont(&TomThumb);
    drawTextLine("FONT_DEMO_18", CONTENT_X, VISIBLE_Y + VISIBLE_HEIGHT - 14);
  } while (display.nextPage());
}

void showLargeMenuDemo()
{
  StaticJsonDocument<512> doc;
  doc["type"] = "display";
  doc["screen"] = "menu";
  doc["title"] = "Sender";
  doc["selected"] = 1;
  doc["volume"] = 55;
  doc["status"] = "Grosse Menueschrift";
  JsonArray items = doc.createNestedArray("items");
  items.add("Deutschlandfunk");
  items.add("BBC Radio");
  items.add("Jazz Radio");
  items.add("Lokaler Stream");
  items.add("Bluetooth");
  drawMenu(
      doc["items"].as<JsonArrayConst>(),
      doc["title"].as<const char *>(),
      doc["selected"].as<int>(),
      doc["volume"].as<int>(),
      doc["status"].as<const char *>());
}

void showHomeDemo()
{
  setDisplayCoordinates();
  display.setFullWindow();
  display.firstPage();
  do
  {
    clearDisplay();

    const int16_t headerY = VISIBLE_Y + 34;
    const int16_t leftX = CONTENT_X + 8;
    const int16_t rightX = VISIBLE_X + VISIBLE_WIDTH - 250;

    display.fillRect(VISIBLE_X, VISIBLE_Y, VISIBLE_WIDTH, 42, GxEPD_BLACK);
    display.setTextColor(GxEPD_WHITE);
    display.setFont(&FreeSansBold12pt7b);
    drawTextLine("RADIO", leftX, headerY);
    drawTextLine("14:32", rightX + 138, headerY);

    display.setTextColor(GxEPD_BLACK);
    drawSectionLabel("AKTUELL", leftX, CONTENT_Y + 72);
    display.setFont(&FreeSansBold18pt7b);
    drawTextLine("Deutschlandfunk", leftX, CONTENT_Y + 112);

    display.setFont(&FreeSansBold12pt7b);
    drawTextLine("Nachrichten und Kultur", leftX, CONTENT_Y + 158);
    drawTextLine("Internetradio", leftX, CONTENT_Y + 206);

    display.drawLine(leftX, CONTENT_Y + 232, rightX - 26, CONTENT_Y + 232, GxEPD_BLACK);
    drawSectionLabel("LAUTSTAERKE", leftX, CONTENT_Y + 264);
    display.setFont(&FreeSansBold12pt7b);
    drawTextLine("65", leftX, CONTENT_Y + 300);
    drawVolumeBar(65, leftX + 62, CONTENT_Y + 279, rightX - leftX - 98);

    display.drawLine(rightX - 18, VISIBLE_Y + 56, rightX - 18, VISIBLE_Y + VISIBLE_HEIGHT - 28, GxEPD_BLACK);
    drawSectionLabel("MENUE", rightX, CONTENT_Y + 72);
    display.setFont(&FreeSansBold12pt7b);
    drawTextLine("> Sender", rightX, CONTENT_Y + 114);
    drawTextLine("  Quelle", rightX, CONTENT_Y + 158);
    drawTextLine("  Favoriten", rightX, CONTENT_Y + 202);
    drawTextLine("  System", rightX, CONTENT_Y + 246);

    display.setFont(&TomThumb);
    drawTextLine("Drehen: Auswahl   Druecken: Start", leftX, VISIBLE_Y + VISIBLE_HEIGHT - 14);
  } while (display.nextPage());
}
