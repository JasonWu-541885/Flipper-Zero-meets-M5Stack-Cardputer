#pragma once

#include <stdint.h>
#include <u8g2.h>

/* The original registry strings remain English so app launching is unchanged. */
uint16_t zh_cn_text_width(u8g2_t* fb, const char* text);
void zh_cn_draw_text(u8g2_t* fb, int32_t x, int32_t y, const char* text);
