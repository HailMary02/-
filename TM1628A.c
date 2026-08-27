#include "includes\ca51f3sfr.h"
#include "TM1628A.h"
#include "io_init.h"


// 全局显存镜像数组 (索引对应关系：
// 0~1:GRID1/COM1  2~3:GRID2/COM2  4~5:GRID3/COM3  6~7:GRID4/COM4
// 8~9:GRID5/空    10~11:GRID6/COM6(数码管十位)  12~13:GRID7/COM5(数码管个位)
unsigned char tm1628_vram[14] = {0};
bit tm_refresh_lock = 0;                    //  显存锁

/*引脚控制函数*/
void TM_STB_Set(unsigned char sta) { if(sta) TM_STB_H; else TM_STB_L; }
void TM_CLK_Set(unsigned char sta) { if(sta) TM_CLK_H; else TM_CLK_L; }
void TM_DAT_Set(unsigned char sta) { if(sta) TM_DAT_H; else TM_DAT_L; }

/*----------------------------------------------------------------
                    TM1628A_US级函数
----------------------------------------------------------------*/
void TM1628A_DelayUs(unsigned char n)
{
	unsigned char i;
  while(n--)
	{
		for(i=0;i<25;i++);
	}
}

/*----------------------------------------------------------------
                   TM1628A_写入数据函数
----------------------------------------------------------------*/
void TM1628A_WriteByte(unsigned char dat)
{
	unsigned char i;
	TM_CLK_Set(0);                  // 将CLK线拉低
	
	for(i = 0; i < 8; i++)           // 发生一字节数据  
	{
		if(dat & 0X01)                 // 低位先行
		{ TM_DAT_Set(1); }
		else
		{ TM_DAT_Set(0); }
		
		TM1628A_DelayUs(2);
		TM_CLK_Set(1);;                // 将时钟线拉高以锁存数据
		TM1628A_DelayUs(2);
		TM_CLK_Set(0);                 // 将CLK线拉低以允许数据进行变化
		TM1628A_DelayUs(2);
		
		dat >>= 1;
	}
}

/*----------------------------------------------------------------
                   TM1628A_数据清除函数
----------------------------------------------------------------*/
void TM1628A_Clear(void)
{
	unsigned char i;
	
	TM1628A_WriteByte(DATADIR0);      // 向显示地址寄存器写数据，地址自动递增
	
	TM_STB_Set(0);                    // 将片选信号拉低，以允许数据开始传输
	TM1628A_WriteByte(GRID1_ADDR);    // 写入起始地址
	
	for(i = 0; i < 14; i++)
	{
		 TM1628A_WriteByte(0x00);       // 14位全写入0
	}
	
	TM_STB_Set(1);                    // 将片选信号拉高，以允许结束
}

/*----------------------------------------------------------------
                   TM1628A_发送指令函数
----------------------------------------------------------------*/
void TM1628A_WriteCmd(unsigned char cmd)
{
	bit  et0_backup = ET0;
	ET0 = 0;
	
  TM_STB_Set(0);             // 将片选信号拉低，以允许数据开始传输
	TM1628A_WriteByte(cmd);    // 写入指令
	TM_STB_Set(1);             // 将片选信号拉高，以允许结束
	
	ET0 =  et0_backup;
}

/*----------------------------------------------------------------
                   TM1628A_LED状态函数
----------------------------------------------------------------*/
void TM1628A_DisplayGrid(unsigned char addr,unsigned char seg_low,unsigned char seg_high)
{
	TM1628A_WriteCmd(DATADIR1);       // 写模式+固定地址
	
	TM_STB_Set(0);                    // 将片选信号拉低，以允许数据开始传输
	TM1628A_WriteByte(addr);          // 写入目标地址
	TM1628A_WriteByte(seg_low);       // 写入段码低字节
	TM1628A_WriteByte(seg_high);      // 写入段码高字节
	TM_STB_Set(1);                    // 将片选信号拉高，以允许结束
}

/*----------------------------------------------------------------
                   TM1628A_LED全亮函数
----------------------------------------------------------------*/
void TM1628A_DisplayON(void)
{
	unsigned char i;
	
	TM1628A_WriteByte(DATADIR0);      // 向显示地址寄存器写数据，地址自动递增
	
	 TM_STB_Set(0);                   // 将片选信号拉低，以允许数据开始传输

	TM1628A_WriteByte(GRID1_ADDR);    // 写入起始地址
	
	for(i = 0; i < 7; i++)
	{
		TM1628A_WriteByte(0xFC);        // 14位全写入1
		TM1628A_WriteByte(0x03);
	}
	
	 TM_STB_Set(1);                   // 将片选信号拉高，以允许结束
}

/*-----------------------------------------------------------------------
  将显存镜像全部刷新TM1628芯片
  修改VRAM必须调用此函数，硬件显示才会更新
-----------------------------------------------------------------------*/
void TM1628A_Refresh(void)
{
    unsigned char i;
	  bit et0_backup = ET0;
	  ET0 = 0;

    TM1628A_WriteCmd(DATADIR0);
    
    TM_STB_Set(0);
    TM1628A_WriteByte(GRID1_ADDR);
	
    for(i = 0; i < 14; i++)
    {
      TM1628A_WriteByte(tm1628_vram[i]);
    }
    TM_STB_Set(1);
		
		ET0 = et0_backup;
}

/*---------------------------------------------------------------------
                   TM1628A初始化函数
---------------------------------------------------------------------*/
void TM1628A_Init(void)
{
	TM_STB_Set(1);
  TM_CLK_Set(1);
  TM_DAT_Set(1);
	
  TM1628A_WriteCmd(DISPMODE7);      // 设置为显示模式
	TM1628A_Clear();                  // 清除，上电必须
	TM1628A_WriteCmd(BRIGHTNESS_5);   // 设为5级亮度
}