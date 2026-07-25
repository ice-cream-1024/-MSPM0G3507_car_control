#ifndef TISMARTCAR_OLED_FONT_H
#define TISMARTCAR_OLED_FONT_H

#include <stdint.h>
#include <string.h>

/**
 * @brief ASCII 字体结构体。
 *
 * 用于英文、数字和符号显示。每个字符的点阵数据保存在 chars 指向的字库数组里。
 */
typedef struct ASCIIFont {
  uint8_t h;            // 字符高度，单位像素。
  uint8_t w;            // 字符宽度，单位像素。
  const uint8_t *chars; // ASCII 字模数据。
} ASCIIFont;

/** @brief 8x6 ASCII 字体，适合显示较小调试信息。 */
extern const ASCIIFont afont8x6;

/** @brief 12x6 ASCII 字体，适合显示普通数字和短文本。 */
extern const ASCIIFont afont12x6;

/** @brief 16x8 ASCII 字体，适合显示主要状态信息。 */
extern const ASCIIFont afont16x8;

/** @brief 24x12 ASCII 字体，适合显示较大的数字或标题。 */
extern const ASCIIFont afont24x12;

/**
 * @brief 中文/混合字体结构体。
 *
 * @note 字库前 4 字节存储 UTF-8 编码，剩余字节存储字模数据。
 * @note 字库数据可以使用波特律动 LED 取模助手生成：https://led.baud-dance.com
 */
typedef struct Font {
  uint8_t h;              // 字高度，单位像素。
  uint8_t w;              // 字宽度，单位像素。
  const uint8_t *chars;   // 字库数据：前 4 字节是 UTF-8 编码，后面是字模数据。
  uint8_t len;            // 字库字符数量；超过 255 个字符时需要改成 uint16_t。
  const ASCIIFont *ascii; // 缺省 ASCII 字体；字库中找不到中文时用于显示 ASCII。
} Font;

/** @brief 16x16 中文字体。 */
extern const Font font16x16;

/**
 * @brief 图片结构体。
 *
 * @note 图片数据可以使用波特律动 LED 取模助手生成：https://led.baud-dance.com
 */
typedef struct Image {
  uint8_t w;           // 图片宽度，单位像素。
  uint8_t h;           // 图片高度，单位像素。
  const uint8_t *data; // 图片点阵数据。
} Image;

/** @brief 示例图片资源。 */
extern const Image bilibiliImg;

#endif // TISMARTCAR_OLED_FONT_H
