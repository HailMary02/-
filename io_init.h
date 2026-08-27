#ifndef _IO_INIT_H
#define _IO_INIT_H
#include "includes\ca51f3sfr.h"
#include "includes\gpiodef_f3.h"
//-----------------------------------
// ¥•√˛IO≈‰÷√
#define  TKEY4_APP      P14F = 4

#define  TKEY5_APP      P15F = 4

#define  TKEY6_APP      P16F = 4

#define  TKEY7_APP      P17F = 4

#define  TKEY8_APP      P37F = 4

#define  TKEY9_APP      P36F = 4

#define  TKEY10_APP     P35F = 4

#define  TKEY11_APP     P34F = 4

#define  TKEY12_APP     P07F = 4

#define  TKEY13_APP     P06F = 4

#define  TKEY14_APP     P05F = 4

#define  TKEY15_APP     P04F = 4

#define  TKEY16_APP     P03F = 4

#define  TKEY17_APP     P02F = 4

#define  TKEY18_APP     P01F = 4

#define  TKEY19_APP     P00F = 4
//------------------------------------

//------------------------------------
// TM1628AÕ®–≈“˝Ω≈≈‰÷√
#define  TM_DAT         P20F = (1<<7) | 2
#define  TM_DAT_H       P20  = 1
#define  TM_DAT_L       P20  = 0

#define  TM_CLK         P32F = (1<<7) | 2
#define  TM_CLK_H       P32  = 1
#define  TM_CLK_L       P32  = 0

#define  TM_STB         P33F = (1<<7) | 2
#define  TM_STB_H       P33  = 1
#define  TM_STB_L       P33  = 0
//------------------------------------

#define PIN_TX          P11F = (1<<7) | 2
#define DATA_TX_H       P11  = 1
#define DATA_TX_L       P11  = 0

#endif