#ifndef _MAIN_C_
#define _MAIN_C_
/*********************************************************************************************************************/
#include "ca51f_config.h"
#include "includes\ca51f3sfr.h"
#include "includes\ca51f3xsfr.h"
#include "includes\gpiodef_f3.h"

#include "Library\includes\delay.h"
#include "Library\includes\uart.h"
#include "Library\includes\system_clock.h"
#include "Library\Includes\rtc.h"	
#include "Library\Includes\pwm.h"	
#include "includes\system.h"
#include "Library\includes\adc.h"
#include "Library\includes\wdt.h"
/*********************************************************************************************************************/
#include "TS_Lib\Includes\ts_configuration.h"
#include "TS_Lib\Includes\ts_def.h"
#include "TS_Lib\Includes\ts_api.h"
#include "TS_Lib\Includes\ts_service.h"
/*********************************************************************************************************************/
#include "service.h"
#include "TM1628A.h"
#include "io_init.h"
/*********************************************************************************************************************/
unsigned char         disp_dir = 0;               // 功能转换序列
volatile unsigned int adc_cnt  = 0;               // ADC计时
volatile unsigned int Sys_Init = 2000;            // 上电初始化序列
unsigned char         active_func = 0;            // 记录当前激活功能，0=无功能
extern unsigned char  AdcData;                    // 获取ADC采样值
extern signed char    NtcData;                    // 获取到的温度值
extern bit            adc_disp_flag;              // ADC显示时标

unsigned char          TEMP_OR_TIMING = 1;        // 温度或计时标志位
volatile unsigned char JS_30S_CNT = 30;           // 待机30秒计时

unsigned char JS_15S_CNT = 15;

							
/*---------------------------------------------------------------------------------------------------------*/
#define INT_TIME_T0			100			   // 定时时间，单位为us
#define	TH_VAL_T0				(unsigned char)((0x2000 - (INT_TIME_T0*(FOSC/500))/12000)>>5)
#define	TL_VAL_T0				(unsigned char)(0x2000 - (INT_TIME_T0*(FOSC/500))/12000)&0x1F
	
#define INT_TIME_T1			2000			  // 定时时间，单位为us
#define	TH_VAL_T1				(unsigned char)((0x10000 - (INT_TIME_T1*(FOSC/1000))/12000)>>8)
#define	TL_VAL_T1				(unsigned char)(0x10000 - (INT_TIME_T1*(FOSC/1000))/12000)
/*-------------------------------------------------------------------------------------------------------------------------*/
volatile unsigned char  Tx_69_Num = 0;							//二线制 发送次数，==0 停止发射
volatile unsigned char  inc_num;										//[69协议] 一次有效指令变化一次
volatile unsigned char  Protocol_Stat = 0;					//二线69协议，发送状态字
volatile unsigned char  protocol_count = 0;					//二线69协议，高低电平延时值
volatile unsigned long  tx_reg;											//二线69协议，长整型4字节（发送字节）
volatile unsigned char  tw_count;										//二线69协议，脉宽延时值
volatile unsigned char  protocol_len;								//二线69协议，发送字长度计数
volatile unsigned char  tx_busy = 0;                //发送忙表示位
/*-------------------------------------------------------------------------------------------------------------------------*/

/********************************************************************************************************
说明：
------------------------------------------------------------------------------------------------------------
1.ts_configuration.h是触摸的配置文件，可在配置文件中设置触摸通道、灵敏度等。详见ts_configuration.h中的说明。
------------------------------------------------------------------------------------------------------------
2.如果需要使用UART来调试，可在ca51f5_config.h中打开宏定义UART0_EN
------------------------------------------------------------------------------------------------------------
3.触摸库对外的数据接口为KeysFlagSN，用户可根据KeysFlagSN的值来判断触摸键是否按下（如果触摸键按下，KeysFlagSN
的对应位一直为1，触摸键松开，对应位变为0），TS_Key是根据KeysFlagSN的值生成的按键消息，用户如不使用可忽略。
------------------------------------------------------------------------------------------------------------
4.使能了触摸省电模式后，在无按键时，在定义的时间后会进入省电模式，进入省电模式前会关闭TMC中断和触摸中断（注意，总
中断仍是开启的），在触摸省电模式下，CPU会进入STOP模式，在被触摸唤醒后，程序在省电函数（TS_EnterSleepMode）的循环内运行（注意，触摸省电模式程序不
会在主循环内运行），在触摸省电模式下如果还要响应其他中断，用户需在进入触摸省电模式前自行开启其他中断，
如果需要退出省电模式，用户只需要在省电函数循环内加入条件判断，跳出循环即可。

变量TS_SleepEn是控制触摸省电模式的开关，如果希望程序在某些条件下不进入省电模式，只需在此条件下设置TS_SleepEn = 0；


------------------------------------------------------------------------------------------------------------
5.触摸外挂电容(即TK_CAP引脚连接电容)范围：6nF~50nF,建议值：20nF（即203）
------------------------------------------------------------------------------------------------------------
6.触摸引脚串联电阻范围：0~5K，建议值：1K欧姆，如果有抗对讲机等电磁干扰要求， 此电阻至少3K以上。
********************************************************************************************************/
unsigned char read_inner_trim(void)				
{
	unsigned char value;
	FSCMD = 0x80;	
	PTSH = 0x00;				
	PTSL = 0x24;      
	FSCMD = 0x81;						
	value = FSDAT;
	FSCMD = 0;
	return value;
}
void SystemInit(void)
{
#ifdef LVD_RST_ENABLE
	LVDCON = 0xc1;	//设置LVD复位电压为2V
#endif
#if (SYSCLK_SRC == PLL)
	Sys_Clk_Set_PLL(PLL_Multiple);	
#endif
#ifdef UART0_EN
	Uart0_Initial(UART0_BAUTRATE);
#endif
#ifdef UART1_EN
	Uart1_Initial(UART1_BAUTRATE);
#endif

#if (RTC_CLK_SELECT == IRCL)
//看门狗时钟源为IRCL
	CKCON |= ILCKE;															 		//使能IRCL
	WDCON  = WDTS(WDTS_IRCL) | WDRE(WDRE_reset);   	//设置看门狗时钟源为ILCKE，模式为复位模式
#elif (RTC_CLK_SELECT == XOSCL)	
	CKCON |= XLCKE;
	while(!(CKCON & XLSTA));
	WDCON  = WDTS(WDTS_XOSCL) | WDRE(WDRE_reset);   //设置看门狗时钟源为XOSCL，模式为复位模式
#endif
	WDVTHH = 0;																	 		//看门狗复位阈值高八位设置 当前值为5s	
	WDVTHL = 75;															 			//看门狗复位阈值低八位设置
	WDFLG =  0xA5;	
	
	
	ADCFGH = (ADCFGH&0xC0) | VTRIM(read_inner_trim());	//加载ADC内部基准校准值
}


/*-----------------------------------------------------------------------------
               IO初始化函数
-----------------------------------------------------------------------------*/
void io_Initialize(void)
{
	TKEY4_APP;
	TKEY5_APP;
	TKEY6_APP;
	TKEY7_APP;
	TKEY8_APP;
	TKEY9_APP;
	TKEY10_APP;
	TKEY11_APP;
	TKEY12_APP;
	TKEY13_APP;
	TKEY14_APP;
	TKEY15_APP;
	TKEY16_APP;
	TKEY17_APP;
	TKEY18_APP;
	TKEY19_APP;
	
	TM_DAT;
	TM_CLK;
	TM_STB;
	
	PIN_TX;
	DATA_TX_H;
	
	P30 = 1;
	P31 = 1;
}

/*--------------------------------------------------------------------------------------
                             【指示灯标志位初始化】
---------------------------------------------------------------------------------------*/
void Led_flag_init(void)
{
	
 led_dir.zhaom_flag    = 0;            // 照明
 led_dir.xyd_flag      = 0;            // 小夜灯
 led_dir.AIhw_flag     = 0;            // AI恒温
 led_dir.cqjw_flag     = 0;            // 超强净味
 led_dir.chuif_flag    = 0;            // 吹风
 led_dir.qn_flag       = 0;            // 强暖
 led_dir.rn_flag       = 0;            // 弱暖
 led_dir.add_flag      = 0;            // '+'符号
 led_dir.minus_flag    = 0;            // '-'符号
 led_dir.fenx_flag     = 0;            // 风向
 led_dir.huanq_flag    = 0;            // 换气
 led_dir.rgz_flag      = 0;            // 热干燥
 led_dir.lgz_flag      = 0;            // 凉干燥
 led_dir.jhcs_flag     = 0;            // 净化除湿
 led_dir.gfms_flag     = 0;            // 干发模式
	
	active_func = 0;
//	JS_30S_CNT  = 30;
}

/*--------------------------------------------------------------------------------------
                             【69协议数据帧装载】
---------------------------------------------------------------------------------------*/
void load_Protocol(unsigned char head, unsigned char control)
{
 unsigned char sum = 0;
 unsigned long l3,l2,l1,l0;	
 inc_num++;	
 if(inc_num >= 200) inc_num = 0;

 sum += head;  														//数据头
 sum +=	control;													//命令字
 sum += inc_num;													//一次有效指令变化一次
		
 head    = ~head;
 control = ~control;
 inc_num = ~inc_num;
 sum     = ~sum;
 
 l3  = head;	
 l3  <<= 24;
 l2  = control;
 l2 <<= 16;
 l1  = inc_num;
 l1 <<= 8;
 l0  = sum;
 tx_reg = l3 + l2 + l1 + l0;
 
 Tx_69_Num = 2;														//置发射2次 标志
 tx_busy = 1;                             //置位忙发送标志位
}

/*------------------------------------------------------------------------------------*/

/*--------------------------------------------------------------------------------------
                             【定时器 0 】
---------------------------------------------------------------------------------------*/
void Timer0_Init()
{
  TMOD = (TMOD&0xFC)|0x00; 				//模式选择: 定时器0，模式0。
	TH0 = TH_VAL_T0;    						//高8位装初值
	TL0 = TL_VAL_T0;    						//低8位装初值
	
	TR0 = 1;       //定时器0使能  
	ET0 = 1;       //定时器0中断使能
	PT0 = 0;       //设置定时器0中断优先级为高优先级
}
/*-------------------------------------------------------------------------------------*/

/*--------------------------------------------------------------------------------------
                             【定时器 1 】
---------------------------------------------------------------------------------------*/
void Timer1_Init()
{
  TMOD = (TMOD&0xFC)|0x10; 				//模式选择: 定时器1，模式1。
	TH1 = TH_VAL_T1;    						//高8位装初值
	TL1 = TL_VAL_T1;    						//低8位装初值
	
	TR1 = 1;       //定时器1使能  
	ET1 = 1;       //定时器1中断使能
	PT1 = 1;       //设置定时器1中断优先级为低优先级
}
/*-------------------------------------------------------------------------------------*/

/*--------------------------------------------------------------------------------------
                             【ADC初始化】
---------------------------------------------------------------------------------------*/
void ADC_Init()
{
	P12F = 5;																			    //设置 P12 为 ADC 引脚
  ADCON   = AST(0) | ADIE(1) | HTME(7) | VSEL(1);		//使能 ADC 中断，设置采样周期，选择 VDD 为参考电压
	ADCFGH = AOPS(NO_AMP) | VTRIM(read_inner_trim()); //加载内部1.5V校准值
  ADCFGL  = ACKD(7) | ADCALE(0) | ADCHS(ADC_CH2);	  //设置 ADC 时钟分频，选择 ADC 通道为 ADC2
  ADCON  |= AST(1); 																//启动 AD 转换
  INT2EN  = 1; 																			//INT2 中断使能
}
/*-------------------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
                数码管显示函数
-----------------------------------------------------------------------------*/
void TM_DisplayEn(void)
{
		unsigned char dp_ten,dp_one;
		unsigned char show = 0;
	
		if(TEMP_OR_TIMING == 1)
		{ dp_ten = 0x10; dp_one = 0x00; 
		  show = NtcData; }
		
		else if(TEMP_OR_TIMING == 2 ||  TEMP_OR_TIMING == 3)
		{ 
			if(TEMP_OR_TIMING == 2)
			{  dp_ten = 0x00; 
				 dp_one = 0x10; 
		     show = JS_30S_CNT; }
			
			else if(TEMP_OR_TIMING == 3)
			{
				dp_ten = 0x00; 
				dp_one = 0x10; 
		    show = JS_15S_CNT;
			}
		}
		
		else
		{ dp_ten = 0x00; dp_one = 0x00; }
		
		tm1628_vram[10] = seg_table_low[show  % 10] | dp_one;
		tm1628_vram[11] = seg_table_high[show % 10];
		tm1628_vram[12] = seg_table_low[show  / 10] | dp_ten;
		tm1628_vram[13] = seg_table_high[show / 10];
	
}

/*-------------------------------------------------------------------
                  照明动作
-------------------------------------------------------------------*/
void Turn_Lighting(void)
{
	led_dir.zhaom_flag = ~led_dir.zhaom_flag;
	if(led_dir.zhaom_flag)
	{
		LED_SET_ON(LED_GROUP_2, LED_F);
		LED_SET_OFF(LED_GROUP_1, LED_F);
		load_Protocol(0x69, 0x01);
	}
	else
	{
		LED_SET_ON(LED_GROUP_1, LED_F);
		LED_SET_OFF(LED_GROUP_2, LED_F);
		load_Protocol(0x69, 0x81);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                  小夜灯动作
-------------------------------------------------------------------*/
void Turn_Nightlight(void)
{ 
	led_dir.xyd_flag = ~led_dir.xyd_flag;
	
	if(led_dir.xyd_flag)
	{
		LED_SET_ON(LED_GROUP_4, LED_F);
		LED_SET_OFF(LED_GROUP_3, LED_F);
	}
	else
	{
		LED_SET_ON(LED_GROUP_3, LED_F);
		LED_SET_OFF(LED_GROUP_4, LED_F);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                 AI恒温
-------------------------------------------------------------------*/
void Turn_AI_Constant_Temperature(void)
{ 
	led_dir.AIhw_flag = ~led_dir.AIhw_flag;
	
	if(led_dir.AIhw_flag)
	{
		LED_SET_ON(LED_GROUP_2, LED_G);
		LED_SET_OFF(LED_GROUP_1, LED_G);
	}
	else
	{
		LED_SET_ON(LED_GROUP_1, LED_G);
		LED_SET_OFF(LED_GROUP_2, LED_G);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                  超强净味动作
-------------------------------------------------------------------*/
void Turn_SuperStrong_OdorRemoval(void)
{ 
	led_dir.cqjw_flag = ~led_dir.cqjw_flag;
	
	if(led_dir.cqjw_flag)
	{
		LED_SET_ON(LED_GROUP_4, LED_G);
		LED_SET_OFF(LED_GROUP_3, LED_G);
	}
	else
	{
		LED_SET_ON(LED_GROUP_3, LED_G);
		LED_SET_OFF(LED_GROUP_4, LED_G);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                 吹风动作
-------------------------------------------------------------------*/
void Turn_Blow_dry(void)
{ 
	led_dir.chuif_flag = ~led_dir.chuif_flag;
	
	if(led_dir.chuif_flag)
	{
		LED_SET_ON(LED_GROUP_2, LED_A);
		LED_SET_OFF(LED_GROUP_1, LED_A);
		load_Protocol(0x69, 0x02);
	}
	else
	{
		LED_SET_ON(LED_GROUP_1, LED_A);
		LED_SET_OFF(LED_GROUP_2, LED_A);
		load_Protocol(0x69, 0x82);
		
		Js_dir.Js_15s_flag = 0;
		TEMP_OR_TIMING = 1;
		
		if(Js_dir.Js_30s_flag == 0)
		{
			Js_dir.Js_Start = 0;
		}
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                 强暖动作
-------------------------------------------------------------------*/
void Turn_StrongWarmth(void)
{ 
	led_dir.qn_flag = ~led_dir.qn_flag;
	
	if(led_dir.qn_flag)
	{
		LED_SET_ON(LED_GROUP_4, LED_A);
		LED_SET_OFF(LED_GROUP_3, LED_A);
		load_Protocol(0x69, 0x04);
	}
	else
	{
		LED_SET_ON(LED_GROUP_3, LED_A);
		LED_SET_OFF(LED_GROUP_4, LED_A);
		load_Protocol(0x69, 0x84);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                 弱暖动作
-------------------------------------------------------------------*/
void Turn_MildWarmth(void)
{ 
	led_dir.rn_flag = ~led_dir.rn_flag;
	
	if(led_dir.rn_flag)
	{
		LED_SET_ON(LED_GROUP_2, LED_B);
		LED_SET_OFF(LED_GROUP_1, LED_B);
		load_Protocol(0x69, 0x05);
	}
	else
	{
		LED_SET_ON(LED_GROUP_1, LED_B);
		LED_SET_OFF(LED_GROUP_2, LED_B);
		load_Protocol(0x69, 0x85);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                 '+'动作
-------------------------------------------------------------------*/
void Turn_AddaSymbol(void)
{ 
	led_dir.add_flag = ~led_dir.add_flag;
	
	if(led_dir.add_flag)
	{
		LED_SET_ON(LED_GROUP_4, LED_B);
		LED_SET_OFF(LED_GROUP_3, LED_B);
	}
	else
	{
		LED_SET_ON(LED_GROUP_3, LED_B);
		LED_SET_OFF(LED_GROUP_4, LED_B);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                 '-'动作
-------------------------------------------------------------------*/
void Turn_MinusSign(void)
{ 
	led_dir.minus_flag = ~led_dir.minus_flag;
	
	if(led_dir.minus_flag)
	{
		LED_SET_ON(LED_GROUP_2, LED_E);
		LED_SET_OFF(LED_GROUP_1, LED_E);
	}
	else
	{
		LED_SET_ON(LED_GROUP_1, LED_E);
		LED_SET_OFF(LED_GROUP_2, LED_E);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                 风向动作
-------------------------------------------------------------------*/
void Turn_Winddirec(void)
{ 
	led_dir.fenx_flag = ~led_dir.fenx_flag;
	
	if(led_dir.fenx_flag)
	{
		LED_SET_ON(LED_GROUP_4, LED_E);
		LED_SET_OFF(LED_GROUP_3, LED_E);
	}
	else
	{
		LED_SET_ON(LED_GROUP_3, LED_E);
		LED_SET_OFF(LED_GROUP_4, LED_E);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                 换气动作
-------------------------------------------------------------------*/
void Turn_Ventilation(void)
{ 
	led_dir.huanq_flag = ~led_dir.huanq_flag;
	
	if(led_dir.huanq_flag)
	{
		LED_SET_ON(LED_GROUP_4, LED_DP);
		LED_SET_OFF(LED_GROUP_3, LED_DP);
		
		if(led_dir.chuif_flag == 1)                // 先判断吹风是否开启
		{
			JS_15S_CNT = 15;                         // 如果开启先进入关闭吹风定时10秒
			Js_dir.Js_15s_flag = 1;
			TEMP_OR_TIMING = 3;                      // 数码管显示计秒数
			Js_dir.Js_Start = 1;
		}
		else
		{
			load_Protocol(0x69, 0x03);               // 否则直接开启换气
		}
	}
	else
	{
		Js_dir.Js_15s_flag = 0;               // 关闭换气，终止吹风15秒计时
		TEMP_OR_TIMING = 1;
		
		LED_SET_ON(LED_GROUP_3, LED_DP);
		LED_SET_OFF(LED_GROUP_4, LED_DP);
		
		load_Protocol(0x69, 0x83);
		
		if(Js_dir.Js_30s_flag == 0)
		{
			Js_dir.Js_Start = 0;
		}
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                 热干燥动作
-------------------------------------------------------------------*/
void Turn_HotDry(void)
{ 
	led_dir.rgz_flag = ~led_dir.rgz_flag;
	
	if(led_dir.rgz_flag)
	{
		LED_SET_ON(LED_GROUP_2, LED_DP);
		LED_SET_OFF(LED_GROUP_1, LED_DP);
	}
	else
	{
		LED_SET_ON(LED_GROUP_1, LED_DP);
		LED_SET_OFF(LED_GROUP_2, LED_DP);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                凉干燥动作
-------------------------------------------------------------------*/
void Turn_CoolDry(void)
{ 
	led_dir.lgz_flag = ~led_dir.lgz_flag;
	
	if(led_dir.lgz_flag)
	{
		LED_SET_ON(LED_GROUP_2, LED_C);
		LED_SET_OFF(LED_GROUP_1, LED_C);
	}
	else
	{
		LED_SET_ON(LED_GROUP_1, LED_C);
		LED_SET_OFF(LED_GROUP_2, LED_C);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                 净化除湿动作
-------------------------------------------------------------------*/
void Turn_PurifyDehumidify(void)
{ 
	led_dir.jhcs_flag = ~led_dir.jhcs_flag;
	
	if(led_dir.jhcs_flag)
	{
		LED_SET_ON(LED_GROUP_4, LED_C);
		LED_SET_OFF(LED_GROUP_3, LED_C);
	}
	else
	{
		LED_SET_ON(LED_GROUP_3, LED_C);
		LED_SET_OFF(LED_GROUP_4, LED_C);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                 干发模式动作
-------------------------------------------------------------------*/
void Turn_DryingMode(void)
{ 
	led_dir.gfms_flag = ~led_dir.gfms_flag;
	
	if(led_dir.gfms_flag)
	{
		LED_SET_ON(LED_GROUP_4, LED_D);
		LED_SET_OFF(LED_GROUP_3, LED_D);
	}
	else
	{
		LED_SET_ON(LED_GROUP_3, LED_D);
		LED_SET_OFF(LED_GROUP_4, LED_D);
	}
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                待机动作
-------------------------------------------------------------------*/
void Turn_Standby(void)
{ 
	led_dir.Standby_flag = 1;
	TEMP_OR_TIMING = 2;
	Js_dir.Js_Start = 1;
	Js_dir.Js_30s_flag = 1;
	
	LED_GROUP_ALL_OFF(LED_GROUP_1);
	LED_GROUP_ALL_OFF(LED_GROUP_2);
	LED_GROUP_ALL_OFF(LED_GROUP_3);
	LED_GROUP_ALL_OFF(LED_GROUP_4);
	
	LED_SET_ON(LED_GROUP_2, LED_D);
	LED_SET_OFF(LED_GROUP_1, LED_D);
	
	Led_flag_init();
	
	disp_dir = 0;
}

/*-------------------------------------------------------------------
                清除上次LED状态
-------------------------------------------------------------------*/
void Clear_last_session(void)
{   
	  TEMP_OR_TIMING = 1;
	  JS_30S_CNT = 30;
	  JS_15S_CNT = 15;
	  Js_dir.Js_TimerCnt = 0;
	  Js_dir.Js_Start = 0;
	  Js_dir.Js_30s_flag  = 0;
	  Js_dir.Js_15s_flag = 0;
	
		LED_GROUP_ALL_OFF(LED_GROUP_2);
		LED_GROUP_ALL_OFF(LED_GROUP_4);
	  
	  LED_SET_ON(LED_GROUP_1, LED_D);
		LED_SET_OFF(LED_GROUP_2, LED_D);
}

/*-------------------------------------------------------------------
               倒计时函数
-------------------------------------------------------------------*/
void Countdown(void)
{
		if(Js_dir.Js_Start)
		{
				if(Js_dir.Js_TimerCnt >= 500)
				{
					Js_dir.Js_TimerCnt = 0;
					
					if(Js_dir.Js_30s_flag == 1)          // 如果是待机的话就计时三十秒
					{ JS_30S_CNT--; }
					
					if(Js_dir.Js_15s_flag == 1)          // 如果是吹风关闭就计时15秒
					{
						JS_15S_CNT--;
						led_dir.chuif_flag = ~led_dir.chuif_flag;
						
						if(led_dir.chuif_flag)
						{
							LED_SET_ON(LED_GROUP_2, LED_A);
		          LED_SET_OFF(LED_GROUP_1, LED_A);
						}
						else
						{
							LED_SET_ON(LED_GROUP_1, LED_A);
		          LED_SET_OFF(LED_GROUP_2, LED_A);
						}
						if(JS_15S_CNT == 0)
						{
							Js_dir.Js_15s_flag = 0;
							TEMP_OR_TIMING = 1;
							led_dir.chuif_flag = 0;
							
							LED_SET_ON(LED_GROUP_1, LED_A);
							LED_SET_OFF(LED_GROUP_2, LED_A);
							
							JS_15S_CNT = 15;
							
							load_Protocol(0x69, 0x82);          //----------------> 计时结束，发送吹风关闭指令
							
							if(Js_dir.Js_30s_flag == 0)
							{
								Js_dir.Js_Start = 0;
							}
						}
					}
				
					if(JS_30S_CNT == 0)
					{
						Clear_last_session();
					}
				}
		}
}

/*----------------------------------------------------------------------------------------------------------
                                         函数动作转换
-----------------------------------------------------------------------------------------------------------*/
void CmdSend_Function(void)
{
   if(disp_dir == 0)
	 {return;}
	 
	 if(active_func != disp_dir && disp_dir != 11)           // 切换到全新功能：先清除上一个功能的开启指示灯
	 { Clear_last_session();
		 active_func = disp_dir; }
	 
	 switch(disp_dir)
	 {
		 case 1:    Turn_Lighting();     break;                                // 照明
		 
		 case 2:    Turn_Nightlight();   break;                                // 小夜灯
		 
		 case 3:    Turn_AI_Constant_Temperature();    break;                  // AI恒温   
		 
		 case 4:    Turn_SuperStrong_OdorRemoval();    break;                  // 超强净味
		 
		 case 5:    Turn_Blow_dry();       break;                              // 吹风
		 
		 case 6:    Turn_StrongWarmth();   break;                              // 强暖
		 
		 case 7:    Turn_MildWarmth();     break;                              // 弱暖
		 
		 case 8:    Turn_AddaSymbol();     break;                              // '+'
		 
		 case 9:    Turn_MinusSign();      break;                              // '-'
		 
		 case 10:   Turn_Winddirec();      break;                              // 风向
		 
		 case 11:   Turn_Ventilation();    break;                              // 换气
		 
		 case 12:   Turn_HotDry();         break;                              // 热干燥
		 
		 case 13:   Turn_CoolDry();        break;                              // 凉干燥
		 
		 case 14:   Turn_PurifyDehumidify();   break;                          // 净化除湿
		 
		 case 15:   Turn_DryingMode();         break;                          // 干发模式
		 
		 case 16:   Turn_Standby();            break;                          // 待机
		 
		 default :  break;
		 
	 }
}

/*---------------------------------------------------------------------------------------------------------------------
                                        MAIN
---------------------------------------------------------------------------------------------------------------------*/
void main(void)
{
	SystemInit();
	io_Initialize();
	Led_flag_init();
  TM1628A_Init();
	Timer0_Init();
	Timer1_Init();
	ADC_Init();
	
	EA = 1;

	TS_init();	
	
	LED_GROUP_ALL_ON(LED_GROUP_1);
	LED_GROUP_ALL_ON(LED_GROUP_2);
	LED_GROUP_ALL_ON(LED_GROUP_3);
	LED_GROUP_ALL_ON(LED_GROUP_4);
	while(Sys_Init)
	{
		WDFLG = 0XA5; 
		tm1628_vram[10] = seg_table_low[8];
		tm1628_vram[11] = seg_table_high[8];
		tm1628_vram[12] = seg_table_low[8];
		tm1628_vram[13] = seg_table_high[8];
	  TM1628A_Refresh();
	}
	LED_GROUP_ALL_OFF(LED_GROUP_1);
	LED_GROUP_ALL_OFF(LED_GROUP_2);
	LED_GROUP_ALL_OFF(LED_GROUP_3);
	LED_GROUP_ALL_OFF(LED_GROUP_4);
	
	Uart0_PutChar(0X40);

	while(1)
	{	
		WDFLG = 0XA5;
		TS_Action();
		Button_handling();
		CmdSend_Function();
		Read_NTC_Temp();
    TM_DisplayEn();
		Countdown();
		
    if(!tx_busy)		
		{ TM1628A_Refresh();}
			
	}
}

/*-------------------------------------------------------------------
                按键处理
-------------------------------------------------------------------*/
void Button_handling(void)
{
#if SUPPORT_WHEEL_SLIDER
		if(WheelSliderPosition != -1)
		{
			//当WheelSliderPosition不等于-1时， 表示滑条或圆环有触摸事件发生。WheelSliderPosition的值表示滑条或圆环的位置。
		}
#endif
#if SUPPORT_KEY
/*************************************************************************************************
变量KeysFlagSN是触摸库对外的数据接口，KeysFlagSN的每一位对应一个触摸键的状态，为1表示触摸键触发。可多键同时触发。
*************************************************************************************************/
		if(KeysFlagSN != 0)
		{
			switch(KeysFlagSN)
			{
				case 0x0001:
					break;
				case 0x0002:
					break;
				case 0x0004:
					break;
				//......
				default:
					break;
			}
		}
#if GENERATE_TS_KEY_EN
/*************************************************************************************************
变量TS_Key是根据KeysFlagSN得到的按键信息，以下为按键产生的过程：
|-----------------------------------------------------------------------------------------------------------------------------------|
|	单键：以K1为例，K1按键产生的流程如下所示：																																												|
|																																																																		|
|					 	|---> K1|KEY_BREAK(短按松开)																																														|
|	K1(按下)--|																																																												|
|					 	|---> K1|KEY_LONG_START(长按大约1秒)---> K1|KEY_LONG(一直长按，约每300ms产生一次长按键)---->K1|KEY_LONG_BREAK(长按松开)	|
|																								 ^																							    |																|
|																								 |																							    |																|
|																								 |----------<-----------<------------<--------------|																|
|-----------------------------------------------------------------------------------------------------------------------------------|

|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------|
|																																																																																				|
|	复合键：以K1(K1=0x0001),K2(K2=0x0002)为例， 当K1，K2同时按下时，产生按键为(K1<<5)|K2，即0x22, 产生按键的流程如下所示：																								|
|																																																																																				|
|										|---> ((K1<<5)|K2)|KEY_BREAK(短按松开)																																																							|
|	(K1<<5)|K2(按下)--|																																																																										|
|										|---> ((K1<<5)|K2)|KEY_LONG_START(长按大约1秒)---> ((K1<<5)|K2)|KEY_LONG(一直长按，约每300ms产生长按键)---->((K1<<5)|K2)|KEY_LONG_BREAK(长按松开)		|
|																															 		 ^																							           |																					|
|																																 	 |																							           |																					|
|																															 		 |---------<-------------<----------------<----------------|																					|
|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------|
																															 
注意：由于复合键按下时，软件不一定同时检测到双键，而是先检测到单键按下，例如先检测到K1，此时会先产生K1键，等到检测到K2也按
下时，才会产生按键(K1<<5)|K2，检测到双键后，如果双键一直按下，会产生((K1<<5)|K2)|KEY_LONG_START和((K1<<5)|K2)|KEY_LONG，如果
有一个键先松手，会停止产生按键， 等到双键都松开时，才会产生((K1<<5)|K2)|KEY_BREAK(短按松开)或((K1<<5)|K2)|KEY_LONG_BREAK(长按松开)
*************************************************************************************************/
		if(TS_Key != 0)
		{
			
			switch(TS_Key)
			{
				//单按键消息
				case K1:									//K1短按产生的按键消息					
					disp_dir = 8;                                                      // 加符号
					break;
				case (K1|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K1|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K1|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K1|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;
	//单按键消息
				case K2:									//K1短按产生的按键消息
					disp_dir = 4;                                                      // 超强净味
					break;
				case (K2|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K2|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K2|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K2|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;
//单按键消息
				case K3:									//K1短按产生的按键消息
					disp_dir = 9;                                                       // 减符号
					break;
				case (K3|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K3|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K3|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K3|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;
//单按键消息
				case K4:									//K1短按产生的按键消息                            // 风向
					disp_dir = 10;                 
					break;
				case (K4|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K4|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K4|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K4|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;
//单按键消息
				case K5:									//K1短按产生的按键消息
					disp_dir = 16;                                                          // 待机
					break;
				case (K5|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K5|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K5|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K5|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;
//单按键消息
				case K6:									//K1短按产生的按键消息
					disp_dir = 14;                                                             // 净化除湿
					break;
				case (K6|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K6|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K6|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K6|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;
//单按键消息
				case K7:									//K1短按产生的按键消息
					disp_dir = 15;                                                            //干发模式
					break;
				case (K7|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K7|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K7|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K7|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;
//单按键消息
				case K8:									//K1短按产生的按键消息
					disp_dir = 13;                                                            // 凉干燥
					break;
				case (K8|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K8|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K8|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K8|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;		
//单按键消息
				case K9:									//K1短按产生的按键消息
					disp_dir = 12;                                                           // 热干燥
					break;
				case (K9|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K9|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K9|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K9|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;	
//单按键消息
				case K10:									//K1短按产生的按键消息
					disp_dir = 11;                                                           // 换气
					break;
				case (K10|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K10|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K10|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K10|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;								
//单按键消息
				case K11:									//K1短按产生的按键消息
					disp_dir = 5;                                                            // 吹风
					break;
				case (K11|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K11|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K11|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K11|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;
//单按键消息
				case K12:									//K1短按产生的按键消息
					disp_dir = 6;                                                         // 强弱
					break;
				case (K12|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K12|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K12|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K12|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;							
//单按键消息
				case K13:									//K1短按产生的按键消息
					disp_dir = 1;                                                        // 照明
					break;
				case (K13|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K13|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K13|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K13|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;								
//单按键消息
				case K14:									//K1短按产生的按键消息
					disp_dir = 2;                                                       // 小夜灯
					break;
				case (K14|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K14|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K14|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K14|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;								
//单按键消息
				case K15:									//K1短按产生的按键消息
					disp_dir = 3;                                                    // AI恒温
					break;
				case (K15|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K15|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K15|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K15|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;								
//单按键消息
				case K16:									//K1短按产生的按键消息
					disp_dir = 7;                                                    //弱暖
					break;
				case (K16|KEY_BREAK):      //K1短按松手产生的按键消息
					break;
				case (K16|KEY_LONG_START):	//K1长按开始产生的消息（长按约1秒时产生）
					break;
				case (K16|KEY_LONG):				//K1长按产生的消息（每隔约300ms产生一次）
					break;
				case (K16|KEY_LONG_BREAK):	//K1长按松手产生的消息
					break;													
#if GENERATE_DOUBLE_KEY_EN
	//复合键消息
				case (K1<<5)|K2:										//K1和K2同时按下时产生的按键消息

					break;
				case ((K1<<5)|K2)|KEY_BREAK:				//K1和K2短按松手产生的按键消息

					break;
				case ((K1<<5)|K2)|KEY_LONG_START:		//K1和K2长按开始产生的按键消息（长按约1秒时产生）
					break;
				case ((K1<<5)|K2)|KEY_LONG:					//K1和K2长按产生的消息（每隔约300ms产生一次）
					break;
				case ((K1<<5)|K2)|KEY_LONG_BREAK:		//K1和K2长按松手产生的消息
					break;
#endif
			}
		}
#endif
#endif
	}

/*--------------------------------------------------------------------------------------
                        ADC中断服务函数
---------------------------------------------------------------------------------------*/
void ADC_ISR() interrupt 7
{
		unsigned int AD_Value;										// ADC 采样值
	  unsigned char filtered;
	
  if (ADCON & ADIF)
     {
			 
        ADCON |= ADIF; 				              // 清除 ADC 中断标志
	
        AD_Value = (ADCDH << 4) | (ADCDL & 0x0F);
        AD_Value >>= 4;
        
        filtered = ADC_Filter_Process((unsigned char)AD_Value);
        
        if (filtered != 0xFF) {
            AdcData = filtered;
        }

      ADCON |= AST(1); 										    // 启动下一次 AD 转换
	}
}

/*-------------------------------------------------------------------
                 定时器1服务函数
-------------------------------------------------------------------*/
void Timer0_ISR(void) interrupt 1
{
	TH0 = TH_VAL_T0;    						//高8位装初值
	TL0 = TL_VAL_T0;    						//低8位装初值
	
	protocol_count++;
	Protocol_TX();
}
	

/*-------------------------------------------------------------------
                 定时器1服务函数
-------------------------------------------------------------------*/
void Timer1_ISR(void) interrupt 3
{
	TH1 = TH_VAL_T1;    						//高8位装初值
	TL1 = TL_VAL_T1;    						//低8位装初值
	
	adc_cnt++;
	
	if(Sys_Init != 0)
	{ Sys_Init--; }
	else
	{ Sys_Init = 0; }
	
//----------------------------------
// ADC刷新标志
	if(adc_cnt >= 2000)
	{ adc_cnt = 0;
		adc_disp_flag = 1; }

//----------------------------------
// 
	if(Js_dir.Js_Start)
	{ Js_dir.Js_TimerCnt++; }
	else
	{ Js_dir.Js_TimerCnt = 0; }
	
}
/*--------------------------------------------------------------------------------------
                             【69协议发送函数】
---------------------------------------------------------------------------------------*/
void Protocol_TX(void)                       //修改原因：协议帧起始位是最长的导通脉冲，电流冲击最大
{                                            //帧头开启瞬间产生最强地弹尖峰，干扰TM1628A锁存器
    if (Tx_69_Num != 0)	                     //导通瞬间，地线回流产生地弹噪声，电源轨产生尖峰/跌落
	   {                                       //因此需改变帧起始位时间
		  switch (Protocol_Stat)
			       {
				      case 0: DATA_TX_L;															//低电平 1.2mS [帧头]   原先为5ms毫秒，现改为：1.2毫秒
					            if (protocol_count >= 50)	
				                 {protocol_count = 0;
						              Protocol_Stat = 1;	
						             } 						 
							        break;

				      case 1: DATA_TX_H;															//高电平 300uS        此不用改
									  	if (protocol_count >= 3)
					               {protocol_count = 0;
						              Protocol_Stat = 2;
						             }						 
							        break;

				      case 2: DATA_TX_L;															//低电平 1 mS          原先为3毫秒，现改为1毫秒
									  	if (protocol_count >= 31)								// ？？？ 30
					               {protocol_count = 0;
						              Protocol_Stat = 3;
						             }								
							        break;

				      case 3: DATA_TX_H;															//高电平 300uS
									  	if (protocol_count >= 3)
					               {protocol_count = 0;
						              Protocol_Stat = 4;
											   if (((tx_reg << protocol_len) & 0x80000000) == 0x80000000)		
												    {tw_count = 3;}									//H = 300uS
												 else
												    {tw_count = 10;}								//L = 9000uS		//？？？												 
						             }						 
							        break;

				      case 4: DATA_TX_L;															//低电平
										 if (protocol_count >= tw_count)
										    {protocol_count = 0;
												 Protocol_Stat = 3;
											   protocol_len++;
                         if (protocol_len >= 32)
												    {protocol_len = 0;
														 Protocol_Stat = 5;	
														}													 
						            }						 
							        break;		

				      case 5: DATA_TX_H;															//高电平 300uS [帧尾]
									  	if (protocol_count >= 3)
					               {protocol_count = 0;
						              Protocol_Stat = 6;
						             }						 
							        break;

				      case 6: DATA_TX_L;															//低电平 300uS
									  	if (protocol_count >= 3)
					               {protocol_count = 0;
						              Protocol_Stat = 0;
													Tx_69_Num --;  
													 
													if(Tx_69_Num == 0)
													{ DATA_TX_H;
														tx_busy = 0;                     // 发送完成
														tw_count = 0;
														Protocol_Stat = 0;
														protocol_len = 0;
														protocol_count = 0;
						              }										
							        break;			 
			       }
		 }
	 }
}
#endif
