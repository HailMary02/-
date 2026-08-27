#ifndef _SERVICE_H
#define _SERVICE_H

/*-----------------------------------------------------------------------
   指示灯标志位结构体          */
typedef struct{
	               unsigned char zhaom_flag    :1;            // 照明
	               unsigned char xyd_flag      :1;            // 小夜灯
								 unsigned char AIhw_flag     :1;            // AI恒温
								 unsigned char cqjw_flag     :1;            // 超强净味
								 unsigned char chuif_flag    :1;            // 吹风
								 unsigned char qn_flag       :1;            // 强暖
								 unsigned char rn_flag       :1;            // 弱暖
								 unsigned char add_flag      :1;            // '+'符号
								 unsigned char minus_flag    :1;            // '-'符号
								 unsigned char fenx_flag     :1;            // 风向
								 unsigned char huanq_flag    :1;            // 换气
								 unsigned char rgz_flag      :1;            // 热干燥
								 unsigned char lgz_flag      :1;            // 凉干燥
								 unsigned char jhcs_flag     :1;            // 净化除湿
								 unsigned char gfms_flag     :1;            // 干发模式
								 unsigned char Standby_flag  :1;            // 待机
              }FuncS_dir;
FuncS_dir  led_dir;
/*----------------------------------------------------------------------*/	

/*-----------------------------------------------------------------------
   计时标志位结构体          */
typedef struct{
								unsigned char Js_Start             :1;                  // 计时开始标志位
								unsigned char Js_30s_flag          :1;                  // 三十秒计时标志位
								unsigned char Js_15s_flag          :1;                  // 十五秒计时标志位
								unsigned char cf_dir_flag          :1;                  // 吹风关闭计时亮灭标志位
								unsigned int  Js_TimerCnt;                              // 计时时间
							}Js_func;
Js_func  Js_dir;
/*----------------------------------------------------------------------*/
							

void Timer0_Init(void);
void Timer1_Init(void);
void ADC_Init(void);		
							
void io_Initialize(void);
							
void load_Protocol(unsigned char head, unsigned char control);
void Protocol_TX(void);
							
unsigned char NTC_Lookup(void);
unsigned char ADC_Filter_Process(unsigned char new_sample);
void Read_NTC_Temp(void);
				
void Led_flag_init(void);
							
void Button_handling(void);
							
void Turn_Standby(void);
void Turn_DryingMode(void);
void Turn_PurifyDehumidify(void);
void Turn_CoolDry(void);
void Turn_PurifyDehumidify(void);
void Turn_CoolDry(void);
void Turn_HotDry(void);
void Turn_Ventilation(void);
void Turn_Winddirec(void);
void Turn_MinusSign(void);
void Turn_AddaSymbol(void);
void Turn_MildWarmth(void);
void Turn_StrongWarmth(void);
void Turn_Blow_dry(void);
void Turn_SuperStrong_OdorRemoval(void);
void Turn_AI_Constant_Temperature(void);
void Turn_Nightlight(void);
void Turn_Lighting(void);
void TM_DisplayEn(void);

#endif