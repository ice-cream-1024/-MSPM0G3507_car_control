#include "Oled.h"

void Oled::init()
{
    OLED_Init();
}

void Oled::inject()
{
}

void Oled::displayOn()
{
    OLED_DisPlay_On();
}

void Oled::displayOff()
{
    OLED_DisPlay_Off();
}

void Oled::clear()
{
    OLED_NewFrame();
}

void Oled::show()
{
    OLED_ShowFrame();
}

void Oled::setPixel(uint8_t x, uint8_t y, OLED_ColorMode color)
{
    OLED_SetPixel(x, y, color);
}

void Oled::drawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, OLED_ColorMode color)
{
    OLED_DrawLine(x1, y1, x2, y2, color);
}

void Oled::drawRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, OLED_ColorMode color)
{
    OLED_DrawRectangle(x, y, w, h, color);
}

void Oled::drawFilledRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, OLED_ColorMode color)
{
    OLED_DrawFilledRectangle(x, y, w, h, color);
}

void Oled::drawCircle(uint8_t x, uint8_t y, uint8_t r, OLED_ColorMode color)
{
    OLED_DrawCircle(x, y, r, color);
}

void Oled::drawFilledCircle(uint8_t x, uint8_t y, uint8_t r, OLED_ColorMode color)
{
    OLED_DrawFilledCircle(x, y, r, color);
}

void Oled::drawImage(uint8_t x, uint8_t y, const Image *image, OLED_ColorMode color)
{
    OLED_DrawImage(x, y, image, color);
}

void Oled::printAsciiChar(uint8_t x, uint8_t y, char ch, const ASCIIFont *font, OLED_ColorMode color)
{
    OLED_PrintASCIIChar(x, y, ch, font, color);
}

void Oled::printAscii(uint8_t x, uint8_t y, const char *str, const ASCIIFont *font, OLED_ColorMode color)
{
    OLED_PrintASCIIString(x, y, str, font, color);
}

void Oled::print(uint8_t x, uint8_t y, const char *str, const Font *font, OLED_ColorMode color)
{
    OLED_PrintString(x, y, str, font, color);
}