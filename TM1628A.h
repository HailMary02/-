#ifndef _TM1628A_H
#define _TM1628A_H

//---------------------------------------
// 用于配置段位组合
#define DISPMODE4        0X00      // 4个公共位/13位段输出
#define DISPMODE5        0X01      // 5个公共位/12位段输出
#define DISPMODE6        0X02      // 6个公共位/11位段输出
#define DISPMODE7        0X03      // 7个公共位/10位段输出

//----------------------------------------
// 配置数据读写方向
#define DATADIR0         0X40      // 向显示地址寄存器写数据，地址自动递增
#define DATADIR1         0X44      // 向显示地址寄存器写数据，地址固定不变
#define DATADIR2         0X42      // 读取键盘扫描寄存器的5字节数据

//----------------------------------------
// 控制显示开关，8级占空比亮度调节
#define DISPLAY_OFF        0X80      // 显示关闭
#define BRIGHTNESS_1       0X88      // 1级
#define BRIGHTNESS_2       0X89      // 2级
#define BRIGHTNESS_3       0X8A      // 3级
#define BRIGHTNESS_4       0X8B      // 4级
#define BRIGHTNESS_5       0X8C      // 5级
#define BRIGHTNESS_6       0X8D      // 6级
#define BRIGHTNESS_7       0X8E      // 7级
#define BRIGHTNESS_8       0X8F      // 8级

//-----------------------------------------
// LED位选显存寄存器
#define GRID1_ADDR         0XC0      // 起始地址
#define GRID2_ADDR         0XC2
#define GRID3_ADDR         0XC4
#define GRID4_ADDR         0XC6
#define GRID5_ADDR         0XC8
#define GRID6_ADDR         0XCA
#define GRID7_ADDR         0XCC

//-----------------------------------------
// 硬件COM对应地址
#define COM1_ADDR        GRID1_ADDR   // 指示灯第1组
#define COM2_ADDR        GRID2_ADDR   // 指示灯第1组
#define COM3_ADDR        GRID3_ADDR   // 指示灯第1组
#define COM4_ADDR        GRID4_ADDR   // 指示灯第1组
#define DIGIT1_ADDR      GRID7_ADDR   // 数码管第0位(个位,COM5)
#define DIGIT0_ADDR      GRID6_ADDR   // 数码管第1位(十位,COM6)

// ==============================================
// 指示灯位操作定义 (基于显存镜像)
// ==============================================
// 指示灯组(对应硬件 COM1~COM4)
#define LED_GROUP_1     0   // 第一组指示灯 COM1 -> GRID1  白色
#define LED_GROUP_2     1   // 第一组指示灯 COM2 -> GRID2  红色
#define LED_GROUP_3     2   // 第一组指示灯 COM3 -> GRID3  白色
#define LED_GROUP_4     3   // 第一组指示灯 COM4 -> GRID4  红色

// 单LED位掩码(16位格式:低8位=SEG1~SEG8字节,高8位=SEG9~SEG10字节)
#define LED_A           0x0040  // A灯 / a段    SEG7, 低字节 bit6
#define LED_B           0x0080  // B灯 / b段    SEG8, 低字节 bit7
#define LED_C           0x0020  // C灯 / c段    SEG6, 低字节 bit5
#define LED_D           0x0004  // D灯 / d段    SEG3, 低字节 bit2
#define LED_E           0x0008  // E灯 / e段    SEG4, 低字节 bit3
#define LED_F           0x0100  // F灯 / f段    SEG9, 高字节 bit0
#define LED_G           0x0200  // G灯 / g段    SEG10,高字节 bit1
#define LED_DP          0x0010  // DP灯 /小数点 SEG5, 低字节 bit4

// ------------------- 位操作宏 -------------------
// 点亮指定组的指定LED(支持多个LED按位或,如 LED_A|LED_B)
#define LED_SET_ON(group, led)   do { \
    tm1628_vram[(group)*2]     |= (unsigned char)((led) & 0xFF); \
    tm1628_vram[(group)*2 + 1] |= (unsigned char)((led) >> 8);   \
} while(0)

// 熄灭指定组的指定LED
#define LED_SET_OFF(group, led)  do { \
    tm1628_vram[(group)*2]     &= (unsigned char)~((led) & 0xFF); \
    tm1628_vram[(group)*2 + 1] &= (unsigned char)~((led) >> 8);   \
} while(0)

// 翻转指定组的指定LED状态
#define LED_TOGGLE(group, led)   do { \
    tm1628_vram[(group)*2]     ^= (unsigned char)((led) & 0xFF); \
    tm1628_vram[(group)*2 + 1] ^= (unsigned char)((led) >> 8);   \
} while(0)

// 查询指定LED是否点亮(返回非0=点亮)
#define LED_IS_ON(group, led)    ( (tm1628_vram[(group)*2] & (unsigned char)((led) & 0xFF)) || (tm1628_vram[(group)*2 + 1] & (unsigned char)((led) >> 8)) )

// ------------------- 整组操作宏 -------------------
// 指定组所有LED点亮
#define LED_GROUP_ALL_ON(group)  do {  \
    tm1628_vram[(group)*2]     = 0xFC; \
    tm1628_vram[(group)*2 + 1] = 0x03; \
} while(0)

// 指定组所有LED熄灭
#define LED_GROUP_ALL_OFF(group) do {  \
    tm1628_vram[(group)*2]     = 0x00; \
    tm1628_vram[(group)*2 + 1] = 0x00; \
} while(0)

//----------- 高低字节段码表 ------------------------
static const unsigned char code seg_table_low[10] = 
{
	 0xEC, 0xA0, 0xCC, 0xE4, 0xA0,
   0x64, 0x6C, 0xE0, 0xEC, 0xE4
};
 static const unsigned char code seg_table_high[10] =
{
	 0x01, 0x00, 0x02, 0x02, 0x03,
   0x03, 0x03, 0x00, 0x03, 0x03
};

// ------------------- 全局函数声明 -------------------
extern unsigned char tm1628_vram[14];   // 7*2字节 = 14字节显存镜像
void TM1628A_Refresh(void);             // 将镜像显存同步到芯片


void TM1628A_Init(void);
void TM1628A_Clear(void);
void TM1628A_DisplayON(void);
void TM1628A_WriteCmd(unsigned char cmd);
void TM1628A_WriteByte(unsigned char dat);
void TM1628A_DisplayGrid(unsigned char addr,unsigned char seg_low,unsigned char seg_high);

void TM1628A_ShowDigit(unsigned char addr, unsigned char num, unsigned char dp_en);
void TM1628A_ShowNumber(unsigned char num, unsigned char dp_pos);

void UpdateSingleGrid(unsigned char grid_addr, unsigned char segl, unsigned char segh);
void UpdateTempDisp(unsigned char dp_ten, unsigned char dp_one);

void TM1628A_Guard(void);

void TM1628A_DelayUs(unsigned char n);
#endif