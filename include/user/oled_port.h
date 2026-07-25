#ifndef TISMARTCAR_OLED_PORT_H
#define TISMARTCAR_OLED_PORT_H

#include "oled_font.h"
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief OLED 绘制颜色模式。
 *
 * OLED_COLOR_NORMAL 表示正常点亮像素；OLED_COLOR_REVERSED 表示反色绘制，
 * 常用于擦除、反白文字或局部反显效果。
 */
typedef enum {
  OLED_COLOR_NORMAL = 0,
  OLED_COLOR_REVERSED
} OLED_ColorMode;

/**
 * @brief 初始化 OLED 屏幕。
 *
 * 需要先确保 SysConfig 已经初始化 I2C 引脚和 I2C 外设。
 * 当前工程 OLED 使用 I2C：SDA -> PA28，SCL -> PA31。
 */
void OLED_Init(void);

/** @brief 打开 OLED 显示。 */
void OLED_DisPlay_On(void);

/** @brief 关闭 OLED 显示，不清空显存。 */
void OLED_DisPlay_Off(void);

/**
 * @brief 清空软件显存，开始准备新一帧画面。
 *
 * 调用这个函数后，需要重新绘制文字/图形，然后调用 OLED_ShowFrame() 刷到屏幕。
 */
void OLED_NewFrame(void);

/**
 * @brief 把当前软件显存整帧刷新到 OLED 屏幕。
 */
void OLED_ShowFrame(void);

/**
 * @brief 设置单个像素点。
 *
 * @param x 横坐标，范围通常是 0~127。
 * @param y 纵坐标，范围通常是 0~63。
 * @param color 绘制颜色模式，见 OLED_ColorMode。
 */
void OLED_SetPixel(uint8_t x, uint8_t y, OLED_ColorMode color);

/** @brief 画直线，从 (x1,y1) 到 (x2,y2)。 */
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, OLED_ColorMode color);

/** @brief 画空心矩形，x/y 是左上角，w/h 是宽高。 */
void OLED_DrawRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, OLED_ColorMode color);

/** @brief 画实心矩形，x/y 是左上角，w/h 是宽高。 */
void OLED_DrawFilledRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, OLED_ColorMode color);

/** @brief 画空心三角形，三个点分别是 (x1,y1)、(x2,y2)、(x3,y3)。 */
void OLED_DrawTriangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t x3, uint8_t y3, OLED_ColorMode color);

/** @brief 画实心三角形，三个点分别是 (x1,y1)、(x2,y2)、(x3,y3)。 */
void OLED_DrawFilledTriangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t x3, uint8_t y3, OLED_ColorMode color);

/** @brief 画空心圆，x/y 是圆心，r 是半径。 */
void OLED_DrawCircle(uint8_t x, uint8_t y, uint8_t r, OLED_ColorMode color);

/** @brief 画实心圆，x/y 是圆心，r 是半径。 */
void OLED_DrawFilledCircle(uint8_t x, uint8_t y, uint8_t r, OLED_ColorMode color);

/** @brief 画椭圆，x/y 是中心点，a 是横向半轴，b 是纵向半轴。 */
void OLED_DrawEllipse(uint8_t x, uint8_t y, uint8_t a, uint8_t b, OLED_ColorMode color);

/**
 * @brief 显示图片。
 *
 * @param x 图片左上角横坐标。
 * @param y 图片左上角纵坐标。
 * @param img 图片结构体指针，见 Image。
 * @param color 绘制颜色模式。
 */
void OLED_DrawImage(uint8_t x, uint8_t y, const Image *img, OLED_ColorMode color);

/**
 * @brief 显示一个 ASCII 字符。
 *
 * @param x 字符左上角横坐标。
 * @param y 字符左上角纵坐标。
 * @param ch 要显示的字符。
 * @param font ASCII 字体，例如 afont8x6 / afont16x8。
 * @param color 绘制颜色模式。
 */
void OLED_PrintASCIIChar(uint8_t x, uint8_t y, char ch, const ASCIIFont *font, OLED_ColorMode color);

/**
 * @brief 显示 ASCII 字符串。
 *
 * 适合显示英文、数字、符号，例如速度、距离、PID 数值。
 */
void OLED_PrintASCIIString(uint8_t x, uint8_t y, const char *str, const ASCIIFont *font, OLED_ColorMode color);

/**
 * @brief 显示字符串，支持 Font 字库里包含的中文字符，也可回退显示 ASCII。
 *
 * @param x 字符串左上角横坐标。
 * @param y 字符串左上角纵坐标。
 * @param str UTF-8 字符串。
 * @param font 中文字体结构体，例如 font16x16。
 * @param color 绘制颜色模式。
 */
void OLED_PrintString(uint8_t x, uint8_t y, const char *str, const Font *font, OLED_ColorMode color);

#ifdef __cplusplus
}
#endif

#endif // TISMARTCAR_OLED_PORT_H
