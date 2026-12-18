#include "oled.h"
#include "font.h"

// 软件 I2C 引脚：PB8 = SCL，PB9 = SDA（开漏输出，写 1 表示释放总线）
#define SCL_HIGH() HAL_GPIO_WritePin(OLED_SCL_GPIO_Port, OLED_SCL_Pin, GPIO_PIN_SET)
#define SCL_LOW()  HAL_GPIO_WritePin(OLED_SCL_GPIO_Port, OLED_SCL_Pin, GPIO_PIN_RESET)
#define SDA_HIGH() HAL_GPIO_WritePin(OLED_SDA_GPIO_Port, OLED_SDA_Pin, GPIO_PIN_SET)
#define SDA_LOW()  HAL_GPIO_WritePin(OLED_SDA_GPIO_Port, OLED_SDA_Pin, GPIO_PIN_RESET)

// 一行显示内容的缓冲区：16 个字符 × 每个字符 16 字节 = 256 字节
static uint8_t lineData[256];

// 粗略延时约 1.3 微秒，让软件 I2C 速率在 300 kHz 左右（SSD1306 支持 400 kHz 以内）
static void I2C_Delay(void)
{
    for (volatile int i = 0; i < 16; i++)
    {
    }
}

// I2C 起始信号：SCL 为高时，SDA 由高变低
static void I2C_Start(void)
{
    SDA_HIGH();
    SCL_HIGH();
    I2C_Delay();
    SDA_LOW();
    I2C_Delay();
    SCL_LOW();
}

// I2C 停止信号：SCL 为高时，SDA 由低变高
static void I2C_Stop(void)
{
    SDA_LOW();
    I2C_Delay();
    SCL_HIGH();
    I2C_Delay();
    SDA_HIGH();
    I2C_Delay();
}

// 发送 1 个字节：高位在前；8 位发完后再给 1 个时钟作为应答位
static void I2C_WriteByte(uint8_t byte)
{
    for (int i = 0; i < 8; i++)
    {
        if (byte & 0x80)
            SDA_HIGH();
        else
            SDA_LOW();
        I2C_Delay();
        SCL_HIGH();
        I2C_Delay();
        SCL_LOW();
        byte <<= 1;
    }

    // 第 9 个时钟：释放 SDA，从机若应答会把 SDA 拉低（这里不检查应答）
    SDA_HIGH();
    I2C_Delay();
    SCL_HIGH();
    I2C_Delay();
    SCL_LOW();
    I2C_Delay();
}

// 向 SSD1306 写一条命令：0x78 是从机地址（0x3C 左移一位）+ 写方向，0x00 表示后面是命令
static void OLED_WriteCmd(uint8_t cmd)
{
    I2C_Start();
    I2C_WriteByte(0x78);
    I2C_WriteByte(0x00);
    I2C_WriteByte(cmd);
    I2C_Stop();
}

// 向 SSD1306 写一串显示数据：0x40 表示后面是数据
static void OLED_WriteData(const uint8_t *data, unsigned length)
{
    I2C_Start();
    I2C_WriteByte(0x78);
    I2C_WriteByte(0x40);
    for (unsigned i = 0; i < length; i++)
    {
        I2C_WriteByte(data[i]);
    }
    I2C_Stop();
}

// 清屏：8 页全部写 0，只在开机初始化时调用一次
static void OLED_Clear(void)
{
    static const uint8_t zeros[128] = {0};
    for (unsigned page = 0; page < 8; page++)
    {
        OLED_WriteCmd(0x21);            // 设置列地址范围
        OLED_WriteCmd(0);               // 起始列 0
        OLED_WriteCmd(127);             // 结束列 127
        OLED_WriteCmd(0x22);            // 设置页地址范围
        OLED_WriteCmd(page);            // 起始页
        OLED_WriteCmd(page);            // 结束页
        OLED_WriteData(zeros, 128);     // 这一页 128 列全部写 0
    }
}

// 在指定页显示一个 8×16 的字符串，每行固定显示 16 个字符。
// page 取 0、2、4、6 时，分别对应屏幕第 1、2、3、4 行（y = 0、16、32、48）。
// 字符串不足 16 个字符时，剩余位置用空格覆盖，所以也可以用来清空一行。
void OLED_ShowString(unsigned page, const char *text)
{
    const char *p = text;

    // 把 16 个字符的点阵装进缓冲区。
    // 水平寻址模式下，先连续发送上半页（128 字节），再连续发送下半页（128 字节）。
    for (unsigned i = 0; i < 16; i++)
    {
        char ch = *p;
        if (ch != '\0')
            p++;                        // 字符串还没结束，取下一个字符
        else
            ch = ' ';                   // 字符串结束，后面补空格
        if (ch < ' ' || ch > '~')
            ch = ' ';                   // 字库之外的字符也显示为空格

        for (unsigned col = 0; col < 8; col++)
        {
            lineData[i * 8 + col] = Font8x16[ch - ' '][col];            // 上半页
            lineData[128 + i * 8 + col] = Font8x16[ch - ' '][col + 8];  // 下半页
        }
    }

    // 设置显示窗口：第 0~127 列，第 page~page+1 页，然后一次写入 256 字节
    OLED_WriteCmd(0x21);                // 设置列地址范围
    OLED_WriteCmd(0);                   // 起始列 0
    OLED_WriteCmd(127);                 // 结束列 127
    OLED_WriteCmd(0x22);                // 设置页地址范围
    OLED_WriteCmd(page);                // 起始页
    OLED_WriteCmd(page + 1);            // 结束页（一个 8×16 字符占两页）
    OLED_WriteData(lineData, 256);
}

// OLED 初始化：发送 SSD1306 的上电配置命令，清屏后打开显示
void OLED_Init(void)
{
    static const uint8_t initCmds[] = {
        0xAE,        // 关闭显示
        0xD5, 0x80,  // 设置时钟分频因子
        0xA8, 0x3F,  // 设置复用率为 64 行
        0xD3, 0x00,  // 显示偏移为 0
        0x40,        // 起始行从第 0 行开始
        0x8D, 0x14,  // 打开内部电荷泵
        0x20, 0x00,  // 使用水平寻址模式
        0xA1,        // 列方向：从左到右
        0xC8,        // 行方向：从上到下
        0xDA, 0x12,  // COM 引脚硬件配置
        0x81, 0x7F,  // 设置对比度
        0xD9, 0xF1,  // 设置预充电周期
        0xDB, 0x40,  // 设置 VCOMH 电压
        0xA4,        // 按显存内容显示
        0xA6,        // 正常显示（不反色）
    };

    HAL_Delay(200);     // 等屏幕上电稳定

    for (unsigned i = 0; i < sizeof initCmds; i++)
    {
        OLED_WriteCmd(initCmds[i]);
    }
    OLED_Clear();               // 先把屏幕清空
    OLED_WriteCmd(0xAF);        // 最后打开显示
}
