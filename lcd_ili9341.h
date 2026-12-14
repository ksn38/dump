#ifndef INC_ILI9341_STM32_PARALLEL8_H_
#define INC_ILI9341_STM32_PARALLEL8_H_

#include "main.h"
#include <stdint.h>

/* ---------------- Команды ILI9341 ---------------- */
#define ILI_NOP       0x00
#define ILI_SWRESET   0x01
#define ILI_SLPIN     0x10
#define ILI_SLPOUT    0x11
#define ILI_INVOFF    0x20
#define ILI_INVON     0x21
#define ILI_GAMMASET  0x26
#define ILI_DISPOFF   0x28
#define ILI_DISPON    0x29
#define ILI_CASET     0x2A
#define ILI_PASET     0x2B
#define ILI_RAMWR     0x2C
#define ILI_RAMRD     0x2E
#define ILI_MADCTL    0x36
#define ILI_PIXFMT    0x3A
#define ILI_FRMCTR1   0xB1
#define ILI_DFUNCTR   0xB6
#define ILI_PWCTR1    0xC0
#define ILI_PWCTR2    0xC1
#define ILI_VMCTR1    0xC5
#define ILI_VMCTR2    0xC7
#define ILI_GMCTRP1   0xE0
#define ILI_GMCTRN1   0xE1

/* Биты MADCTL */
#define ILI_MADCTL_MY  0x80
#define ILI_MADCTL_MX  0x40
#define ILI_MADCTL_MV  0x20
#define ILI_MADCTL_ML  0x10
#define ILI_MADCTL_BGR 0x08
#define ILI_MADCTL_MH  0x04
#define ILI_MADCTL_RGB 0x00

/* ---------------- Пины (DSO138) ---------------- */
#define ILI_PORT_DATA    GPIOB
#define ILI_PORT_CTRL_B  GPIOB
#define ILI_PORT_CTRL_C  GPIOC

#define ILI_RD_PIN   GPIO_PIN_10   /* PB10 */
#define ILI_RST_PIN  GPIO_PIN_11   /* PB11 */
#define ILI_CS_PIN   GPIO_PIN_13   /* PC13 */
#define ILI_DC_PIN   GPIO_PIN_14   /* PC14 */
#define ILI_WR_PIN   GPIO_PIN_15   /* PC15 */

/* ---------------- Управление пинами ---------------- */
#define ILI_RD_ACTIVE    (ILI_PORT_CTRL_B->BRR  = ILI_RD_PIN)
#define ILI_RD_IDLE      (ILI_PORT_CTRL_B->BSRR = ILI_RD_PIN)
#define ILI_WR_ACTIVE    (ILI_PORT_CTRL_C->BRR  = ILI_WR_PIN)
#define ILI_WR_IDLE      (ILI_PORT_CTRL_C->BSRR = ILI_WR_PIN)
#define ILI_DC_CMD       (ILI_PORT_CTRL_C->BRR  = ILI_DC_PIN)
#define ILI_DC_DAT       (ILI_PORT_CTRL_C->BSRR = ILI_DC_PIN)
#define ILI_CS_ACTIVE    (ILI_PORT_CTRL_C->BRR  = ILI_CS_PIN)
#define ILI_CS_IDLE      (ILI_PORT_CTRL_C->BSRR = ILI_CS_PIN)
#define ILI_RST_ACTIVE   (ILI_PORT_CTRL_B->BRR  = ILI_RST_PIN)
#define ILI_RST_IDLE     (ILI_PORT_CTRL_B->BSRR = ILI_RST_PIN)

#define ILI_WR_STROBE    do { ILI_WR_ACTIVE; ILI_WR_IDLE; } while(0)

/* Атомарная запись байта на PB0-PB7 + стробирование WR */
#define ILI_WRITE_8BIT(d) do { \
    ILI_PORT_DATA->BSRR = ((uint32_t)(~((d) & 0xFF) & 0xFF) << 16) | ((d) & 0xFF); \
    ILI_WR_STROBE; \
} while(0)

/* ---------------- Инициализация GPIO ---------------- */
static inline void ILI_CONFIG_GPIO_CLOCK(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();
}

static inline void ILI_CONFIG_GPIO(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* PB0-PB7 — данные */
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                          GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(ILI_PORT_DATA, &GPIO_InitStruct);

    /* PB10 (RD), PB11 (RST) */
    GPIO_InitStruct.Pin = ILI_RD_PIN | ILI_RST_PIN;
    HAL_GPIO_Init(ILI_PORT_CTRL_B, &GPIO_InitStruct);

    /* PC13 (CS), PC14 (DC), PC15 (WR) */
    GPIO_InitStruct.Pin = ILI_CS_PIN | ILI_DC_PIN | ILI_WR_PIN;
    HAL_GPIO_Init(ILI_PORT_CTRL_C, &GPIO_InitStruct);

    /* Начальные уровни: все HIGH (idle) */
    HAL_GPIO_WritePin(ILI_PORT_DATA, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                      GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7, GPIO_PIN_SET);
    HAL_GPIO_WritePin(ILI_PORT_CTRL_B, ILI_RD_PIN | ILI_RST_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(ILI_PORT_CTRL_C, ILI_CS_PIN | ILI_DC_PIN | ILI_WR_PIN, GPIO_PIN_SET);

    /* Отключаем JTAG, оставляем SWD (или отключаем всё — по желанию) */
    __HAL_AFIO_REMAP_SWJ_NOJTAG();
}

/* ---------------- Inline-функции записи ---------------- */
static inline void _ili_write_command_8bit(uint8_t cmd)
{
    ILI_DC_CMD;
    ILI_WRITE_8BIT(cmd);
}

static inline void _ili_write_data_8bit(uint8_t dat)
{
    ILI_DC_DAT;
    ILI_WRITE_8BIT(dat);
}

static inline void _ili_write_data_16bit(uint16_t dat)
{
    ILI_DC_DAT;
    ILI_WRITE_8BIT((uint8_t)(dat >> 8));
    ILI_WRITE_8BIT((uint8_t)dat);
}

/* ---------------- API ---------------- */
void ili_init(void);
void ili_set_address_window(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void ili_fill_color(uint16_t color, uint32_t len);
void ili_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ili_fill_rect_fast(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ili_fill_screen(uint16_t color);
void ili_draw_pixel(uint16_t x, uint16_t y, uint16_t color);
void ili_draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint8_t width, uint16_t color);
void ili_draw_rectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ili_rotate_display(uint8_t rotation);

extern uint16_t ili_tftwidth;
extern uint16_t ili_tftheight;

#endif