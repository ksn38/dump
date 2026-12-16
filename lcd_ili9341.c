#include "lcd_ili9341.h"
#include <stdlib.h>

uint16_t tftwidth  = 240;
uint16_t tftheight = 320;

/* ==================== Окно ==================== */
void set_address_window(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    write_command_8bit(CASET);
    DC_DAT;
    WRITE_8BIT((uint8_t)(x1 >> 8));
    WRITE_8BIT((uint8_t)x1);
    WRITE_8BIT((uint8_t)(x2 >> 8));
    WRITE_8BIT((uint8_t)x2);

    write_command_8bit(PASET);
    DC_DAT;
    WRITE_8BIT((uint8_t)(y1 >> 8));
    WRITE_8BIT((uint8_t)y1);
    WRITE_8BIT((uint8_t)(y2 >> 8));
    WRITE_8BIT((uint8_t)y2);

    write_command_8bit(RAMWR);
}

/* ==================== Заливка ==================== */
void fill_color(uint16_t color, uint32_t len)
{
    uint16_t blocks = (uint16_t)(len / 64);
    uint8_t pass_count;
    uint8_t color_high = (uint8_t)(color >> 8);
    uint8_t color_low  = (uint8_t)color;

    DC_DAT;
    WRITE_8BIT(color_high);
    WRITE_8BIT(color_low);
    len--;

    if (color_high == color_low) {
        while (blocks--) {
            pass_count = 16;
            while (pass_count--) {
                WR_STROBE; WR_STROBE; WR_STROBE; WR_STROBE;
                WR_STROBE; WR_STROBE; WR_STROBE; WR_STROBE;
            }
        }
        pass_count = len & 63;
        while (pass_count--) {
            WR_STROBE; WR_STROBE;
        }
    } else {
        while (blocks--) {
            pass_count = 16;
            while (pass_count--) {
                WRITE_8BIT(color_high); WRITE_8BIT(color_low);
                WRITE_8BIT(color_high); WRITE_8BIT(color_low);
                WRITE_8BIT(color_high); WRITE_8BIT(color_low);
                WRITE_8BIT(color_high); WRITE_8BIT(color_low);
            }
        }
        pass_count = len & 63;
        while (pass_count--) {
            WRITE_8BIT(color_high); WRITE_8BIT(color_low);
        }
    }
}

void fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (x >= tftwidth || y >= tftheight || w == 0 || h == 0) return;
    if (x + w - 1 >= tftwidth)  w = tftwidth - x;
    if (y + h - 1 >= tftheight) h = tftheight - y;

    set_address_window(x, y, x + w - 1, y + h - 1);
    fill_color(color, (uint32_t)w * (uint32_t)h);
}

void fill_rect_fast(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    set_address_window(x, y, x + w - 1, y + h - 1);
    fill_color(color, (uint32_t)w * (uint32_t)h);
}

void fill_screen(uint16_t color)
{
    set_address_window(0, 0, tftwidth - 1, tftheight - 1);
    fill_color(color, (uint32_t)tftwidth * (uint32_t)tftheight);
}

/* ==================== Пиксель ==================== */
void draw_pixel(uint16_t x, uint16_t y, uint16_t color)
{
    set_address_window(x, y, x, y);
    DC_DAT;
    WRITE_8BIT((uint8_t)(color >> 8));
    WRITE_8BIT((uint8_t)color);
}

/* ==================== Линии ==================== */
static void draw_fast_h_line(uint16_t x0, uint16_t y0, uint16_t x1, uint8_t width, uint16_t color)
{
    if (x0 < x1) set_address_window(x0, y0, x1, y0 + width - 1);
    else         set_address_window(x1, y0, x0, y0 + width - 1);
    fill_color(color, (uint32_t)width * (uint32_t)abs((int)x1 - (int)x0 + 1));
}

static void draw_fast_v_line(uint16_t x0, uint16_t y0, uint16_t y1, uint8_t width, uint16_t color)
{
    if (y0 < y1) set_address_window(x0, y0, x0 + width - 1, y1);
    else         set_address_window(x0, y1, x0 + width - 1, y0);
    fill_color(color, (uint32_t)width * (uint32_t)abs((int)y1 - (int)y0 + 1));
}

void draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint8_t width, uint16_t color)
{
    if (x0 == x1) { draw_fast_v_line(x0, y0, y1, width, color); return; }
    if (y0 == y1) { draw_fast_h_line(x0, y0, x1, width, color); return; }

    int16_t dx = (int16_t)x1 - (int16_t)x0;
    int16_t dy = (int16_t)y1 - (int16_t)y0;
    int8_t  sx = (dx >= 0) ? 1 : -1;
    int8_t  sy = (dy >= 0) ? 1 : -1;
    dx = abs(dx); dy = abs(dy);
    int16_t err = dx - dy;
    uint8_t w = width;
    uint8_t hi = (uint8_t)(color >> 8), lo = (uint8_t)color;

    while (1) {
        set_address_window(x0, y0, x0 + w - 1, y0 + w - 1);
        DC_DAT;
        uint16_t n = (uint16_t)w * w;
        while (n--) { WRITE_8BIT(hi); WRITE_8BIT(lo); }
        if (x0 == x1 && y0 == y1) break;
        int16_t e2 = err * 2;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
}

void draw_rectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (x >= tftwidth || y >= tftheight || w == 0 || h == 0) return;
    if (x + w - 1 >= tftwidth)  w = tftwidth - x;
    if (y + h - 1 >= tftheight) h = tftheight - y;

    draw_fast_h_line(x, y, x + w - 1, 1, color);
    draw_fast_h_line(x, y + h, x + w - 1, 1, color);
    draw_fast_v_line(x, y, y + h - 1, 1, color);
    draw_fast_v_line(x + w, y, y + h - 1, 1, color);
}

/* ==================== Поворот ==================== */
void rotate_display(uint8_t rotation)
{
    switch (rotation) {
    case 0:
        write_command_8bit(MADCTL);
        write_data_8bit(MADCTL_MX | MADCTL_BGR);
        tftwidth = 240; tftheight = 320;
        break;
    case 1:
        write_command_8bit(MADCTL);
        write_data_8bit(MADCTL_MV | MADCTL_BGR);
        tftwidth = 320; tftheight = 240;
        break;
    case 2:
        write_command_8bit(MADCTL);
        write_data_8bit(MADCTL_MY | MADCTL_BGR);
        tftwidth = 240; tftheight = 320;
        break;
    case 3:
        write_command_8bit(MADCTL);
        write_data_8bit(MADCTL_MX | MADCTL_MY | MADCTL_MV | MADCTL_BGR);
        tftwidth = 320; tftheight = 240;
        break;
    }
    set_address_window(0, 0, tftwidth - 1, tftheight - 1);
}

/* ==================== Инициализация ==================== */
void init(void)
{
    CONFIG_GPIO_CLOCK();
    CONFIG_GPIO();

    CS_ACTIVE;
    RST_IDLE;
    RST_ACTIVE;
    RST_IDLE;
    for (volatile uint32_t i = 0; i < 200000; i++);

    write_command_8bit(0xEF);
    write_data_8bit(0x03); write_data_8bit(0x80); write_data_8bit(0x02);

    write_command_8bit(0xCF);
    write_data_8bit(0x00); write_data_8bit(0xC1); write_data_8bit(0x30);

    write_command_8bit(0xED);
    write_data_8bit(0x64); write_data_8bit(0x03);
    write_data_8bit(0x12); write_data_8bit(0x81);

    write_command_8bit(0xE8);
    write_data_8bit(0x85); write_data_8bit(0x00); write_data_8bit(0x78);

    write_command_8bit(0xCB);
    write_data_8bit(0x39); write_data_8bit(0x2C); write_data_8bit(0x00);
    write_data_8bit(0x34); write_data_8bit(0x02);

    write_command_8bit(0xF7);
    write_data_8bit(0x20);

    write_command_8bit(0xEA);
    write_data_8bit(0x00); write_data_8bit(0x00);

    write_command_8bit(PWCTR1);
    write_data_8bit(0x23);

    write_command_8bit(PWCTR2);
    write_data_8bit(0x10);

    write_command_8bit(VMCTR1);
    write_data_8bit(0x3E); write_data_8bit(0x28);

    write_command_8bit(VMCTR2);
    write_data_8bit(0x86);

    write_command_8bit(MADCTL);
    write_data_8bit(MADCTL_MX | MADCTL_BGR);

    write_command_8bit(PIXFMT);
    write_data_8bit(0x55);

    write_command_8bit(FRMCTR1);
    write_data_8bit(0x00); write_data_8bit(0x13);

    write_command_8bit(DFUNCTR);
    write_data_8bit(0x08); write_data_8bit(0x82); write_data_8bit(0x27);

    write_command_8bit(0xF2);
    write_data_8bit(0x00);

    write_command_8bit(GAMMASET);
    write_data_8bit(0x01);

    write_command_8bit(GMCTRP1);
    write_data_8bit(0x0F); write_data_8bit(0x31); write_data_8bit(0x2B);
    write_data_8bit(0x0C); write_data_8bit(0x0E); write_data_8bit(0x08);
    write_data_8bit(0x4E); write_data_8bit(0xF1); write_data_8bit(0x37);
    write_data_8bit(0x07); write_data_8bit(0x10); write_data_8bit(0x03);
    write_data_8bit(0x0E); write_data_8bit(0x09); write_data_8bit(0x00);

    write_command_8bit(GMCTRN1);
    write_data_8bit(0x00); write_data_8bit(0x0E); write_data_8bit(0x14);
    write_data_8bit(0x03); write_data_8bit(0x11); write_data_8bit(0x07);
    write_data_8bit(0x31); write_data_8bit(0xC1); write_data_8bit(0x48);
    write_data_8bit(0x08); write_data_8bit(0x0F); write_data_8bit(0x0C);
    write_data_8bit(0x31); write_data_8bit(0x36); write_data_8bit(0x0F);

    write_command_8bit(SLPOUT);
    HAL_Delay(120);
    write_command_8bit(DISPON);
    HAL_Delay(20);

    set_address_window(0, 0, tftwidth - 1, tftheight - 1);
}
