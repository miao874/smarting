/*============================================================================
 * dht11.c —— DHT11 单总线驱动（奥松电子 DHT11 说明书 2022-12 版）
 *
 * 时序要点（来自说明书表6/表7）：
 *   起始信号 : 主机拉低 18~30ms（这里用 20ms），再释放 20us
 *   响应信号 : 传感器拉低 83us + 拉高 87us
 *   数据      : 40bit 高位先传 = 湿度高8 + 湿度低8 + 温度高8 + 温度低8 + 校验8
 *   位"0"    : 低 54us + 高 24us
 *   位"1"    : 低 54us + 高 71us
 *   校验      : 前 4 字节之和 = 第 5 字节
 *   采样间隔  : 两次通信至少 2s（本驱动在 main 里控制）
 *
 * 微秒延时用 volatile 空循环实现：本工程的精简版 core_cm3.h 没有 DWT
 * 寄存器定义，故不依赖 DWT，改用按 SystemCoreClock 校准的空循环。
 * volatile 保证循环不被编译器优化掉；若时序偏差大，微调 DHT11_US_LOOP。
 *==========================================================================*/
#include "dht11.h"

/* 72MHz 下 1us 约需 8~9 次 volatile 递减循环，留出余量取 8 */
#define DHT11_US_LOOP   8u

/* ---------- 微秒延时：volatile 空循环（不依赖 DWT） ---------- */
static void Delay_us(uint32_t us)
{
    volatile uint32_t n;
    while (us--) {
        n = DHT11_US_LOOP;
        while (n--) {
            /* 空转 */
        }
    }
}

/* ---------- 单总线方向切换：输出(主机驱动) / 输入(释放总线) ---------- */
/* DHT11 数据线需开漏/双向：主机拉低用推挽输出，读时切回上拉输入 */
static void DHT11_IO_Out(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = DHT11_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;   /* 推挽输出，快速拉低 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

static void DHT11_IO_In(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin  = DHT11_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;       /* 上拉输入，总线空闲为高 */
    GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

#define DHT11_LOW()     GPIO_ResetBits(DHT11_PORT, DHT11_PIN)
#define DHT11_HIGH()    GPIO_SetBits(DHT11_PORT, DHT11_PIN)
#define DHT11_READ()    GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN)

/* 等待某个电平出现，带超时（返回 1=等到，0=超时） */
static uint8_t Wait_Level(uint8_t level, uint16_t us_timeout)
{
    uint16_t i;
    for (i = 0; i < us_timeout; i++) {
        if (DHT11_READ() == level) {
            return 1;
        }
        Delay_us(1);
    }
    return 0;
}

void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(DHT11_CLK, ENABLE);
    DHT11_IO_In();            /* 空闲时释放总线（上拉为高） */
    DHT11_HIGH();
}

/*----------------------------------------------------------------------------
 * DHT11_Read：发起一次通信并读取温湿度
 * 返回 0=成功；1=无响应低；2=无响应高；3=数据位超时；4=校验失败
 *---------------------------------------------------------------------------*/
uint8_t DHT11_Read(DHT11_Data_t *data)
{
    uint8_t buf[5] = {0};
    uint8_t i, j;

    /* 1. 主机发起始信号：拉低 20ms，再释放 20us */
    DHT11_IO_Out();
    DHT11_LOW();
    Delay_us(20000);
    DHT11_HIGH();
    Delay_us(20);

    /* 2. 切输入，等待传感器应答：先低 83us，再高 87us */
    DHT11_IO_In();
    if (!Wait_Level(0, 100)) return 1;    /* 等响应低电平 */
    if (!Wait_Level(1, 100)) return 2;    /* 等响应高电平结束 */

    /* 3. 读 40bit（5 字节，高位先传）
          每位 = 低 54us + 高电平（位"0"约 24us / 位"1"约 71us）。
          正确采样点：等低电平结束->变高后，再延时 40us 读电平——
          位"0"的高只有 24us，40us 时已变低读到 0；
          位"1"的高有 71us，40us 时仍为高读到 1。 */
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 8; j++) {
            if (!Wait_Level(0, 100)) return 3;    /* 等本位的低电平开始 */
            if (!Wait_Level(1, 100)) return 3;    /* 等低电平结束（变高） */
            Delay_us(40);                         /* 进入高电平 40us 后采样 */
            buf[i] <<= 1;
            if (DHT11_READ() == 1) {               /* 仍为高 -> 位"1" */
                buf[i] |= 1;
            }
            /* 不额外延时：下一轮 Wait_Level(0) 会等本位高电平自然结束 */
        }
    }

    /* 4. 校验和：前四字节相加 = 第五字节 */
    if ((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]) != buf[4]) {
        return 4;
    }

    /* 5. 解析数据 */
    data->humi_int = buf[0];
    data->humi_dec = buf[1];
    data->temp_int = buf[2];
    data->temp_dec = buf[3] & 0x0F;
    data->sign     = (buf[3] & 0x80) ? 1 : 0;

    return 0;
}
