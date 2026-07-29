#ifndef TISMARTCAR_H_TASK_MENU_FONT_H
#define TISMARTCAR_H_TASK_MENU_FONT_H

#include "oled_font.h"

#ifdef __cplusplus
extern "C" {
#endif

// H 题菜单专用 16x16 中文字库。
extern Font hTaskMenuFont16x16;

// 将字模整理为 OLED_SetBlock 要求的“上半页、下半页”排列。
void HTaskMenuFont_Init();

#ifdef __cplusplus
}
#endif

#endif // TISMARTCAR_H_TASK_MENU_FONT_H
