#include "includes\ca51f3sfr.h"
#include "Library\includes\adc.h"
/*-------------------------------------------------------------------------------------------------------------------------*/
bit adc_disp_flag;                  // ADC显示时标

unsigned char AdcData = 0;         // 获取ADC采样值
signed char   NtcData = 0;         // 获取到的温度值

static unsigned char xdata adc_sample_count = 0;    // ADC采样计数器
static unsigned int  xdata adc_sum = 0;             // ADC采样累加值
static unsigned char xdata adc_max = 0;             // 采样窗口中的最大值
static unsigned char xdata adc_min = 0;             // 采样窗口中的最大值

/*-------------------------------------------------------------------------------------------------------------------------*/
const unsigned char code Tem_Table[82] = { 
    189,187,185,183,180,178,176,173,171,169,
    166,164,162,159,157,154,152,149,147,144,
    142,140,137,135,132,130,128,125,123,120,
    118,116,113,111,109,107,104,102,100,98,
    96,94,92,90,88,86,84,82,80,78,
    77,75,73,72,70,68,67,65,64,62,
    61,59,58,56,55,54,53,51,50,49,
    48,47,45,44,43,42,41,40,39,38,
    37,37
};
/*-------------------------------------------------------------------------------------------------------------------------*/

/*=============================【 初始化滤波器】=================================================*/
void ADC_Filter_Init()
{
	  adc_sample_count = 0;
    adc_sum = 0;
    adc_max = 0;
    adc_min = 0;
}
/*-----------------------------------------------------------------------------------------------*/

/*===========================【二分查找函数】=====================================================*/
unsigned char NTC_Lookup()
{
    unsigned char Low = 0;          //查找表下限索引
    unsigned char High = sizeof(Tem_Table)/sizeof(Tem_Table[0]) - 1;  //查找表上限索引
    unsigned char Mid = 0;          // 中间索引
    unsigned char i = 0; 
    unsigned char Tempval;
    
	  Tempval = AdcData;
	
	if(Tempval >= Tem_Table[Low])         // 边界检查：如果ADC值高于表中最高值，返回最低温度索引
	{
		return Low;
	}
	if(Tempval <= Tem_Table[High])        // 如果ADC值高于表中最高值，返回最高温度索引
	{
		return High;
	}
	
	while((Low <= High))                   // 二分查找     
	{
		 
		Mid = (Low + High) / 2;              // 计算中间点
		
		if(Tem_Table[Mid] > Tempval)         // 中间值大于目标值，搜索右半区
		{
			Low = Mid + 1;
		}
		else if(Tempval >= Tem_Table[Mid - 1])   // 目标值位于上一区间，搜索左半区
		{
			High = Mid -1;
		}
		else if((Tem_Table[Mid - 1] > Tempval) && (Tempval >= Tem_Table[Mid]))
		{
			return Mid;                            // 找到匹配区间，返回当前索引
		}
		if(i++ > 100) return 0;
	}
	return 0;
}
/*-----------------------------------------------------------------------------------------------*/

/*======================【ADC滤波处理函数】=======================================================*/
unsigned char ADC_Filter_Process(unsigned char new_sample)
{
	if(adc_sample_count < 18)          // 采样阶段 ：搜集18个样本
	{
		if(adc_sample_count == 0)        // 首次采样初始化极值
		{
			adc_max = new_sample;
			adc_min = new_sample;
		}
		else
		{                                // 更新采样窗口的极值
			if (new_sample > adc_max) adc_max = new_sample;
      if (new_sample < adc_min) adc_min = new_sample;
		}
		
	  adc_sum += new_sample;           // 累加采样值并增加计数
    adc_sample_count++;
		
		return 0xFF;                     // 采样未完成
	}
		else {

					unsigned int temp_sum = adc_sum - adc_max - adc_min;    // 去除最大值和最小值
					unsigned char result = (unsigned char)(temp_sum >> 4);  // 计算平均值：右移4位==除以16
					
					ADC_Filter_Init();                                      // 重置滤波初值
					
					return result;
				}
	}

/*-----------------------------------------------------------------------------------------------*/

/*==========================-【温度查询处理】-====================================================*/
void Read_NTC_Temp()
{
  if(adc_disp_flag == 1)
	{	adc_disp_flag = 0;
		NtcData = NTC_Lookup() - 4;
	}
}