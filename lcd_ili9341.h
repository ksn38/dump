#ifndef INC_ILI9341_STM32_PARALLEL8_H_
#define INC_ILI9341_STM32_PARALLEL8_H_

#include "main.h"
#include <stdint.h>

/* ---------------- Команды ILI9341 ---------------- */
#define NOP       0x00
#define SWRESET   0x01
#define SLPIN     0x10
#define SLPOUT    0x11
#define INVOFF    0x20
#define INVON     0x21
#define GAMMASET  0x26
#define DISPOFF   0x28
#define DISPON    0x29
#define CASET     0x2A
#define PASET     0x2B
#define RAMWR     0x2C
#define RAMRD     0x2E
#define MADCTL    0x36
#define PIXFMT    0x3A
#define FRMCTR1   0xB1
#define DFUNCTR   0xB6
#define PWCTR1    0xC0
#define PWCTR2    0xC1
#define VMCTR1    0xC5
#define VMCTR2    0xC7
#define GMCTRP1   0xE0
#define GMCTRN1   0xE1

/* Биты MADCTL */
#define MADCTL_MY  0x80
#define MADCTL_MX  0x40
#define MADCTL_MV  0x20
#define MADCTL_ML  0x10
#define MADCTL_BGR 0x08
#define MADCTL_MH  0x04
#define MADCTL_RGB 0x00

/* ---------------- Пины (DSO138) ---------------- */
#define PORT_DATA    GPIOB
#define PORT_CTRL_B  GPIOB
#define PORT_CTRL_C  GPIOC

#define RD_PIN   GPIO_PIN_10   /* PB10 */
#define RST_PIN  GPIO_PIN_11   /* PB11 */
#define CS_PIN   GPIO_PIN_13   /* PC13 */
#define DC_PIN   GPIO_PIN_14   /* PC14 */
#define WR_PIN   GPIO_PIN_15   /* PC15 */

/* ---------------- Управление пинами ---------------- */
#define RD_ACTIVE    (PORT_CTRL_B->BRR  = RD_PIN)
#define RD_IDLE      (PORT_CTRL_B->BSRR = RD_PIN)
#define WR_ACTIVE    (PORT_CTRL_C->BRR  = WR_PIN)
#define WR_IDLE      (PORT_CTRL_C->BSRR = WR_PIN)
#define DC_CMD       (PORT_CTRL_C->BRR  = DC_PIN)
#define DC_DAT       (PORT_CTRL_C->BSRR = DC_PIN)
#define CS_ACTIVE    (PORT_CTRL_C->BRR  = CS_PIN)
#define CS_IDLE      (PORT_CTRL_C->BSRR = CS_PIN)
#define RST_ACTIVE   (PORT_CTRL_B->BRR  = RST_PIN)
#define RST_IDLE     (PORT_CTRL_B->BSRR = RST_PIN)

#define WR_STROBE    do { WR_ACTIVE; WR_IDLE; } while(0)

/* Атомарная запись байта на PB0-PB7 + стробирование WR */
#define WRITE_8BIT(d) do { \
    PORT_DATA->BSRR = ((uint32_t)(~((d) & 0xFF) & 0xFF) << 16) | ((d) & 0xFF); \
    WR_STROBE; \
} while(0)

/* ---------------- Инициализация GPIO ---------------- */
static inline void CONFIG_GPIO_CLOCK(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();
}

static inline void CONFIG_GPIO(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* PB0-PB7 — данные */
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                          GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(PORT_DATA, &GPIO_InitStruct);

    /* PB10 (RD), PB11 (RST) */
    GPIO_InitStruct.Pin = RD_PIN | RST_PIN;
    HAL_GPIO_Init(PORT_CTRL_B, &GPIO_InitStruct);

    /* PC13 (CS), PC14 (DC), PC15 (WR) */
    GPIO_InitStruct.Pin = CS_PIN | DC_PIN | WR_PIN;
    HAL_GPIO_Init(PORT_CTRL_C, &GPIO_InitStruct);

    /* Начальные уровни: все HIGH (idle) */
    HAL_GPIO_WritePin(PORT_DATA, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                      GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7, GPIO_PIN_SET);
    HAL_GPIO_WritePin(PORT_CTRL_B, RD_PIN | RST_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(PORT_CTRL_C, CS_PIN | DC_PIN | WR_PIN, GPIO_PIN_SET);

    /* Отключаем JTAG, оставляем SWD (или отключаем всё — по желанию) */
    __HAL_AFIO_REMAP_SWJ_NOJTAG();
}

/* ---------------- Inline-функции записи ---------------- */
static inline void write_command_8bit(uint8_t cmd)
{
    DC_CMD;
    WRITE_8BIT(cmd);
}

static inline void write_data_8bit(uint8_t dat)
{
    DC_DAT;
    WRITE_8BIT(dat);
}

static inline void write_data_16bit(uint16_t dat)
{
    DC_DAT;
    WRITE_8BIT((uint8_t)(dat >> 8));
    WRITE_8BIT((uint8_t)dat);
}

/* ---------------- API ---------------- */
void init(void);
void set_address_window(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void fill_color(uint16_t color, uint32_t len);
void fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void fill_rect_fast(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void fill_screen(uint16_t color);
void draw_pixel(uint16_t x, uint16_t y, uint16_t color);
void draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint8_t width, uint16_t color);
void draw_rectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void rotate_display(uint8_t rotation);

extern uint16_t tftwidth;
extern uint16_t tftheight;

#endif
