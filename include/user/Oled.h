#ifndef TISMARTCAR_OLED_H
#define TISMARTCAR_OLED_H

#include "Base.h"
#include "oled_port.h"

class Oled : public Base {
public:
    static void init();
    static void inject();

    static void displayOn();
    static void displayOff();
    static void clear();
    static void show();

    static void setPixel(uint8_t x, uint8_t y, OLED_ColorMode color = OLED_COLOR_NORMAL);
    static void drawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, OLED_ColorMode color = OLED_COLOR_NORMAL);
    static void drawRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, OLED_ColorMode color = OLED_COLOR_NORMAL);
    static void drawFilledRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, OLED_ColorMode color = OLED_COLOR_NORMAL);
    static void drawCircle(uint8_t x, uint8_t y, uint8_t r, OLED_ColorMode color = OLED_COLOR_NORMAL);
    static void drawFilledCircle(uint8_t x, uint8_t y, uint8_t r, OLED_ColorMode color = OLED_COLOR_NORMAL);
    static void drawImage(uint8_t x, uint8_t y, const Image *image, OLED_ColorMode color = OLED_COLOR_NORMAL);

    static void printAsciiChar(uint8_t x, uint8_t y, char ch, const ASCIIFont *font, OLED_ColorMode color = OLED_COLOR_NORMAL);
    static void printAscii(uint8_t x, uint8_t y, const char *str, const ASCIIFont *font, OLED_ColorMode color = OLED_COLOR_NORMAL);
    static void print(uint8_t x, uint8_t y, const char *str, const Font *font, OLED_ColorMode color = OLED_COLOR_NORMAL);
};

#endif // TISMARTCAR_OLED_H