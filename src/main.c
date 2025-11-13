#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h> // bool
#include <stdatomic.h>
#include <fcntl.h> // O_RDWR|O_NDELAY>
#include <sys/mman.h> // O_SYNC and mmap
#include <signal.h> //

#include <pthread.h> // pthread_create, pthread_attr_init, pthread_attr_setdetachstate
#include <poll.h> // poll
#include <linux/input.h>

#include "trace_log.h"
#include "uart.h"
#include "btm_io.h"
#include "gpio.h"
#include "crc32s.h"


/*
• Mode Selection (TESTCONF)         Header = 0 Length of Data = 7 (decimal)
• Mode Status (BTMSTAT)             Header = 1 Length of Data = 11 (decimal)
• Link Status (ALIVE)               Header = 2 Length of Data = 4 (decimal)
• Self Test Report (ANTTEST)        Header = 3 Length of Data = 5 (decimal)
• Balise Passage Report (BAL_PASS)  Header = 4 Length of Data = 263 (decimal)
*/

/*
    | header | seq | Length | Variable data  | CRC |
    |   1B   | 1B  |   2B   |      nB        | 4B  |
*/

//Interface Buffer Length
#define BtmStatMsg_Length       19
#define AliveMsg_Length         12
#define AntTestMsg_Length       13
#define BalPassMsg_Length       271
#define V2ReadMsg_Length        16

#define DEBUG 1

#define GPIO_PIN16 "16" // 사용할 GPIO 번호를 문자열로 지정 (예: "4" = GPIO1_16)
#define GPIO_PIN44 "44" // 사용할 GPIO 번호를 문자열로 지정 (예: "4" = GPIO2_12 1*32+12)

uint32_t time_diff(uint32_t current, uint32_t previous) {
    return current - previous;
}
//int BalPassDataParse(uint8_t abyBuffer[],uint32_t nRcvTickTime, int good_tele_count_distance_cal);
int BalPassDataParse(uint8_t abyBuffer[],uint16_t Tot_telegrams);


uint8_t   BtmStatMsg[BtmStatMsg_Length];
uint8_t   AliveMsg[AliveMsg_Length];
uint8_t   AntTestMsg[AntTestMsg_Length];
uint8_t   BalPassMsg[BalPassMsg_Length];
//uint8_t   BalPassQue[10][BalPassMsg_Length];
uint8_t   BalPassQue[BalPassMsg_Length];

char CounterBuf[10] = {'0','1','2','3','4','5','6','7','8','9'};
uint8_t ByteToHex[] = {'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'};

static atomic_int g_run = 0;
int exit_flag           = 1;
uint8_t balpassAct_flag = 0;

int g_faultSigFlagBkup = 0;
int g_faultSigFlag     = 0;
//uint16_t good_tele_count = 0;
//uint16_t total_tele_count = 0;
//uint16_t good_tele_count_bk = 0;

int int_enable = 1;
//int error_flag          = 0;
uint16_t s_info = 0;
bool bFirstRead = true;
uint32_t nCalWaitTime = 0;
uint32_t uReportTick;

uint16_t FPGA_speed = 0;
//uint16_t FPGA2_speed = 0;  /* for ATP2  */
uint32_t v2_time = 0;
uint16_t FPGA_time = 0;
uint64_t cal_time = 0;
uint32_t cal_distance = 0;
uint32_t v2_distance = 0;
uint32_t v2_speed = 0;

int FPGA_READ_flag = 0;
int fault_status = 1;
int v2_distance_cal = 0;

/* H/W FPGA memory address real address = 0x50000000 */
void *fpga_mem_addr;
#define uBTMTick (*(uint16_t *)(fpga_mem_addr + 0x802) << 16) | *(uint16_t *)(fpga_mem_addr + 0x800)

BTM_DATA_T *shmBtmData = NULL;

int uart_fd;
int uart_fd2;

static pthread_t attr_V1Alive;
static pthread_t attr_V1AntTest;
static pthread_t attr_V1Tx;
static pthread_t attr_V1Rx;
static pthread_t attr_threadFaultMonitor;
static pthread_t attr_threadDecDataReady;
static pthread_t attr_threadDecDataReady1;
static pthread_t attr_V1RxTask_v2;
static pthread_t attr_timer;
//pthread_attr_t attr_v2_t;
//pthread_attr_t attr_v1balpass_t;
//pthread_attr_t attr_dec_int_t;
//struct sched_param param;


//static uint32_t crc_table[256];
//static uint16_t nTelegramMsg[60];
//static uint16_t newTelegramMsg[60];
static uint16_t TelegramQue[60];

//uint16_t oldTelegramMsg[10];

uint8_t*  arrayPointer[4];
int nTxMsgState = 0;
bool bTestModeState = false;

uint8_t BalPassQueHead = 0;
uint8_t BalPassQueTail = 0;
int nV1LengthInfo[4] = {BtmStatMsg_Length, AliveMsg_Length, AntTestMsg_Length , BalPassMsg_Length};

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
int itr_Count = 0;

int err_send_flag = 0;
uint32_t v2_tick = 0;

#define MAX_BALPASS_QUEUE 10
#define TELEGRAM_WORDS 60 // 120 bytes
typedef struct {
    uint16_t telegram[TELEGRAM_WORDS];  // 발리스 수신 데이터
} BalPassEvent;

BalPassEvent balpassQueue[MAX_BALPASS_QUEUE];
int balpassHead = 0;
int balpassTail = 0;

pthread_mutex_t balpass_mutex = PTHREAD_MUTEX_INITIALIZER;


uint8_t tp_cnt = 1;
uint8_t nMsgCount = 0;

void balpasstask_Act(uint16_t Tot_Telegrams)
{
    uint16_t temp[62];
    uint8_t abyTempBuffer[BalPassMsg_Length];
    int i;
//    uint32_t uMakeTick =0;
//    uint32_t uTempTick = 0;

//    struct timespec start_time, end_time;
//    long elapsed_us = 0;
 //   int good_tele_count_distance = 0;

    memcpy(temp, TelegramQue, sizeof(temp[0])*TELEGRAM_WORDS); // 100 ~ 178  telegram words = 60

    if((temp[0] >> 15) == 1)
    { // Long Telegram
   //     temp[15] &= 0xFFC0;
        memset(temp+16,0,sizeof(temp[0])*38);
        abyTempBuffer[118] = 1;
        // good_tele_count_distance = good_tele_count_bk * 3;
    }
    else
    { // Short
    //    temp[53] &= 0xFFFC;
        abyTempBuffer[118] = 0;
        // good_tele_count_distance = good_tele_count_bk;
    }

    // temp[2 ~ 60] telegram ~ CRC32 << reference temp_to_abyTempBuffer_mapping 60
    memset(abyTempBuffer+4, 0,sizeof(abyTempBuffer[0])*104);

    for(i = 0; i < TELEGRAM_WORDS-1; i++)
    {
        abyTempBuffer[4+i*2]   = (temp[i+2] & 0xFF00) >> 8;
        abyTempBuffer[4+i*2+1] = (temp[i+2] & 0x00FF);
    }

//    uMakeTick = uBTMTick;
//    uTempTick = uMakeTick - uReportTick;

    // BalPassDataParse(abyTempBuffer ,nMsgCount, uTempTick, timecal);
    //BalPassDataParse(abyTempBuffer ,uTempTick,good_tele_count_distance);
    BalPassDataParse(abyTempBuffer,Tot_Telegrams);//, good_telegrams, pergood_telegrams);
//   balpasstask_Act1()

}

void balpasstask_Act1(void){
    if (nMsgCount < 255)   nMsgCount++;
    else                   nMsgCount = 1;
    nTxMsgState |= (1 << 3);
}
  uint32_t udiffTickG = 0;
  uint16_t good_telegrams = 0;
  uint16_t pergood_telegrams = 0;
  int      Balise_Rcv_Flag = 0;
  int      Balise_Timeout=0;
  int      Bal_TimeoutMax = 0;
  uint32_t Gathered_Total_Telegrams = 0;
  uint32_t Gathered_Good_Telegrams = 0;
  uint32_t Real_Telegrams = 0;
  uint32_t Real_uts = 0;
  uint32_t Real_uts1 = 0;
  void GetTelegramFromFPGA(uint32_t total_telegrams);
/***************************************************/
/* , handler for GPIO input event thread ***/
/************************************************* */
//int CheckSidelobeLimit(uint16_t speed,uint16_t tel_type,uint16_t total_telegrams);//,uint16_t error_flag);
void *threadDecDataReady(void *param)
{
    char path[64];
    struct pollfd pfd;
    int fd,i;
    char buf[8];
 //   uint32_t sidecount = 0;
    uint32_t val32temp = 0;
    uint16_t tel_type = 0;

    uint16_t total_telegrams = 0;

    // 1. GPIO export
    export_gpio(GPIO_PIN16);
    usleep(100000); // 잠시 대기

    // 2. 입력 방향 설정
    set_gpio_dir(GPIO_PIN16, "in");

    // 3. 인터럽트(엣지) 타입 설정 (both, rising, falling 중 선택)
    set_gpio_edge(GPIO_PIN16, "rising");

    // 4. value 파일 open
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%s/value", GPIO_PIN16);
    fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return NULL;
    }
    printf("GPIO %s rxRDY_EOT opened success\n", GPIO_PIN16);
    // 5. 최초 read (poll 전에 position을 0으로)
    read(fd, buf, sizeof(buf));

    // 6. poll로 인터럽트 감지
    pfd.fd = fd;
    pfd.events = POLLPRI | POLLERR;

 //   struct timespec start_time_a, end_time_a;
 //   long elapsed_us_a = 0;
 //   int count_flag = 0;
    int CalDif_Time = 0;
    int CalDif_Distance = 0;

    while (atomic_load(&g_run)) {
        int ret = poll(&pfd, 1, -1);
        if (ret > 0) {
            if (pfd.revents & POLLPRI) {
                // 인터럽트 발생
                lseek(fd, 0, SEEK_SET); // 파일 포인터를 처음으로 되돌림
                read(fd, buf, sizeof(buf));
                //-------------------------------
				// 인터럽트 수행 함수
				//-------------------------------
                Balise_Timeout=0;    // start timeout Counter
                Balise_Rcv_Flag = 1; // receive occurred
                /* FPGA readback */


    // this will be erased in future
                FPGA_speed      = *(volatile uint16_t *)(fpga_mem_addr + 0x18C);
                if (FPGA_speed < 278 ) {  /* under 18 Km/h 77 expected */
                    FPGA_speed = 277;
                }
                Gathered_Total_Telegrams += Real_Telegrams;

                GetTelegramFromFPGA(Gathered_Total_Telegrams);
Bal_TimeoutMax = (6+(7000/FPGA_speed)); //6~18
                balpasstask_Act(Real_Telegrams);
Real_uts = uBTMTick;
printf("\n(EOT)Tot=%d, RE=%d,To=%d,spd=%d,Tgap=%d",Gathered_Total_Telegrams,Real_Telegrams,Bal_TimeoutMax,FPGA_speed,Real_uts - Real_uts1);
Real_Telegrams = 0;
//balpasstask_test(good_telegrams,pergood_telegrams);

            } else if (pfd.revents & POLLERR) {
                perror("poll error");
                break;
            }
        }
    }

    close(fd);
    TRACE_INFO("Exiting GPIO monitoring thread");
    return NULL;
}
void GetTelegramFromFPGA(uint32_t total_telegrams)
{
    uint32_t val32temp = 0;
    uint16_t tel_type = 0;
    uint16_t FPGA_speed = 0;
    int i;
    int CalDif_Time = 0;
    int CalDif_Distance = 0;
    uint16_t newTelegramMsg[TELEGRAM_WORDS];

    tel_type        = *(volatile uint16_t *)(fpga_mem_addr + 0x102) &0x0001; // 0x102(0) = FSN_CNT Readback
    FPGA_speed      = *(volatile uint16_t *)(fpga_mem_addr + 0x18C);
    if (FPGA_speed < 278 ) {  /* under 18 Km/h 77 expected */
        FPGA_speed = 277;
    }
    if(tel_type == 1){
        CalDif_Time = total_telegrams*9;//1023*1.77/(100*2);//1023*1.77/(100*2)*FPGA_speed/100;
    }
    else {
        CalDif_Time = total_telegrams*3;//1023*1.77/300;
    }
    CalDif_Distance = CalDif_Time*FPGA_speed/10000; // in cm

    newTelegramMsg[55] = *(volatile uint16_t *)(fpga_mem_addr + 0x16E);
    newTelegramMsg[56] = *(volatile uint16_t *)(fpga_mem_addr + 0x170);
    newTelegramMsg[57] = *(volatile uint16_t *)(fpga_mem_addr + 0x172);
    newTelegramMsg[58] = *(volatile uint16_t *)(fpga_mem_addr + 0x174);

    val32temp =   (uint32_t)(newTelegramMsg[55] << 16);
    val32temp |=  (uint32_t)(newTelegramMsg[56] & 0x0FFFF);
    val32temp -= CalDif_Time;
//printf("Curr_time %d\n", val32temp);
    newTelegramMsg[55] = (uint16_t)(val32temp >>16);
    newTelegramMsg[56] = (uint16_t)(val32temp &0xFFFF);

    val32temp =   (uint32_t)(newTelegramMsg[57] << 16);
    val32temp |=  (uint32_t)(newTelegramMsg[58] & 0xFFFF);
    val32temp -= CalDif_Distance;
//printf("Curr_dist %d\n", val32temp);
    newTelegramMsg[57] = (uint16_t)(val32temp >>16);
    newTelegramMsg[58] = (uint16_t)(val32temp & 0xFFFF);

    uReportTick = uBTMTick;
    for (i=0; i<55; i++) // 0x100 ~ 0x178 fpga read
        {
          newTelegramMsg[i] = *(volatile uint16_t *)(fpga_mem_addr + 0x100 + (i * 2));
        }
    memcpy(TelegramQue, newTelegramMsg, sizeof(newTelegramMsg[0])*TELEGRAM_WORDS); // 60 words
    return;
}
int      Tel_Rcv_Flag = 0;
int      Tel_Timeout=0;
int      Tel_TimeoutMax = 0;
uint32_t Tel_Counts = 0;
void *threadDecDataReady1(void *param)
{
    char path[64];
    struct pollfd pfd;
    int fd;
    char buf[8];
    uint16_t tel_type = 0;
    uint16_t curr_speed = 0;

//    uint16_t total_telegrams = 0;

    // 1. GPIO export
    export_gpio(GPIO_PIN44);
    usleep(100000); // 잠시 대기

    // 2. 입력 방향 설정
    set_gpio_dir(GPIO_PIN44, "in");

    // 3. 인터럽트(엣지) 타입 설정 (both, rising, falling 중 선택)
    set_gpio_edge(GPIO_PIN44, "rising");

    // 4. value 파일 open
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%s/value", GPIO_PIN44);
    fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return NULL;
    }
    printf("GPIO %s rxRDY opened success\n", GPIO_PIN44);
    // 5. 최초 read (poll 전에 position을 0으로)
    read(fd, buf, sizeof(buf));

    // 6. poll로 인터럽트 감지
    pfd.fd = fd;
    pfd.events = POLLPRI | POLLERR;

 //   struct timespec start_time_a, end_time_a;
    while (atomic_load(&g_run)) {
        int ret = poll(&pfd, 1, -1);
        if (ret > 0) {
            if (pfd.revents & POLLPRI) {
                // 인터럽트 발생
                lseek(fd, 0, SEEK_SET); // 파일 포인터를 처음으로 되돌림
                read(fd, buf, sizeof(buf));
                /**2025.11.10 ***************************************/
                Tel_Rcv_Flag = 1; // receive occurred
                Tel_Timeout = 0;
                curr_speed = *(volatile uint16_t *)(fpga_mem_addr + 0x18C);
                if (curr_speed < 278 ) {  /* under 18 Km/h 77 expected */
                    curr_speed = 277;
                 }
                Tel_TimeoutMax = (7+(6500/curr_speed)); //6~18 =>7~18
                if(Tel_Counts < 511) Tel_Counts++;
                Real_uts1 = uBTMTick;
                /***************************************************/
                /* FPGA readback */
                Balise_Timeout = 0;
                if (Real_Telegrams < 511 ) Real_Telegrams++;
                /***************************************************/
            } else if (pfd.revents & POLLERR) {
                perror("poll error");
                break;
            }
        }
    }
}
/***************************************************/


static void sig_handler(int sig)
{ // can be called asynchronously
	TRACE_INFO("Ctl-C .... STOP");
	g_run = 0;
    exit_flag = 0;
	signal(SIGINT, SIG_DFL);
}

uint8_t TPControl(uint8_t nTPControl)
{
    uint8_t tp_r;
    BTM_SD sd;

	//TelePower Enable
	if(nTPControl == '1') // 1
	{
		tp_cnt = 1; // TelePower Enable
	}
	else //if (nTPControl == '0')         //  '0'
	{
		tp_cnt = 0; // TelePower Disable
	}

    tp_r = tp_cnt;

#if 1 // 20250721
        sd.ack = 0;
        sd.cnt = tp_cnt;
        // sd.cnt = 1;
        sd.active = 1;
        sd.distance     = 0;
        sd.speed        = 0;
        sd.time         = 0;

        sd.crc32 = eim_crc(&sd);

        *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_ATP_STATUS) =0x0003; //필수
        *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_DATA)      = (uint16_t)((sd.fsn << 8) | (sd.active << 7) | (sd.ack << 1) | (sd.cnt << 0));
        *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_SPD)       = sd.speed;
        *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_TIME_H)    = (uint16_t)(sd.time>>16);
        *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_TIME_L)    = (uint16_t)(sd.time&0xFFFF);
        *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_DIST_H)    = (uint16_t)(sd.distance>>16);
        *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_DIST_L)    = (uint16_t)(sd.distance&0xFFFF);
        *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_CRC_H)     = (uint16_t)(sd.crc32>>16);
        *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_CRC_L)     = (uint16_t)(sd.crc32&0xFFFF);
#endif

	// return (*(uint16_t *)fpga_mem_addr + 0x800) & 0x0001; // 0x800(0) = FSN_CNT Readback
	return tp_r;
}

void MakeBtmStatMsg(uint8_t BtmStatMsg[] ,uint8_t ReadMsg[])
{
	uint8_t _BTMStatMsg[4];

	int i = 0;

    _BTMStatMsg[0] = ReadMsg[4] - 48; // Test Mode;
    _BTMStatMsg[1] = ReadMsg[6] - 48; // TelePowering C    Mode;
    _BTMStatMsg[2] = ReadMsg[8] - 48; // Down-Link On;
    _BTMStatMsg[3] = TPControl(ReadMsg[10]);
	usleep(5000);

	for(; i < 4; i++)
	{
		BtmStatMsg[8+i*2] = ByteToHex[_BTMStatMsg[i]];
		BtmStatMsg[8+1+i*2] = (uint8_t)'-';
	}

}


void* V1AliveTask(void* args)
{

    AliveMsg[0] = 0x02; // Header
	AliveMsg[1] = 0x00; // SeqNum
	AliveMsg[2] = 0x00; // Data Length(MSB)
	AliveMsg[3] = 0x04;	// Data Length(LSB)
    uint32_t uCRC = 0;
	int nV1LiveCount = 0;

    printf("V1AliveTask Start, g_run : %d\n", g_run);

	while(g_run)
	{

		nV1LiveCount %=10;

		AliveMsg[4] = 'O';
		AliveMsg[5] = 'C';
		AliveMsg[6] = 'T';
		AliveMsg[7] = ByteToHex[nV1LiveCount];

		uCRC = Cal_CRC32(AliveMsg, AliveMsg_Length - 4);    // Calculate CRC32 Value

		//CRC32 순서대로 저장
		AliveMsg[AliveMsg_Length - 4] = (uint8_t)(uCRC >> 24); // CRC MSB 0xFF000000
		AliveMsg[AliveMsg_Length - 3] = (uint8_t)(uCRC >> 16); // CRC MSB 0x00FF0000
		AliveMsg[AliveMsg_Length - 2] = (uint8_t)(uCRC >> 8);  // CRC LSB 0x0000FF00
		AliveMsg[AliveMsg_Length - 1] = (uint8_t)(uCRC);       // CRC LSB 0x000000FF

		nTxMsgState |= 0x02;
		nV1LiveCount++;
        //printf("alive task\n");
		usleep(4900000);
	}

	return NULL;
}

// 완료
void* V1AntTestTask(void* args)
{
    AntTestMsg[0] = 0x03; // Header
	AntTestMsg[1] = 0x00; // SeqNum
	AntTestMsg[2] = 0x00; // Data Length(MSB)
	AntTestMsg[3] = 0x05; // Data Length(LSB)

	uint32_t uCRC = 0;

	while(g_run)
	{
		if(bTestModeState)
		{
			AntTestMsg[4] = 'O';
			AntTestMsg[5] = 'C';
			AntTestMsg[6] = 'T';
			AntTestMsg[7] = '-';

            if (fault_status == 1){
			    AntTestMsg[8] = '1';
            }
            else if (fault_status == 0){
                AntTestMsg[8] = '0';
            }

			uCRC = Cal_CRC32(AntTestMsg, AntTestMsg_Length - 4);    // Calculate CRC32 Value

			//CRC32 순서대로 저장
			AntTestMsg[AntTestMsg_Length - 4] = (uint8_t)(uCRC >> 24); // CRC MSB 0xFF000000
			AntTestMsg[AntTestMsg_Length - 3] = (uint8_t)(uCRC >> 16); // CRC MSB 0x00FF0000
			AntTestMsg[AntTestMsg_Length - 2] = (uint8_t)(uCRC >> 8);  // CRC LSB 0x0000FF00
			AntTestMsg[AntTestMsg_Length - 1] = (uint8_t)(uCRC);       // CRC LSB 0x000000FF

			nTxMsgState |= 0x04;
			usleep(4900000);
		}
		else
		{
			usleep(2500000);
		}
	}

	return NULL;
}
//int Balise_Rcv_Flag = 0;
//int Balise_Timeout=0;
//uint32_t Gathered_Total_Telegrams = 0;

void* V1TxTask(void* args)
{
    int i;
 //   int len;

    uint8_t StateTemp = 0;

    while (atomic_load(&g_run))
    {
        StateTemp = nTxMsgState;
        if (StateTemp != 0x00)
        {
            for (i = 0; i < 4; i++)
            {
                if ((StateTemp >> i) & 0x01)
                {
                    int total_len = nV1LengthInfo[i];
 //                   int written = 0;
#if 0
                    if (i == 0) {
                        printf("UART BtmStatMsg : "); //1
                    } else if (i == 1) {
                        printf("UART AliveMsg : "); //2
                    } else if (i == 2) {
                        printf("UART AntTestMsg : "); // 4
                    } else if (i == 3) {
                        printf("UART BalPassMsg : "); // 8
                    }

                    for (int j = 0; j < total_len; j++) {
                        printf("%02X ", arrayPointer[i][j]);
                    }

                    printf("\n");
#endif

#if 0
                    if (i ==3)
                    {
                        printf("UART BalPassMsg Send \n");
                        for(int j = 0; j < total_len; j++) {
                            printf("%02X ", BalPassQue[j]);
                        }
                        printf("\n");
                    }
                    if(i==3)
                        printf("err_code : %02X\n", error_flag);
#endif

                    ssize_t sent = 0;
                    while (sent < total_len) {
                        ssize_t n = write(uart_fd, arrayPointer[i] + sent, total_len - sent);
                        if (n < 0) {
                            perror("UART write failed");
                            break;
                        }
                        sent += n;
 //printf("V1 UART Sent : %d\n", sent);
                    }

                    //usleep(1000);

                    // 시퀀스 넘버 증가 (단, BalPass는 제외)
                    if (i != 3) {
                        arrayPointer[i][1]++;
                        if (arrayPointer[i][1] == 0) arrayPointer[i][1] = 1;
                    } else {
                        // printf("UART Seq[%d]\n", arrayPointer[i][1]);
                    }
                }
            }
        }
        nTxMsgState &= ~StateTemp;
        usleep(1000); // 1ms
    }

    close(uart_fd);
    return NULL;
}

void* V1RxTask(void* args)
{

    BtmStatMsg[0] = 1; // Header
    BtmStatMsg[1] = 0; // Seq Num
    BtmStatMsg[2] = 0; // Length MSB
    BtmStatMsg[3] = 11; // Length LSB

    bool valid;
    uint8_t MsgBox[V1_MAX_bytes];
    printf("V1RxTask Start\n");

    while (atomic_load(&g_run))
    {
        int bytes_read = 0;
 //       int total_read = 0;

        bytes_read = read(uart_fd, MsgBox, sizeof(MsgBox));
        if (bytes_read > V1_MAX_bytes){
            tcflush(uart_fd, TCIFLUSH);
            DBG_V1('x');
            continue;
        }
        else if (bytes_read < V1_MAX_bytes){ /*underflow or timeout*/
            if (bytes_read > 0) {
                DBG_V1('u');
            }
            else{
                DBG_V1('t'); // timeout
            }
            continue;
        }
        else{
 //           uint32_t uReadTick = uBTMTick;
            uint32_t uCRC = 0;
            valid = verify_crc32(MsgBox, sizeof(MsgBox));
            if(valid == false)
            {
                DBG_V1('e');
                continue;
            }

            BtmStatMsg[4] = 'O';
            BtmStatMsg[5] = 'C';
            BtmStatMsg[6] = 'T';
            BtmStatMsg[7] = '-';

            MakeBtmStatMsg(BtmStatMsg, MsgBox);

            uCRC = Cal_CRC32(BtmStatMsg, BtmStatMsg_Length - 4);

            BtmStatMsg[BtmStatMsg_Length - 4] = (uint8_t)(uCRC >> 24);
            BtmStatMsg[BtmStatMsg_Length - 3] = (uint8_t)(uCRC >> 16);
            BtmStatMsg[BtmStatMsg_Length - 2] = (uint8_t)(uCRC >> 8);
            BtmStatMsg[BtmStatMsg_Length - 1] = (uint8_t)(uCRC);
            nTxMsgState |= 0x01;
            if(MsgBox[4] == '1')
            {
                bTestModeState = true;
                printf("Test Mode ON,TP = %d\n", MsgBox[10]);
            }
            else
            {
                bTestModeState = false;
                 printf("Test Mode ON,TP = %d\n", MsgBox[10]);
            }

        }
        DBG_V1('o'); // timeout
        tcflush(uart_fd, TCIFLUSH);  // rx flush
//        memset(MsgBox, 0, sizeof(MsgBox));
//        usleep(50 * 1000); // 50ms 대기
    }

    close(uart_fd);
    return NULL;
}

uint32_t be_to_u32(const uint8_t *data) {
    return (uint32_t)data[0] << 24 |
           (uint32_t)data[1] << 16 |
           (uint32_t)data[2] << 8  |
           (uint32_t)data[3];
}

int16_t be_to_i16(const uint8_t *data) {
    return (int16_t)((data[0] << 8) | data[1]);
}

void parse_v2_frame(const uint8_t *buf, InterfaceV2Frame *frame) {
    frame->distance        = be_to_u32(&buf[0]);
    frame->distance_error  = be_to_u32(&buf[4]);
    frame->speed           = be_to_i16(&buf[8]);
    frame->time            = be_to_u32(&buf[10]);
    frame->time_error      = buf[14];
    frame->seq_num         = buf[15];
    frame->crc32           = be_to_u32(&buf[16]);
}

void* V1RxTask_v2(void* args)
{
    uint8_t MsgBox[V2_MAX_bytes];
    BTM_SD sd;
    InterfaceV2Frame v2Frame;
   // uint32_t FPGA_crc;
    bool valid;
 //   uint32_t prev_distance = 0;
  //  uint32_t prev_speed = 0;
 //   uint32_t prev_time = 0;
    printf("V1RxTask_v2 Start\n");
    while (atomic_load(&g_run))
    {
        int bytes_read = 0;
//        int total_read = 0;

        bytes_read = read(uart_fd2, MsgBox, sizeof(MsgBox)); //v2
        if (bytes_read > V2_MAX_bytes){
            tcflush(uart_fd2, TCIFLUSH);
        //    printf("v2 Len err %d\n", bytes_read);
            DBG_V2('X');
            continue;
            }
        else if (bytes_read < V2_MAX_bytes){ /*underflow or timeout*/
            if (bytes_read > 0) {
                 DBG_V2('U');
            }
            else{
                DBG_V2('T'); // timeout
            }
            continue;
        }
        else{ /*just fit ok then = 20 */
            valid = verify_crc32(MsgBox, sizeof(MsgBox));
            if(valid == false)
            {
                DBG_V2('E');
                continue;
            }
            parse_v2_frame(MsgBox, &v2Frame); // v2 == big endian
            v2_tick = uBTMTick;

            // sd.ack = 1;
            sd.ack = 0;
            sd.cnt = tp_cnt;
            // sd.cnt = 1;
            sd.active = 1;
            sd.distance     = v2Frame.distance;
            sd.speed        = v2Frame.speed;
            sd.time         = v2Frame.time;
            v2_time = v2Frame.time;
            v2_distance = v2Frame.distance;
            v2_speed = v2Frame.speed;
//printf("v2 distance = %d, speed = %d, time = %d\n", v2Frame.distance, v2Frame.speed, v2Frame.time);
            sd.crc32 = eim_crc(&sd);

            *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_ATP_STATUS) =0x0003; //필수
            *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_DATA)      = (uint16_t)((sd.fsn << 8) | (sd.active << 7) | (sd.ack << 1) | (sd.cnt << 0));
            *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_SPD)       = sd.speed;
            *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_TIME_H)    = (uint16_t)(sd.time>>16);
            *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_TIME_L)    = (uint16_t)(sd.time&0xFFFF);
            *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_DIST_H)    = (uint16_t)(sd.distance>>16);
            *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_DIST_L)    = (uint16_t)(sd.distance&0xFFFF);
            *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_CRC_H)     = (uint16_t)(sd.crc32>>16);
            *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_CRC_L)     = (uint16_t)(sd.crc32&0xFFFF);

            // usleep(1000);
            // _gpio_set_val(DEC_WRITE , 1);
            // usleep(1000);
            // _gpio_set_val(DEC_WRITE , 0);
            DBG_V2('O');
        }
        tcflush(uart_fd2, TCIFLUSH);
    }
    close(uart_fd2);
    return NULL;
}

void CalTime(uint8_t* abyTimeinfo ,uint32_t uTime,int index)
{
   uint32_t temp;
   //Hour
   temp = uTime / 36000000;
   abyTimeinfo[index + 0] = ByteToHex[temp / 10];
   abyTimeinfo[index + 1] = ByteToHex[temp % 10];
   uTime %= 36000000;

   //Minute
   temp = uTime / 600000;
   abyTimeinfo[index + 2] = ByteToHex[temp / 10];
   abyTimeinfo[index + 3] = ByteToHex[temp % 10];
   uTime %= 600000;

   //Sec
   temp = uTime / 10000;
   abyTimeinfo[index + 4] = ByteToHex[temp / 10];
   abyTimeinfo[index + 5] = ByteToHex[temp % 10];
   uTime %= 10000;

   //Millisecond
   abyTimeinfo[index + 7] = ByteToHex[uTime / 1000];
   uTime %= 1000;
   abyTimeinfo[index + 8] = ByteToHex[uTime / 100];
   uTime %= 100;
   abyTimeinfo[index + 9] = ByteToHex[uTime / 10];
   abyTimeinfo[index + 10] = ByteToHex[uTime%10];
   //Dot
   abyTimeinfo[index + 6] = '.';
}

//int BalPassDataParse(uint8_t abyBuffer[],uint32_t nRcvTickTime,int good_tele_count_distance_cal)
int BalPassDataParse(uint8_t abyBuffer[],uint16_t Tot_telegrams)
{
    uint32_t    udiffTick = 0;
    uint16_t    pergd_telegrams = 0;
    uint8_t abyTempBuffer[BalPassMsg_Length];

	abyTempBuffer[0] = 0x04;  // Header
	abyTempBuffer[1] = nMsgCount;  // SeqNum
	abyTempBuffer[2] = 0x01;  // Data Length(MSB)
	abyTempBuffer[3] = 0x07;  // Data Length(LSB)
	abyTempBuffer[4] = 'O';
	abyTempBuffer[5] = 'C';
	abyTempBuffer[6] = 'T';
	abyTempBuffer[7] = '-';

//    uint32_t uCalPosition = 0;
	int i = 0;

    //Buffer Index   4 ~ 107 (Telegram data)
	//BAL_PASS Index 8 + 0 ~ 8 + 207 (User Decode Bits)

	//if(!error_flag)
    if (!abyBuffer[54])
	{
		for (i = 0; i < 104; i++)
		{
	//		abyTempBuffer[8 + 0 + i * 2] = (uint8_t)' ';
	//		abyTempBuffer[8 + 1 + i * 2] = (uint8_t)' ';
			abyTempBuffer[8 + 0 + i * 2] = ByteToHex[(uint8_t)(abyBuffer[4 + i] >> 4)];
			abyTempBuffer[8 + 1 + i * 2] = ByteToHex[(uint8_t)(abyBuffer[4 + i]) & 0x0F];
		}
	}
	else
	{
		for (i = 0; i < 104; i++)
		{
			abyTempBuffer[8 + 0 + i * 2] = (uint8_t)'X';
			abyTempBuffer[8 + 1 + i * 2] = (uint8_t)'X';
		}
		//printf("Err Telegram\n");
	}

	abyTempBuffer[8 + 208] = '-';

    //Buffer Index 108 ~ 111
	//BAL_PASS Index 8 + 209 ~ 8 + 219(Balise Time Location)
#if 1
	uint32_t uTime = abyBuffer[113];
	uTime |= (uint32_t)(abyBuffer[112] << 8);
	uTime |= (uint32_t)(abyBuffer[111] << 16);
	uTime |= (uint32_t)(abyBuffer[110] << 24);
#else
    uint32_t uTime = v2_time + (uReportTick - v2_tick);
    //printf("uTime = %08X\n", uTime);
#endif

    CalTime(abyTempBuffer,uTime,8+209);

#if 0
    printf("TimeLocation : %c%c%c%c%c%c%c%c%c%c%c   ", abyTempBuffer[8 + 209],
        abyTempBuffer[8 + 210], abyTempBuffer[8 + 211], abyTempBuffer[8 + 212], abyTempBuffer[8 + 213], abyTempBuffer[8 + 214], abyTempBuffer[8 + 215], abyTempBuffer[8 + 216], abyTempBuffer[8 + 217], abyTempBuffer[8 + 218], abyTempBuffer[8 + 219]);
#endif

	abyTempBuffer[8 + 220] = (uint8_t)'-';

    //Buffer Index 112 ~ 115
	//BAL_PASS Index 8 + 221 ~ 8 + 230  (Balise Distance Location)
	uint32_t uDistance = abyBuffer[117];
	uDistance |= (uint32_t)(abyBuffer[116] << 8);
	uDistance |= (uint32_t)(abyBuffer[115] << 16);
	uDistance |= (uint32_t)(abyBuffer[114] << 24);

    for (int i = 0; i < 9; i++)
    {
      abyTempBuffer[8 + 229 - i] = CounterBuf[uDistance % 10];
      uDistance /= 10;
    }

    //CaluDistance(&abyTempBuffer[8+221], uDistance, 8);
	abyTempBuffer[8 + 230] = '0';  // *10 -> to mm
	abyTempBuffer[8 + 231] = '-';

   //diffTick = uReportTick - uBTMTick; // calc reporting time
   // udiffTick = uBTMTick -uReportTick; // calc reporting time
   //BAL_PASS Index 8 + 232 ~ 8 + 242  (BTM Reporting Time)

    // udiffTickG =  uBTMTick;
     udiffTick = uBTMTick;
     udiffTick -= v2_tick;
    //printf("v2_time = %d,diff=%d\n",v2_time,v2_tick);
	CalTime(abyTempBuffer,(v2_time + udiffTick),8+232);

	abyTempBuffer[8 + 243] = '-';

/**********Overall number(Not Used = space)**********/
    //BAL_PASS Index 8 + 244 ~ 8 + 249 (Overall number of non-overlapping good telegrams)

	//if(!error_flag)
    if (!abyBuffer[54])
    {
        abyTempBuffer[252] = ByteToHex[Tot_telegrams / 1000];
        abyTempBuffer[253] = ByteToHex[(Tot_telegrams / 100) % 10];
        abyTempBuffer[254] = ByteToHex[(Tot_telegrams / 10) % 10];
        abyTempBuffer[255] = ByteToHex[Tot_telegrams % 10];
    }
    else
    {
        abyTempBuffer[8 + 244] = '0';
        abyTempBuffer[8 + 245] = '0';
        abyTempBuffer[8 + 246] = '0';
        abyTempBuffer[8 + 247] = '0';
    }

	abyTempBuffer[8 + 248] = '.';
	abyTempBuffer[8 + 249] = '0';
/*******************************************/

	abyTempBuffer[8 + 250] = '-';

    //BAL_PASS Index  8 + 251 ~ 8 + 252
	abyTempBuffer[8 + 251] = ' ';
	abyTempBuffer[8 + 252] = 'A';

	abyTempBuffer[8 + 253] = '-';

	//BAL_PASS Index 8 + 254 ~ 8 + 258 (Percentage of good telegrams)
	abyTempBuffer[8 + 254] = ByteToHex[pergd_telegrams / 1000];
	abyTempBuffer[8 + 255] = ByteToHex[(pergd_telegrams / 100) % 10];
	abyTempBuffer[8 + 256] = ByteToHex[(pergd_telegrams / 10) % 10];
	abyTempBuffer[8 + 257] = '.';
	abyTempBuffer[8 + 258] = ByteToHex[pergd_telegrams % 10];

	uint32_t uCRC = Cal_CRC32(abyTempBuffer, BalPassMsg_Length - 4);

	abyTempBuffer[BalPassMsg_Length - 4] = (uint8_t)(uCRC >> 24); // CRC MSB 0xFF000000
	abyTempBuffer[BalPassMsg_Length - 3] = (uint8_t)(uCRC >> 16); // CRC MSB 0x00FF0000
	abyTempBuffer[BalPassMsg_Length - 2] = (uint8_t)(uCRC >> 8);  // CRC LSB 0x0000FF00
	abyTempBuffer[BalPassMsg_Length - 1] = (uint8_t)(uCRC);       // CRC LSB 0x000000FF

	memcpy(BalPassQue, abyTempBuffer, sizeof(BalPassMsg[0])*BalPassMsg_Length);

    return 0;
}

void* threadFaultMonitor(void* args)
{
    uint32_t currTick		 	= 0;
    uint32_t faultSigfirstTime 	= 0;
	TRACE_INFO("Start threadFaultMonitor Thread");

	while(atomic_load(&g_run))
	{
//#if 0
		if(g_faultSigFlag != 0) {
			usleep(100*1000);
			continue;
		}
//#endif
		if(_gpio_get_val(DEC_STATUS) == 0)
		{
			currTick = uBTMTick;

			if((g_faultSigFlagBkup == 1)&&(ABS_SUB(currTick, faultSigfirstTime) >= 10000))
			{
                _gpio_set_val(Tel_EN , 1);
                _gpio_set_val(FAULT , 1);
                fault_status = 0;

				TRACE_INFO("## Fault Signal Maintain Time = %d (us)", ABS_SUB(currTick, faultSigfirstTime) * 100);
				g_faultSigFlag = 1;
			}

			if(g_faultSigFlagBkup == 0)
			{
				faultSigfirstTime = uBTMTick;
				g_faultSigFlagBkup = 1;
			}
		}
		else
		{
			g_faultSigFlagBkup = 0;
		}
//printf("DEC_STATUS = %d\n",x);
		usleep(100*1000);
	}
}

struct timeval tv;
struct timeval tv2;

#define PERIOD_US 1000  // 1ms
void* timer_thread(void* arg) {
    uint32_t t,t1 = 0;
        atomic_int *run_flag = (atomic_int *)arg;

    struct sched_param sp = { .sched_priority = 60 };
    pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp);

    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);

    unsigned long long tick = 0;

    while (atomic_load(&run_flag)) {
        // 다음 절대시간 갱신
        next.tv_nsec += PERIOD_US * 1000;
        while (next.tv_nsec >= 1000000000) {
            next.tv_nsec -= 1000000000;
            next.tv_sec++;
        }
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
        tick++;
//        on_tick(tick);
         if (Balise_Rcv_Flag){
            if (Balise_Timeout<Bal_TimeoutMax){  // timeout and readyto send
                Balise_Timeout++;
            }
            else { // timeout occured
                t = uBTMTick;
                t1 = t;
                t1 -= Real_uts1;
                t -= Real_uts;
                balpasstask_Act1(); // register to send.
printf("\n(main)Ga%d,Re=%d,WMx=%d(u:%du1:%d)\n",Gathered_Total_Telegrams,Real_Telegrams,Balise_Timeout,t,t1);
                Gathered_Total_Telegrams = 0;
                Gathered_Good_Telegrams = 0;
                Balise_Rcv_Flag = 0;
                Balise_Timeout=0;
                Real_Telegrams = 0;
            }
         }
       else {
         Gathered_Total_Telegrams = 0;
         Gathered_Good_Telegrams = 0;
         Balise_Timeout=0;
        }

        if (Tel_Rcv_Flag){
            if (Tel_Timeout < Tel_TimeoutMax){
                Tel_Timeout++;
                }
            else { // timeout occured
                t = uBTMTick;
                t -= Real_uts1;
                printf("\n(main-) Tel=%d(u:%d)\n",Tel_Counts,t);
                GetTelegramFromFPGA(Tel_Counts);
                balpasstask_Act(Tel_Counts);
                // balpasstask_Act1();
                Tel_Rcv_Flag = 0;
                Tel_Timeout = 0;
                Tel_Counts =0;
                }
         }
        else {
        Tel_Timeout = 0;
        Tel_Counts =0;
        }

    }
    return NULL;
}

static void creatTask()
{
    int ret;

    if((uart_fd = serial_config_blocking("/dev/ttymxc1",B115200,V1_MAX_bytes,V1_Timeout))<0){ // only case receive bytes
        TRACE_ERR("\nCan't open /dev/ttymxc1");
     }
    else{
        TRACE_INFO("\nUART Open uart_fd /dev/ttymxc1");
    }
    if((uart_fd2 = serial_config_blocking("/dev/ttymxc3",B115200,V2_MAX_bytes,V2_Timeout))<0){ // only case receive bytes
        TRACE_ERR("\nCan't open /dev/ttymxc3");
        }
    else{
        TRACE_INFO("\nUART Open uart_fd2 /dev/ttymxc3");
    }

    ret = pthread_create(&attr_V1RxTask_v2, NULL, V1RxTask_v2, NULL);
    if (ret < 0)
    {
        TRACE_ERR("fail create attr_V1RxTask_v2");
    }
    ret = pthread_create(&attr_V1Alive, NULL, V1AliveTask, (void *)NULL);
    if (ret < 0)
    {
        TRACE_ERR("fail create V1AliveTask");
    }

    ret = pthread_create(&attr_V1Rx, NULL, V1RxTask, (void *)NULL);
    if (ret < 0)
    {
        TRACE_ERR("fail create V1RxTask");
    }

    ret = pthread_create(&attr_V1Tx, NULL, V1TxTask, (void *)NULL);
    if (ret < 0)
    {
        TRACE_ERR("fail create V1AliveTask");
    }

    ret = pthread_create(&attr_V1AntTest, NULL, V1AntTestTask, (void *)NULL);
    if (ret < 0)
    {
        TRACE_ERR("fail create V1AliveTask");
    }
    ret = pthread_create(&attr_threadDecDataReady, NULL, threadDecDataReady, (void *)NULL);
    if (ret < 0)
    {
        TRACE_ERR("fail create threadDecDataReady");
    }
        ret = pthread_create(&attr_threadDecDataReady1, NULL, threadDecDataReady1, (void *)NULL);
    if (ret < 0)
    {
        TRACE_ERR("fail create threadDecDataReady1");
    }

    ret = pthread_create(&attr_threadFaultMonitor, NULL, threadFaultMonitor, (void *)NULL);
    if (ret < 0)
    {
        TRACE_ERR("fail create threadFaultMonitor");
    }
    ret = pthread_create(&attr_timer, NULL,timer_thread, &g_run);
    if (ret < 0)
    {
        TRACE_ERR("fail create threadDecDataReady1");
    }

}

#include "mem_map.h"

static void command_v1v2()
{
    BTM_SD sd;

    printf("Init btmAppR at Rina(ver_1.4)...");

    //memset(newTelegramMsg,0,sizeof(newTelegramMsg));
    // CRC 테이블 초기화
    init_crc_table();
    //eim memory init
   // fpga_mem_addr = mem_init(0x50000000,0x2000);
    //if (mem_init(0x50000000,0x2000,&fpga_mem_addr) <0 )
    //    {
     //   TRACE_ERR("fail to map memory");
    //    return;
    //}


   // if(fpga_mem_addr == NULL)
 //mem_init(unsigned long paddr, uint32_t count, MemMapping *m);

    arrayPointer[0] = BtmStatMsg;
	arrayPointer[1] = AliveMsg;
	arrayPointer[2] = AntTestMsg;
	arrayPointer[3] = BalPassQue;

    creatTask();

#if 1
    sd.ack = 0;
    sd.cnt = 1;
    // sd.cnt = 1;
    sd.active = 1;
    sd.distance     = 0;
    sd.speed        = 0;
    sd.time         = 0;

    sd.crc32 = eim_crc(&sd);

    *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_ATP_STATUS) =0x0003; //필수
    *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_DATA)      = (uint16_t)((sd.fsn << 8) | (sd.active << 7) | (sd.ack << 1) | (sd.cnt << 0));
    *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_SPD)       = sd.speed;
    *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_TIME_H)    = (uint16_t)(sd.time>>16);
    *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_TIME_L)    = (uint16_t)(sd.time&0xFFFF);
    *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_DIST_H)    = (uint16_t)(sd.distance>>16);
    *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_DIST_L)    = (uint16_t)(sd.distance&0xFFFF);
    *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_CRC_H)     = (uint16_t)(sd.crc32>>16);
    *(uint16_t *)(fpga_mem_addr + EIM_WR_ADDR_START + EIM_WR_ADDR_CRC_L)     = (uint16_t)(sd.crc32&0xFFFF);

    printf(".. Done \n");
#endif

}

int main(int argc, char *argv[])
{
    MemMapping mm = {0};

    atomic_store(&g_run, 1);
	signal(SIGINT, sig_handler); /*CTRL+C */
    signal(SIGTERM, sig_handler); /*CTRL+C */

    if (mem_init(0x50000000,0x2000, &mm) != 0) {
        perror("mem_init");
        return 1;
    }
    fpga_mem_addr = (void *)mm.user_ptr;

    if (btm_gpio_init() < 0)
	{
        TRACE_ERR("fail to init GPIO");
	}
    command_v1v2();

    TRACE_INFO("Starting BTM Application..\n");

    while(atomic_load(&g_run))
    {
        /**/
       pause();
    }

    if (mem_unmap(&mm) != 0) {
        perror("mem_map_unmap");
        return 1;
    }
    TRACE_INFO("Exit BTM Application");

	return 0;
}
/*************************end of main.c ***************/
#if 0

int CheckSidelobeLimit(uint16_t speed,uint16_t tel_type,uint16_t in_telegrams)//,uint16_t total_telegrams) //,uint16_t error_flag)
{
    int TelegramLimit = 38625;//39177; // std length of Balise
//    if (error_flag){
//         return 0;
 //        in_telegrams = total_telegrams;
//    }  // error exist ok.. not sidelobe
    //if (in_telegrams < 1 ) return -1;
   // if (speed < 100 ) {  /* under 3.6Km/h 386 expected */
   //if (speed < 500 ) {  /* under 18 Km/h 77 expected */
    if (speed < 278 ) {  /* under 18 Km/h 77 expected */
        speed = 277;
    }
    TelegramLimit /= speed;
//    if ( tel_type == 1) TelegramLimit /= 3;

//    if ((TelegramLimit < 1) &&(speed < 13000))  // if speed < 470Km
//         TelegramLimit = 1; // min limit
    if ( tel_type == 1){
          TelegramLimit *= 42;
          TelegramLimit /= 100;
    }
    else {
          TelegramLimit *= (42*3);
          TelegramLimit /= 100;
    }
 printf("tel_type=%d,speed=%d,in_tgrams=%d,limits=%d\n",tel_type,speed,in_telegrams,TelegramLimit);
    if (TelegramLimit < 1) TelegramLimit = 1;
    if (in_telegrams > TelegramLimit)
        return 0;
    else
        return -1;
}
/***************************************************/

void push_balpass_event(const uint16_t* telegram)
{
    pthread_mutex_lock(&balpass_mutex);

    int next_head = (balpassHead + 1) % MAX_BALPASS_QUEUE;
// check check empty-- insert
    while (next_head == balpassTail){
       pthread_mutex_unlock(&balpass_mutex);
printf("BalPas queue full wait..5ms\n");
       usleep(5000); // 5ms
       next_head = (balpassHead + 1) % MAX_BALPASS_QUEUE;
    }
    pthread_mutex_lock(&balpass_mutex);

    if (next_head != balpassTail)  // 큐가 가득 차지 않았을 때만 저장
    {
        memcpy(balpassQueue[balpassHead].telegram, telegram, sizeof(uint16_t) * TELEGRAM_WORDS); // 60 words
        balpassHead = next_head;
    }
    else
    {
        // TRACE_ERR("BalPass queue overflow");
    }
    //printf("B= %d\n",good_tele_count);


    pthread_mutex_unlock(&balpass_mutex);
}

bool pop_balpass_event(uint16_t* out_telegram)
{
    pthread_mutex_lock(&balpass_mutex);

    if (balpassHead == balpassTail)
    {
        pthread_mutex_unlock(&balpass_mutex);
        return false;  // 큐가 비어 있음
    }
/*fixed 20250818 by R */
//    memcpy(out_telegram, balpassQueue[balpassTail].telegram, sizeof(uint16_t) * 60);
    memcpy(out_telegram, balpassQueue[balpassTail].telegram,sizeof(uint16_t) * TELEGRAM_WORDS);// sizeof(uint16_t) * 60);
    balpassTail = (balpassTail + 1) % MAX_BALPASS_QUEUE;

    pthread_mutex_unlock(&balpass_mutex);
    return true;
}
#endif
/**************************end of main.c ***************/