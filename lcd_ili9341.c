#include "lcd_ili9341.h"
#include <stdlib.h>

uint16_t ili_tftwidth  = 240;
uint16_t ili_tftheight = 320;

/* ==================== Окно ==================== */
void ili_set_address_window(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    _ili_write_command_8bit(ILI_CASET);
    ILI_DC_DAT;
    ILI_WRITE_8BIT((uint8_t)(x1 >> 8));
    ILI_WRITE_8BIT((uint8_t)x1);
    ILI_WRITE_8BIT((uint8_t)(x2 >> 8));
    ILI_WRITE_8BIT((uint8_t)x2);

    _ili_write_command_8bit(ILI_PASET);
    ILI_DC_DAT;
    ILI_WRITE_8BIT((uint8_t)(y1 >> 8));
    ILI_WRITE_8BIT((uint8_t)y1);
    ILI_WRITE_8BIT((uint8_t)(y2 >> 8));
    ILI_WRITE_8BIT((uint8_t)y2);

    _ili_write_command_8bit(ILI_RAMWR);
}

/* ==================== Заливка ==================== */
void ili_fill_color(uint16_t color, uint32_t len)
{
    uint16_t blocks = (uint16_t)(len / 64);
    uint8_t pass_count;
    uint8_t color_high = (uint8_t)(color >> 8);
    uint8_t color_low  = (uint8_t)color;

    ILI_DC_DAT;
    ILI_WRITE_8BIT(color_high);
    ILI_WRITE_8BIT(color_low);
    len--;

    if (color_high == color_low) {
        while (blocks--) {
            pass_count = 16;
            while (pass_count--) {
                ILI_WR_STROBE; ILI_WR_STROBE; ILI_WR_STROBE; ILI_WR_STROBE;
                ILI_WR_STROBE; ILI_WR_STROBE; ILI_WR_STROBE; ILI_WR_STROBE;
            }
        }
        pass_count = len & 63;
        while (pass_count--) {
            ILI_WR_STROBE; ILI_WR_STROBE;
        }
    } else {
        while (blocks--) {
            pass_count = 16;
            while (pass_count--) {
                ILI_WRITE_8BIT(color_high); ILI_WRITE_8BIT(color_low);
                ILI_WRITE_8BIT(color_high); ILI_WRITE_8BIT(color_low);
                ILI_WRITE_8BIT(color_high); ILI_WRITE_8BIT(color_low);
                ILI_WRITE_8BIT(color_high); ILI_WRITE_8BIT(color_low);
            }
        }
        pass_count = len & 63;
        while (pass_count--) {
            ILI_WRITE_8BIT(color_high); ILI_WRITE_8BIT(color_low);
        }
    }
}

void ili_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (x >= ili_tftwidth || y >= ili_tftheight || w == 0 || h == 0) return;
    if (x + w - 1 >= ili_tftwidth)  w = ili_tftwidth - x;
    if (y + h - 1 >= ili_tftheight) h = ili_tftheight - y;

    ili_set_address_window(x, y, x + w - 1, y + h - 1);
    ili_fill_color(color, (uint32_t)w * (uint32_t)h);
}

void ili_fill_rect_fast(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    ili_set_address_window(x, y, x + w - 1, y + h - 1);
    ili_fill_color(color, (uint32_t)w * (uint32_t)h);
}

void ili_fill_screen(uint16_t color)
{
    ili_set_address_window(0, 0, ili_tftwidth - 1, ili_tftheight - 1);
    ili_fill_color(color, (uint32_t)ili_tftwidth * (uint32_t)ili_tftheight);
}

/* ==================== Пиксель ==================== */
void ili_draw_pixel(uint16_t x, uint16_t y, uint16_t color)
{
    ili_set_address_window(x, y, x, y);
    ILI_DC_DAT;
    ILI_WRITE_8BIT((uint8_t)(color >> 8));
    ILI_WRITE_8BIT((uint8_t)color);
}

/* ==================== Линии ==================== */
static void _ili_draw_fast_h_line(uint16_t x0, uint16_t y0, uint16_t x1, uint8_t width, uint16_t color)
{
    if (x0 < x1) ili_set_address_window(x0, y0, x1, y0 + width - 1);
    else         ili_set_address_window(x1, y0, x0, y0 + width - 1);
    ili_fill_color(color, (uint32_t)width * (uint32_t)abs((int)x1 - (int)x0 + 1));
}

static void _ili_draw_fast_v_line(uint16_t x0, uint16_t y0, uint16_t y1, uint8_t width, uint16_t color)
{
    if (y0 < y1) ili_set_address_window(x0, y0, x0 + width - 1, y1);
    else         ili_set_address_window(x0, y1, x0 + width - 1, y0);
    ili_fill_color(color, (uint32_t)width * (uint32_t)abs((int)y1 - (int)y0 + 1));
}

void ili_draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint8_t width, uint16_t color)
{
    if (x0 == x1) { _ili_draw_fast_v_line(x0, y0, y1, width, color); return; }
    if (y0 == y1) { _ili_draw_fast_h_line(x0, y0, x1, width, color); return; }

    int16_t dx = (int16_t)x1 - (int16_t)x0;
    int16_t dy = (int16_t)y1 - (int16_t)y0;
    int8_t  sx = (dx >= 0) ? 1 : -1;
    int8_t  sy = (dy >= 0) ? 1 : -1;
    dx = abs(dx); dy = abs(dy);
    int16_t err = dx - dy;
    uint8_t w = width;
    uint8_t hi = (uint8_t)(color >> 8), lo = (uint8_t)color;

    while (1) {
        ili_set_address_window(x0, y0, x0 + w - 1, y0 + w - 1);
        ILI_DC_DAT;
        uint16_t n = (uint16_t)w * w;
        while (n--) { ILI_WRITE_8BIT(hi); ILI_WRITE_8BIT(lo); }
        if (x0 == x1 && y0 == y1) break;
        int16_t e2 = err * 2;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
}

void ili_draw_rectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (x >= ili_tftwidth || y >= ili_tftheight || w == 0 || h == 0) return;
    if (x + w - 1 >= ili_tftwidth)  w = ili_tftwidth - x;
    if (y + h - 1 >= ili_tftheight) h = ili_tftheight - y;

    _ili_draw_fast_h_line(x, y, x + w - 1, 1, color);
    _ili_draw_fast_h_line(x, y + h, x + w - 1, 1, color);
    _ili_draw_fast_v_line(x, y, y + h - 1, 1, color);
    _ili_draw_fast_v_line(x + w, y, y + h - 1, 1, color);
}

/* ==================== Поворот ==================== */
void ili_rotate_display(uint8_t rotation)
{
    switch (rotation) {
    case 0:
        _ili_write_command_8bit(ILI_MADCTL);
        _ili_write_data_8bit(ILI_MADCTL_MX | ILI_MADCTL_BGR);
        ili_tftwidth = 240; ili_tftheight = 320;
        break;
    case 1:
        _ili_write_command_8bit(ILI_MADCTL);
        _ili_write_data_8bit(ILI_MADCTL_MV | ILI_MADCTL_BGR);
        ili_tftwidth = 320; ili_tftheight = 240;
        break;
    case 2:
        _ili_write_command_8bit(ILI_MADCTL);
        _ili_write_data_8bit(ILI_MADCTL_MY | ILI_MADCTL_BGR);
        ili_tftwidth = 240; ili_tftheight = 320;
        break;
    case 3:
        _ili_write_command_8bit(ILI_MADCTL);
        _ili_write_data_8bit(ILI_MADCTL_MX | ILI_MADCTL_MY | ILI_MADCTL_MV | ILI_MADCTL_BGR);
        ili_tftwidth = 320; ili_tftheight = 240;
        break;
    }
    ili_set_address_window(0, 0, ili_tftwidth - 1, ili_tftheight - 1);
}

/* ==================== Инициализация ==================== */
void ili_init(void)
{
    ILI_CONFIG_GPIO_CLOCK();
    ILI_CONFIG_GPIO();

    ILI_CS_ACTIVE;
    ILI_RST_IDLE;
    ILI_RST_ACTIVE;
    ILI_RST_IDLE;
    for (volatile uint32_t i = 0; i < 200000; i++);

    _ili_write_command_8bit(0xEF);
    _ili_write_data_8bit(0x03); _ili_write_data_8bit(0x80); _ili_write_data_8bit(0x02);

    _ili_write_command_8bit(0xCF);
    _ili_write_data_8bit(0x00); _ili_write_data_8bit(0xC1); _ili_write_data_8bit(0x30);

    _ili_write_command_8bit(0xED);
    _ili_write_data_8bit(0x64); _ili_write_data_8bit(0x03);
    _ili_write_data_8bit(0x12); _ili_write_data_8bit(0x81);

    _ili_write_command_8bit(0xE8);
    _ili_write_data_8bit(0x85); _ili_write_data_8bit(0x00); _ili_write_data_8bit(0x78);

    _ili_write_command_8bit(0xCB);
    _ili_write_data_8bit(0x39); _ili_write_data_8bit(0x2C); _ili_write_data_8bit(0x00);
    _ili_write_data_8bit(0x34); _ili_write_data_8bit(0x02);

    _ili_write_command_8bit(0xF7);
    _ili_write_data_8bit(0x20);

    _ili_write_command_8bit(0xEA);
    _ili_write_data_8bit(0x00); _ili_write_data_8bit(0x00);

    _ili_write_command_8bit(ILI_PWCTR1);
    _ili_write_data_8bit(0x23);

    _ili_write_command_8bit(ILI_PWCTR2);
    _ili_write_data_8bit(0x10);

    _ili_write_command_8bit(ILI_VMCTR1);
    _ili_write_data_8bit(0x3E); _ili_write_data_8bit(0x28);

    _ili_write_command_8bit(ILI_VMCTR2);
    _ili_write_data_8bit(0x86);

    _ili_write_command_8bit(ILI_MADCTL);
    _ili_write_data_8bit(ILI_MADCTL_MX | ILI_MADCTL_BGR);

    _ili_write_command_8bit(ILI_PIXFMT);
    _ili_write_data_8bit(0x55);

    _ili_write_command_8bit(ILI_FRMCTR1);
    _ili_write_data_8bit(0x00); _ili_write_data_8bit(0x13);

    _ili_write_command_8bit(ILI_DFUNCTR);
    _ili_write_data_8bit(0x08); _ili_write_data_8bit(0x82); _ili_write_data_8bit(0x27);

    _ili_write_command_8bit(0xF2);
    _ili_write_data_8bit(0x00);

    _ili_write_command_8bit(ILI_GAMMASET);
    _ili_write_data_8bit(0x01);

    _ili_write_command_8bit(ILI_GMCTRP1);
    _ili_write_data_8bit(0x0F); _ili_write_data_8bit(0x31); _ili_write_data_8bit(0x2B);
    _ili_write_data_8bit(0x0C); _ili_write_data_8bit(0x0E); _ili_write_data_8bit(0x08);
    _ili_write_data_8bit(0x4E); _ili_write_data_8bit(0xF1); _ili_write_data_8bit(0x37);
    _ili_write_data_8bit(0x07); _ili_write_data_8bit(0x10); _ili_write_data_8bit(0x03);
    _ili_write_data_8bit(0x0E); _ili_write_data_8bit(0x09); _ili_write_data_8bit(0x00);

    _ili_write_command_8bit(ILI_GMCTRN1);
    _ili_write_data_8bit(0x00); _ili_write_data_8bit(0x0E); _ili_write_data_8bit(0x14);
    _ili_write_data_8bit(0x03); _ili_write_data_8bit(0x11); _ili_write_data_8bit(0x07);
    _ili_write_data_8bit(0x31); _ili_write_data_8bit(0xC1); _ili_write_data_8bit(0x48);
    _ili_write_data_8bit(0x08); _ili_write_data_8bit(0x0F); _ili_write_data_8bit(0x0C);
    _ili_write_data_8bit(0x31); _ili_write_data_8bit(0x36); _ili_write_data_8bit(0x0F);

    _ili_write_command_8bit(ILI_SLPOUT);
    HAL_Delay(120);
    _ili_write_command_8bit(ILI_DISPON);
    HAL_Delay(20);

    ili_set_address_window(0, 0, ili_tftwidth - 1, ili_tftheight - 1);
}
