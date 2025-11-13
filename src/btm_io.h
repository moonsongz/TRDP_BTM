
/* ············································· */
/* :_/_/_/_/_/    _/          _/_/    _/_/_/   : */
/* :   _/        _/        _/    _/  _/    _/  : */
/* :  _/   __/  _/        _/_/_/_/  _/_/_/     : */
/* : _/        _/        _/    _/  _/    _/    : */
/* :_/        _/_/_/_/  _/    _/  _/_/_/       : */
/* ············································· */

/**

    * @author prome
    * @date 2025-01-08
    * @copyright
    * Copyright (c) 2025 t-lab
    *
    * history
    * 2025-01-08 : prome : first release

**/

#ifndef __BTM_IO_H__
#define __BTM_IO_H__


#include <stdio.h>

#include "btm_type.h"
#include "gpio.h"

#ifdef USE_GPIOD
#include <gpiod.h>
#endif

#ifndef USE_GPIO_MEMMAP // USE_MEMMAP

//------------------------------------------------------------------------
// GPIO Define
//------------------------------------------------------------------------
#define	GPIO_NO(x,y)	((x - 1) * 32 + y)

#define	RACK_ID_0			GPIO_NO(2, 14)
#define	RACK_ID_1			GPIO_NO(2, 13)

#define RX_READY			GPIO_NO(1, 16)	// (in)  DEC에서 decoding될 때, COM으로 신호 전달
                                            // High Level interrupt 발생
#define Tel_EN				GPIO_NO(1, 17)	// (out) Telepowering 제어

#define DEC_READ			GPIO_NO(1, 13)  // (out) CPU에서 DEC의 데이터를 읽어가기 전 신호 전송

#define FAULT   			GPIO_NO(4, 22)	// (out) 고장 감지, DEC가 고장모드로 들어감
#define DEC_SET  			GPIO_NO(4, 17)	// (in)  디코딩 시 CPU로 신호 전달 (사용하지 않음)
#define TEL_LED			 	GPIO_NO(2, 12)  // (out) CPU의 Telepowering LED를 제어함 (해당 LED 삭제됨)
#define DEC_STATUS	    	GPIO_NO(2, 17)	// (in) 모든 보드 상태 AND 연산한 값
#define DEC_WRITE   		GPIO_NO(2, 16)	// (out) CPU에서 DEC로 데이터를 전달하기 전 미리 신호 전송
//#define DEC_WRITE   		GPIO_NO(5, 14)	// (out) CPU에서 DEC로 데이터를 전달하기 전 미리 신호 전송

#else // USE_GPIO_MEMMAP

/*
GPIO_NO(1, 13)  out
GPIO_NO(1, 16)	in
GPIO_NO(1, 17)	out

GPIO_NO(2, 12)  in
GPIO_NO(2, 13)  in  board_id_1
GPIO_NO(2, 14)  in  board_id_2
GPIO_NO(2, 16)	out
GPIO_NO(2, 17)	in

GPIO_NO(4, 17)	in
GPIO_NO(4, 22)	out
*/

#define IOMUXC_PAD_BASE_ADDR           0x20e0000
#define IOMUXC_PAD_GPIO1_13_ADDR       0x20e0048
#define IOMUXC_PAD_GPIO1_16_ADDR       0x20e0054


#define GPIO1_BASE_ADDR                 0x209c000
#define GPIO1_DR_ADDR                   0x209c000
#define GPIO1_GDIR_ADDR                 0x209c004
#define GPIO1_PSR_ADDR                  0x209c008

#define GPIO2_BASE_ADDR                 0x20a0000
#define GPIO2_DR_ADDR                   0x20a0000
#define GPIO2_GDIR_ADDR                 0x20a0004
#define GPIO2_PSR_ADDR                  0x20a0008

#define GPIO4_BASE_ADDR                 0x20a8000
#define GPIO4_DR_ADDR                   0x20a8000
#define GPIO4_GDIR_ADDR                 0x20a8004
#define GPIO4_PSR_ADDR                  0x20a8008


static uint32_t *gpio1_dr      = NULL;
static uint32_t *gpio1_gdir    = NULL;
static uint32_t *gpio1_psr      = NULL;

static uint32_t *gpio2_dr      = NULL;
static uint32_t *gpio2_gdir    = NULL;
static uint32_t *gpio2_psr      = NULL;

static uint32_t *gpio4_dr      = NULL;
static uint32_t *gpio4_gdir    = NULL;
static uint32_t *gpio4_psr      = NULL;



//void *mem_init(unsigned long paddr, uint32_t count);

#endif  // USE_GPIO_MEMMAP

//#define	GPIO_NO(x,y)	    ((x - 1) * 32 + y)
//#define DEC_WRITE   		GPIO_NO(2, 16)	// (out) CPU에서 DEC로 데이터를 전달하기 전 미리 신호 전송

int btm_gpio_init();                //GPIO 초기화
int fpga_get_gpio_rack_id();        //RACK ID를 가져옴 (GPIO2-13, GPIO2-14)

void fpga_set_gpio_status_read();  //CPU에서 DEC의 데이터를 읽어가기 전 신호 전송       (GPIO1-13)
void fpga_set_gpio_write(int val);  //DEC Write                                        (GPIO2-16)
int  fpga_get_gpio_tel_led();       //CPU의 Telepowering LED를 제어함 (해당 LED 삭제됨) (GPIO2-12)
int  fpga_get_gpio_dec_status();    //모든 보드 상태 AND 연산한 값                      (GPIO2-17)
void fpga_set_gpio_tel_en(int val); //Telepowering 제어                             (GPIO2-17)
void fpga_set_gpio_fault();         //고장 감지, DEC가 고장모드로 들어감                (GPIO4-22)
int  fpga_get_gpio_dec_set();       //디코딩 시 CPU로 신호 전달 (사용하지 않음)          (GPIO4-17)

int get_gpio_status(uint8_t *status);

#if 0
int  fpga_get_gpio_rx_rdy();        //DEC에서 decoding될 때, COM으로 신호 전달           (GPIO1-16)
#endif


int export_gpio(const char *gpio);
int set_gpio_dir(const char *gpio, const char *dir);
int set_gpio_edge(const char *gpio, const char *edge);
//void *mem_init(unsigned long paddr, uint32_t count);
//int mem_init(unsigned long paddr, uint32_t count, void **mem_out);


#endif  // __BTM_IO_H__