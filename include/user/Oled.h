#ifndef TISMARTCAR_OLED_H
#define TISMARTCAR_OLED_H

#include "Base.h"
#include "oled_port.h"

/*
 * SSD1306 OLED 面向 C++ 的封装。
 * 当前 OLED 使用 SysConfig 中的 I2C_0，SDA PA28，SCL PA31。
 * 绘图函数一般先写入显存缓冲，最后调用 show() 刷新到屏幕。
 */
class Oled : public Base {
public:
    // 初始化 OLED 控制器并清屏。
    static void init();

    // 预留扩展入口，当前为空。
    static void inject();

    // 打开 OLED 显示输出。
    static void displayOn();

    // 关闭 OLED 显示输出，显存内容不一定被清除。
    static void displayOff();

    // 清空显存缓冲区；需要调用 show() 后屏幕才会实际刷新。
    static void clear();

    // 将当前显存缓冲区发送到 OLED 屏幕。
    static void show();

    // 设置单个像素点。x/y 为屏幕坐标，color 为正常/反色模式。
    static void setPixel(uint8_t x, uint8_t y, OLED_ColorMode color = OLED_COLOR_NORMAL);

    // 绘制直线。
    static void drawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, OLED_ColorMode color = OLED_COLOR_NORMAL);

    // 绘制空心矩形。
    static void drawRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, OLED_ColorMode color = OLED_COLOR_NORMAL);

    // 绘制实心矩形。
    static void drawFilledRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, OLED_ColorMode color = OLED_COLOR_NORMAL);

    // 绘制空心圆。
    static void drawCircle(uint8_t x, uint8_t y, uint8_t r, OLED_ColorMode color = OLED_COLOR_NORMAL);

    // 绘制实心圆。
    static void drawFilledCircle(uint8_t x, uint8_t y, uint8_t r, OLED_ColorMode color = OLED_COLOR_NORMAL);

    // 绘制图片。image 指向 oled_font.h 中 Image 结构体描述的位图数据。
    static void drawImage(uint8_t x, uint8_t y, const Image *image, OLED_ColorMode color = OLED_COLOR_NORMAL);

    // 显示单个 ASCII 字符。font 使用 afont8x6/afont12x6/afont16x8/afont24x12 等。
    static void printAsciiChar(uint8_t x, uint8_t y, char ch, const ASCIIFont *font, OLED_ColorMode color = OLED_COLOR_NORMAL);

    // 显示 ASCII 字符串。
    static void printAscii(uint8_t x, uint8_t y, const char *str, const ASCIIFont *font, OLED_ColorMode color = OLED_COLOR_NORMAL);

    // 显示字符串，支持 Font 字库中的中文和缺省 ASCII 字体。
    static void print(uint8_t x, uint8_t y, const char *str, const Font *font, OLED_ColorMode color = OLED_COLOR_NORMAL);
};

#endif // TISMARTCAR_OLED_H
