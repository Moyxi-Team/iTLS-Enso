#include "graphics.h"
#include "font_cn.h"

#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#define SCE_DISPLAY_UPDATETIMING_NEXTVSYNC SCE_DISPLAY_SETBUF_NEXTFRAME
#include <psp2/display.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>

enum {
	SCREEN_WIDTH = 960,
	SCREEN_HEIGHT = 544,
	LINE_SIZE = 960,
	FRAMEBUFFER_SIZE = 2 * 1024 * 1024,
	FRAMEBUFFER_ALIGNMENT = 256 * 1024
};

typedef union
{
	int rgba;
	struct
	{
		char r;
		char g;
		char b;
		char a;
	} c;
} color_t;

extern u8 msx[];
void* g_vram_base;
static int gX = 0;
static int gY = 0;

static Color g_fg_color;
static Color g_bg_color;

static Color* getVramDisplayBuffer()
{
	Color* vram = (Color*) g_vram_base;
	return vram;
}

void *psvDebugScreenGetVram() {
	return g_vram_base;
}

int psvDebugScreenGetX() {
	return gX;
}

int psvDebugScreenGetY() {
	return gY;
}

void psvDebugScreenSetXY(int x, int y) {
	gX = x;
	gY = y;
}

 // #define LOG(args...)  		vita_logf (__FILE__, __LINE__, args)  ///< Write a log entry

int g_log_mutex;

void psvDebugScreenInit() {
	g_log_mutex = sceKernelCreateMutex("log_mutex", 0, 0, NULL);

	SceKernelAllocMemBlockOpt opt = { 0 };
	opt.size = sizeof(opt);
	opt.attr = 0x00000004;
	opt.alignment = FRAMEBUFFER_ALIGNMENT;
	SceUID displayblock = sceKernelAllocMemBlock("display", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, FRAMEBUFFER_SIZE, &opt);
	printf("displayblock: 0x%08x", displayblock);
	void *base;
	sceKernelGetMemBlockBase(displayblock, &base);
	// LOG("base: 0x%08x", base);

	SceDisplayFrameBuf framebuf = { 0 };
	framebuf.size = sizeof(framebuf);
	framebuf.base = base;
	framebuf.pitch = SCREEN_WIDTH;
	framebuf.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
	framebuf.width = SCREEN_WIDTH;
	framebuf.height = SCREEN_HEIGHT;

	g_vram_base = base;

	sceDisplaySetFrameBuf(&framebuf, SCE_DISPLAY_UPDATETIMING_NEXTVSYNC);

	g_fg_color = 0xFFFFFFFF;
	g_bg_color = 0x00000000;
}

void psvDebugScreenClear(int bg_color)
{
	gX = gY = 0;
	int i;
	color_t *pixel = (color_t *)getVramDisplayBuffer();
	for(i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
		pixel->rgba = bg_color;
		pixel++;
	}
}

static void drawGlyph16(const unsigned char *bmp, int x, int y)
{
	int i, j;
	Color *vram = getVramDisplayBuffer() + x + y * LINE_SIZE;
	for (i = 0; i < 16; i++) {
		unsigned short row = ((unsigned short)bmp[i * 2] << 8) | bmp[i * 2 + 1];
		Color *p = vram + i * LINE_SIZE;
		for (j = 0; j < 16; j++) {
			p[j] = (row & (0x8000 >> j)) ? g_fg_color : g_bg_color;
		}
	}
}

static void clearCell(int x, int y)
{
	int i, j;
	Color *vram = getVramDisplayBuffer() + x + y * LINE_SIZE;
	for (i = 0; i < 16; i++) {
		Color *p = vram + i * LINE_SIZE;
		for (j = 0; j < 16; j++) {
			p[j] = g_bg_color;
		}
	}
}

static void printTextScreen(const char * text)
{
	int c, i, j, len;
	unsigned char ch;
	unsigned int cp;
	int adv, k;
	u8 *font;
	Color *vram_ptr;
	Color *vram;
	const unsigned char *bmp;

	len = (int)strlen(text);

	for (c = 0; c < len; ) {
		if (gX + 16 > SCREEN_WIDTH) {
			gY += 16;
			gX = 0;
		}
		if (gY + 16 > SCREEN_HEIGHT) {
			gY = 0;
			psvDebugScreenClear(g_bg_color);
		}

		ch = (unsigned char)text[c];

		if (ch < 0x80) {
			if (ch == '\n') {
				gX = 0;
				gY += 16;
				c += 1;
				continue;
			} else if (ch == '\r') {
				gX = 0;
				c += 1;
				continue;
			}

			vram = getVramDisplayBuffer() + gX + gY * LINE_SIZE;

			font = &msx[ (int)ch * 8];
			for (i = 0; i < 8; i++, font++) {
				vram_ptr  = vram;
				for (j = 0; j < 8; j++) {
					if ((*font & (128 >> j))) {
						*(uint32_t *)(vram_ptr) = g_fg_color;
						*(uint32_t *)(vram_ptr + 1) = g_fg_color;
						*(uint32_t *)(vram_ptr + LINE_SIZE) = g_fg_color;
						*(uint32_t *)(vram_ptr + LINE_SIZE + 1) = g_fg_color;
					} else {
						*(uint32_t *)(vram_ptr) = g_bg_color;
						*(uint32_t *)(vram_ptr + 1) = g_bg_color;
						*(uint32_t *)(vram_ptr + LINE_SIZE) = g_bg_color;
						*(uint32_t *)(vram_ptr + LINE_SIZE + 1) = g_bg_color;
					}
					vram_ptr += 2;
				}
				vram += 2 * LINE_SIZE;
			}
			gX += 16;
			c += 1;
			continue;
		}

		/* UTF-8 多字节字符（中文等），使用 16x16 点阵，与 ASCII 同格混排 */
		if ((ch & 0xE0) == 0xC0) {
			cp = ch & 0x1F; adv = 2;
		} else if ((ch & 0xF0) == 0xE0) {
			cp = ch & 0x0F; adv = 3;
		} else if ((ch & 0xF8) == 0xF0) {
			cp = ch & 0x07; adv = 4;
		} else {
			c += 1;
			continue;
		}
		if (c + adv > len)
			adv = len - c;
		for (k = 1; k < adv; k++) {
			cp = (cp << 6) | ((unsigned char)text[c + k] & 0x3F);
		}

		bmp = cn_glyph_find((unsigned short)cp);
		if (bmp) {
			drawGlyph16(bmp, gX, gY);
		} else {
			clearCell(gX, gY);
		}
		gX += 16;
		c += adv;
	}
}

void psvDebugScreenPrintf(const char *format, ...) {
	char buf[1024];

	sceKernelLockMutex(g_log_mutex, 1, NULL);

	va_list opt;
	va_start(opt, format);
	vsnprintf(buf, sizeof(buf), format, opt);
	printTextScreen(buf);
	va_end(opt);

	sceKernelUnlockMutex(g_log_mutex, 1);
}

Color psvDebugScreenSetFgColor(Color color) {
	Color prev_color = g_fg_color;
	g_fg_color = color;
	return prev_color;
}

Color psvDebugScreenSetBgColor(Color color) {
	Color prev_color = g_bg_color;
	g_bg_color = color;
	return prev_color;
}