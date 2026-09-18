/**
 * @file lcd_fsmc.h
 * FSMC 8080 16bit 并口 LCD 驱动（参考实验41 阿波罗 F429 驱动移植到 F407）
 *
 * 支持控制器：ILI9341 / NT35310 / NT35510 / SSD1963
 * 接口：FSMC Bank4 (NE4=PG12)，A6 区分寄存器/数据，16bit 数据总线
 * 背光：PB15
 */

#ifndef LCD_FSMC_H
#define LCD_FSMC_H

#include <stdint.h>

/*----------------- MCU 与 LCD 端口定义 ----------------*/
/* LCD 地址结构：寄存器/数据由地址位 A6 区分 */
typedef struct {
    volatile uint16_t LCD_REG;
    volatile uint16_t LCD_RAM;
} LCD_TypeDef;

/* 使用 NOR/SRAM Bank4，地址位 HADDR[27,26]=11，A6 作为寄存器/数据选择线 */
#define LCD_BASE        ((uint32_t)(0x6C000000 | 0x0000007E))
#define LCD             ((LCD_TypeDef *)LCD_BASE)

/*----------------- LCD 设备信息 ----------------*/
typedef struct {
    uint16_t width;         /* LCD 宽度 */
    uint16_t height;        /* LCD 高度 */
    uint16_t id;            /* LCD ID */
    uint8_t  dir;           /* 横竖屏控制：0-竖屏，1-横屏 */
    uint16_t wramcmd;       /* 开始写 gram 指令 */
    uint16_t setxcmd;       /* 设置 x 坐标指令 */
    uint16_t setycmd;       /* 设置 y 坐标指令 */
} lcd_dev_t;

extern lcd_dev_t lcddev;

/*----------------- 扫描方向 ----------------*/
#define L2R_U2D  0      /* 从左到右,从上到下 */
#define L2R_D2U  1      /* 从左到右,从下到上 */
#define R2L_U2D  2      /* 从右到左,从上到下 */
#define R2L_D2U  3      /* 从右到左,从下到上 */
#define U2D_L2R  4      /* 从上到下,从左到右 */
#define U2D_R2L  5      /* 从上到下,从右到左 */
#define D2U_L2R  6      /* 从下到上,从左到右 */
#define D2U_R2L  7      /* 从下到上,从右到左 */

#define DFT_SCAN_DIR  L2R_U2D   /* 默认的扫描方向 */

/*----------------- SSD1963 分辨率参数 ----------------*/
#define SSD_HOR_RESOLUTION     800
#define SSD_VER_RESOLUTION     480
#define SSD_HOR_PULSE_WIDTH    1
#define SSD_HOR_BACK_PORCH     46
#define SSD_HOR_FRONT_PORCH    210
#define SSD_VER_PULSE_WIDTH    1
#define SSD_VER_BACK_PORCH     23
#define SSD_VER_FRONT_PORCH    22
#define SSD_HT  (SSD_HOR_RESOLUTION + SSD_HOR_BACK_PORCH + SSD_HOR_FRONT_PORCH)
#define SSD_HPS (SSD_HOR_BACK_PORCH)
#define SSD_VT  (SSD_VER_RESOLUTION + SSD_VER_BACK_PORCH + SSD_VER_FRONT_PORCH)
#define SSD_VPS (SSD_VER_BACK_PORCH)

/*----------------- 常用颜色 ----------------*/
#define WHITE   0xFFFF
#define BLACK   0x0000
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F

/*----------------- 接口函数 ----------------*/
void LCD_Init(void);                                /* 初始化 LCD（FSMC + 识别 + 初始化序列） */
void LCD_DisplayOn(void);                           /* 开启显示 */
void LCD_DisplayOff(void);                          /* 关闭显示 */
void LCD_Clear(uint32_t color);                     /* 清屏 */
void LCD_SetCursor(uint16_t Xpos, uint16_t Ypos);   /* 设置光标位置 */
void LCD_Set_Window(uint16_t sx, uint16_t sy, uint16_t width, uint16_t height);  /* 设置显示窗口 */
void LCD_Color_Fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t * color); /* 指定区域填充指定颜色 */
void LCD_Display_Dir(uint8_t dir);                  /* 设置屏幕显示方向 */

/* LVGL 刷新回调底层（供 lv_port_disp.c 调用） */
void lcd_flush(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t * color_p);

#endif /* LCD_FSMC_H */
