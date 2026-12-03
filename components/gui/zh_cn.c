#include "zh_cn.h"

#include <stddef.h>
#include <string.h>

typedef struct {
    const char* source;
    const char* target;
} ZhCnTranslation;

typedef struct {
    uint16_t codepoint;
    uint8_t bitmap[24]; /* 12 rows, 2 bytes per row, XBM bit order */
} ZhCnGlyph;

#include "zh_cn_data.h"

static const char* zh_cn_translate(const char* text) {
    size_t low = 0;
    size_t high = ZH_CN_TRANSLATION_COUNT;
    while(low < high) {
        const size_t mid = low + (high - low) / 2;
        const int result = strcmp(text, zh_cn_translations[mid].source);
        if(result == 0) return zh_cn_translations[mid].target;
        if(result < 0) high = mid;
        else low = mid + 1;
    }
    return text;
}

static const ZhCnGlyph* zh_cn_find_glyph(uint16_t codepoint) {
    size_t low = 0;
    size_t high = ZH_CN_GLYPH_COUNT;
    while(low < high) {
        const size_t mid = low + (high - low) / 2;
        if(codepoint == zh_cn_glyphs[mid].codepoint) return &zh_cn_glyphs[mid];
        if(codepoint < zh_cn_glyphs[mid].codepoint) high = mid;
        else low = mid + 1;
    }
    return NULL;
}

static uint16_t zh_cn_next_char(const unsigned char** ptr) {
    const unsigned char* p = *ptr;
    if(*p < 0x80) {
        *ptr = p + 1;
        return *p;
    }
    if((*p & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
        *ptr = p + 2;
        return ((uint16_t)(p[0] & 0x1F) << 6) | (p[1] & 0x3F);
    }
    if((*p & 0xF0) == 0xE0 && p[1] && p[2] &&
       (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
        *ptr = p + 3;
        return ((uint16_t)(p[0] & 0x0F) << 12) |
               ((uint16_t)(p[1] & 0x3F) << 6) | (p[2] & 0x3F);
    }
    *ptr = p + 1;
    return '?';
}

uint16_t zh_cn_text_width(u8g2_t* fb, const char* text) {
    if(!text) return 0;
    const char* display = zh_cn_translate(text);
    if(display == text) return u8g2_GetUTF8Width(fb, text);

    uint16_t width = 0;
    const unsigned char* ptr = (const unsigned char*)display;
    while(*ptr) {
        const uint16_t codepoint = zh_cn_next_char(&ptr);
        if(zh_cn_find_glyph(codepoint)) width += ZH_CN_GLYPH_SIZE;
        else width += u8g2_GetGlyphWidth(fb, codepoint);
    }
    return width;
}

void zh_cn_draw_text(u8g2_t* fb, int32_t x, int32_t y, const char* text) {
    if(!text) return;
    const char* display = zh_cn_translate(text);
    if(display == text) {
        u8g2_DrawUTF8(fb, x, y, text);
        return;
    }

    const unsigned char* ptr = (const unsigned char*)display;
    while(*ptr) {
        const uint16_t codepoint = zh_cn_next_char(&ptr);
        const ZhCnGlyph* glyph = zh_cn_find_glyph(codepoint);
        if(glyph) {
            const uint8_t old_mode = fb->bitmap_transparency;
            u8g2_SetBitmapMode(fb, 1);
            u8g2_DrawXBM(fb, x, y - (ZH_CN_GLYPH_SIZE - 1),
                         ZH_CN_GLYPH_SIZE, ZH_CN_GLYPH_SIZE, glyph->bitmap);
            u8g2_SetBitmapMode(fb, old_mode);
            x += ZH_CN_GLYPH_SIZE;
        } else {
            u8g2_DrawGlyph(fb, x, y, codepoint);
            x += u8g2_GetGlyphWidth(fb, codepoint);
        }
    }
}
