#include "oled.h"
#include "font.h"

// 软件 I2C。PB8 为时钟，PB9 为数据。置 1 表示释放开漏线。
#define SCL_H() (GPIOB->BSRR = SCL_Pin)
#define SCL_L() (GPIOB->BRR = SCL_Pin)
#define SDA_H() (GPIOB->BSRR = SDA_Pin)
#define SDA_L() (GPIOB->BRR = SDA_Pin)

static uint8_t address = 0x78;
static uint8_t screen[8][128];
static uint8_t dirty[8];

// 只用于 I2C 脉冲宽度。读取硬件计数器，和程序计时分开。
static void I2C_Wait(void)
{
    uint32_t begin = DWT->CYCCNT;
    while ((uint32_t)(DWT->CYCCNT - begin) < 144U) { }
}

static int WriteByte(uint8_t data)
{
    for (int i = 0; i < 8; i++)
    {
        if (data & 0x80) SDA_H();
        else SDA_L();
        I2C_Wait();
        SCL_H();
        I2C_Wait();
        SCL_L();
        data <<= 1;
    }
    SDA_H();
    I2C_Wait();
    SCL_H();
    I2C_Wait();
    int ack = (GPIOB->IDR & SDA_Pin) == 0;
    SCL_L();
    return ack;
}

static int WriteBlock(uint8_t type, const uint8_t *data, unsigned count)
{
    SDA_H();
    SCL_H();
    I2C_Wait();
    SDA_L();
    I2C_Wait();
    SCL_L();
    int ok = WriteByte(address) && WriteByte(type);
    for (unsigned i = 0; i < count && ok; i++) ok = WriteByte(data[i]);
    SDA_L();
    I2C_Wait();
    SCL_H();
    I2C_Wait();
    SDA_H();
    I2C_Wait();
    return ok;
}

static int SendPage(unsigned page)
{
    uint8_t pos[] = {0xB0 + page, 0x00, 0x10};
    return WriteBlock(0, pos, 3) && WriteBlock(0x40, screen[page], 128);
}

volatile unsigned oledReady;  // Watch 中 1 表示屏幕已应答
static uint32_t retryTime;

static void ConnectScreen(void)
{
    const uint8_t init[] = {
        0xAE,0xD5,0x80,0xA8,0x3F,0xD3,0x00,0x40,0x8D,0x14,
        0x20,0x02,0xA1,0xC8,0xDA,0x12,0x81,0x7F,0xD9,0xF1,
        0xDB,0x40,0xA4,0xA6
    };
    uint8_t on = 0xAF;
    address = 0x78;
    if (!WriteBlock(0, init, sizeof init))
    {
        address = 0x7A;
        if (!WriteBlock(0, init, sizeof init)) return;
    }
    oledReady = WriteBlock(0, &on, 1);
    memset(dirty, 1, sizeof dirty);
}

void OLED_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    HAL_Delay(100);  // 仅开机时等待屏幕电源稳定
    ConnectScreen();
    retryTime = HAL_GetTick();
}

static void SetColumn(unsigned page, unsigned x, uint8_t value)
{
    if (screen[page][x] != value)
    {
        screen[page][x] = value;
        dirty[page] = 1;
    }
}

// 大字每格 8×16，小字每格 8×8。短字符串末尾用空格覆盖旧字。
void OLED_Line(unsigned page, const char *text, unsigned big, unsigned reverse)
{
    if (page + big >= 8) return;
    for (unsigned i = 0; i < 16; i++)
    {
        char ch = *text ? *text++ : ' ';
        const uint8_t *glyph = NULL;
        for (unsigned j = 0; j < sizeof font / sizeof font[0]; j++)
            if (font[j].character == ch) { glyph = font[j].columns; break; }

        for (unsigned col = 0; col < 8; col++)
        {
            uint8_t bits = 0;
            if (glyph && col >= 1 && col <= 5) bits = glyph[col-1];
            if (reverse) bits = ~bits;
            unsigned x = 8*i + col;
            if (big)
            {
                uint16_t tall = 0;
                for (int b = 0; b < 8; b++)
                    if (bits & (1U << b)) tall |= 3U << (2*b);
                SetColumn(page, x, tall & 255);
                SetColumn(page+1, x, tall >> 8);
            }
            else SetColumn(page, x, bits);
        }
    }
}

// 一次只写一页，不反复清屏，给按键扫描和串口留出时间。
void OLED_Refresh(void)
{
    // 屏幕没有应答时继续处理按键和串口，每半秒再试一次。
    if (!oledReady)
    {
        if (HAL_GetTick() - retryTime >= 500)
        {
            retryTime = HAL_GetTick();
            ConnectScreen();
        }
        return;
    }
    for (int page = 0; page < 8; page++)
    {
        if (dirty[page])
        {
            if (SendPage(page)) dirty[page] = 0;
            else
            {
                oledReady = 0;
                retryTime = HAL_GetTick();
            }
            return;
        }
    }
}
