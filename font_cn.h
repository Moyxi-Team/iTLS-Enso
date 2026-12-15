#ifndef FONT_CN_H
#define FONT_CN_H

/* 16x16 中文点阵字库（汉化版生成，源字体：SimHei 16px） */
typedef struct {
	unsigned short cp;      /* Unicode 码位 */
	unsigned char bmp[32];  /* 16 行 x 16 位，大端，MSB 在左 */
} cn_glyph_t;

extern const cn_glyph_t cn_glyphs[];
extern const int cn_glyph_count;

/* 返回字形数据指针，未收录返回 0 */
const unsigned char *cn_glyph_find(unsigned short cp);

#endif
