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

#ifndef __TMP_TYPES_H__
#define __TMP_TYPES_H__

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "net_statistics.h"


#if 1   /* modified 23.08.18 : Add ATPU2 Data */
#define DEC_READ_SIZE               (EIM_RD_IDX_CRC32+2)    // include ATPU1 Result
#define DEC_READ_SIZE_TOTAL         (EIM_RD_IDX_DATA_ATPU2+2)    // include ATPU1+2 Result (Total)

#else   /* original Data */
#define DEC_READ_SIZE           (EIM_RD_IDX_CRC32+2)   // 61??? address read (1??? address???? 2Byte Read?????? ?? Read Size = 122Bytes)
#endif

// ---------------------------------------------------------------
//  EIM Write Adress    
// ---------------------------------------------------------------
//  0,1(short/long Type), 2,3(Fix Data= 0x2018), 4~54(Telegram), 55,56(DEC Time Calculation Result), 57,58(DEC Distance Calculation Result), 59,60(DEC CRC32 Calculation Result)
#define EIM_RD_TELGM_ADDR_START     (0x100)
#define EIM_RD_ALIVE_ADDR_START     (0x200)
#define EIM_RD_FAULT_ADDR_START     (0x300)
// Byte Unit Index 
#define EIM_RD_IDX_SEQ          0                       //   Data Type MSB(15bit) : Short = 1, Long = 0
#define EIM_RD_IDX_DATA         1                       //  (EIM_IDX_DTYPE+1), Fix Data = 0x2018
#define EIM_RD_IDX_TGRAM        2                       //  (EIM_IDX_ID+1), [2]
#define EIM_RD_IDX_ERR          54                      // [54] fpga + 0x16C
#define EIM_RD_IDX_TIME         (EIM_RD_IDX_ERR+1)      // [55]     // fpga + 0x16E,170
#define EIM_RD_IDX_DIST         (EIM_RD_IDX_TIME+2)     // [57]     // fpga + 0x172,174
#define EIM_RD_IDX_CRC32        (EIM_RD_IDX_DIST+2)     // [59]     // fpga + 0x176,178
// new
#define EIM_RD_IDX_TIME_ATPU2       (EIM_RD_IDX_CRC32+2)       //[58] 0x17A, 17C
#define EIM_RD_IDX_DIST_ATPU2       (EIM_RD_IDX_TIME_ATPU2+2)  //[60] 0x17E, 0x180
#define EIM_RD_IDX_CRC32_ATPU2      (EIM_RD_IDX_DIST_ATPU2+2)  //[62] 0x182, 184
#define EIM_RD_IDX_DATA_ATPU2       (EIM_RD_IDX_CRC32_ATPU2+2) //[64] 0x186

#define EIM_RD_FPGA1_ADDR       (0x808)
#define EIM_RD_FPGA2_ADDR       (0x80A)


#define DEC_READ_SIZE               (EIM_RD_IDX_CRC32+2)    // include ATPU1 Result
#define DEC_READ_SIZE_TOTAL         (EIM_RD_IDX_DATA_ATPU2+2)    // include ATPU1+2 Result (Total)

// ---------------------------------------------------------------
//  EIM Write Adress    
// ---------------------------------------------------------------
#define EIM_WR_ADDR_START           (0x900)
#define EIM_WR_ADDR_DATA            0                       // 0x900 - FSN[15:8], ACTIVE[7], ACK[1], CNT[0]  
#define EIM_WR_ADDR_SPD             (EIM_WR_ADDR_DATA+2)    // 0x902
#define EIM_WR_ADDR_TIME_H          (EIM_WR_ADDR_SPD+2)     // 0x904
#define EIM_WR_ADDR_TIME_L          (EIM_WR_ADDR_TIME_H+2)  // 0x906
#define EIM_WR_ADDR_DIST_H          (EIM_WR_ADDR_TIME_L+2)  // 0x908
#define EIM_WR_ADDR_DIST_L          (EIM_WR_ADDR_DIST_H+2)  // 0x90A
#define EIM_WR_ADDR_CRC_H           (EIM_WR_ADDR_DIST_L+2)  // 0x90C
#define EIM_WR_ADDR_CRC_L           (EIM_WR_ADDR_CRC_H+2)   // 0x90E

#define EIM_WR_ADDR_COM_VER         (EIM_WR_ADDR_CRC_L+2)           // 0x910

// new
#define EIM_WR_ADDR_DATA_ATPU2      (EIM_WR_ADDR_COM_VER+2)         // 0x912
#define EIM_WR_ADDR_SPD_ATPU2       (EIM_WR_ADDR_DATA_ATPU2+2)      // 0x914     
#define EIM_WR_ADDR_TIME_H_ATPU2    (EIM_WR_ADDR_SPD_ATPU2+2)       // 0x916
#define EIM_WR_ADDR_TIME_L_ATPU2    (EIM_WR_ADDR_TIME_H_ATPU2+2)    // 0x918
#define EIM_WR_ADDR_DIST_H_ATPU2    (EIM_WR_ADDR_TIME_L_ATPU2+2)    // 0x91A
#define EIM_WR_ADDR_DIST_L_ATPU2    (EIM_WR_ADDR_DIST_H_ATPU2+2)    // 0x91C
#define EIM_WR_ADDR_CRC_H_ATPU2     (EIM_WR_ADDR_DIST_L_ATPU2+2)    // 0x91E
#define EIM_WR_ADDR_CRC_L_ATPU2     (EIM_WR_ADDR_CRC_H_ATPU2+2)     // 0x920
#define EIM_WR_ADDR_ATP_STATUS      (EIM_WR_ADDR_CRC_L_ATPU2+2)     // 0x922  [1] = ATPU2 Status, [0] = ATPU1 Status

#define EIM_WR_ADDR_FPGA_TICK_H        0x802
#define EIM_WR_ADDR_FPGA_TICK_L        0x800

#define ABS_SUB(a,b)    ((a>b)?(a-b):(b-a))



#define GNU_PACK __attribute__((__packed__))
// #define GNU_PACK

#define BTM_VER_MAJOR   2
#define BTM_VER_MINOR   1
//--------------------------------------------------------------------------------
/* Shared memory Key */
//--------------------------------------------------------------------------------



enum
{
    SHM_VERSION_KEY             = 10000, /* SERVICE Version */    
    SHM_BTM_DATA_KEY,
    SHM_TRAIN_ESW_STATUS_KEY,
    SHM_TRAIN_DIO_KEY,
    SHM_TCMS_HANDLE_KEY,
    SHM_TRAIN_TCMS_STATUS_KEY,
    SHM_END
};

enum TMT_OPCODE
{
    OP_DSR = 1,
    OP_DSP,
    OP_UPDATE_REQ,
    OP_UPDATE_REP,

    OP_SET_DO = 10,
    OP_SET_DIO,
    OP_UNSET_DIO,
    OP_STATUS_REQ = 20,

    OP_UPDATE_ZIP = 30,
    OP_UPDATE_SSH = 40,

    OP_AGING_TEST_START = 257,
    OP_AGING_TEST_STOP,
};


//--------------------------------------------------------------------------------
// TMT Header
//--------------------------------------------------------------------------------

typedef struct _dev_status
{
    uint8_t cpu_usage;
    uint8_t ram_usage;
    
    uint8_t board_temp;
    uint8_t board_id;
    
    uint32_t uptime;

    uint8_t macaddress[6];
    uint8_t spare02;

    uint8_t sdcard_mounted;
        
    uint32_t ipaddr;

    uint16_t app_version[3];
    uint16_t lib_version[3];

    uint16_t fpga_version[2];        

    //BTM IOS
    uint16_t adc;
    uint8_t  gpio[10];

    NET_STATISTICS_T net_statistics;
   

} GNU_PACK COM_STATUS_T;


typedef struct _aptu_status
{
    uint8_t atpu_1_status:1;
    uint8_t atpu_2_status:1;
    uint8_t reserved_1:6;
    
    uint8_t reserved_2[3];

} GNU_PACK ATP_STATUS_T;


typedef struct
{
    uint8_t PI_0;
    uint8_t PI_1;
    uint8_t PI_2;
    uint8_t ver;

    uint16_t prgid;

    uint16_t opcode;
    uint16_t seq;
    uint32_t timestamp;
    uint32_t devID;
    uint32_t srcIP;
    uint16_t length;

} GNU_PACK TMT_HEADER_T;



//--------------------------------------------------------------------------------
// TRDP Header
//--------------------------------------------------------------------------------

/** TRDP process data header - network order and alignment    */
typedef struct
{
    uint32_t  sequenceCounter;                    /**< Unique counter (autom incremented)                     */
    uint16_t  protocolVersion;                    /**< fix value for compatibility (set by the API)           */
    uint16_t  msgType;                            /**< of datagram: PD Request (0x5072) or PD_MSG (0x5064)    */
    uint32_t  comId;                              /**< set by user: unique id                                 */
    uint32_t  etbTopoCnt;                         /**< set by user: ETB to use, '0' for consist local traffic */
    uint32_t  opTrnTopoCnt;                       /**< set by user: direction/side critical, '0' if ignored   */
    uint32_t  datasetLength;                      /**< length of the data to transmit 0...1432                */
    uint32_t  reserved;                           /**< before used for ladder support                         */
    uint32_t  replyComId;                         /**< used in PD request                                     */
    uint32_t  replyIpAddress;                     /**< used for PD request                                    */
    uint32_t  frameCheckSum;                      /**< CRC32 of header                                        */
} GNU_PACK PD_HEADER;

//--------------------------------------------------------------------------------
// SDR Message (BTM -> ATPU)
typedef struct {
    uint8_t fsn;
    uint8_t ver_l:4;
    uint8_t ver_h:4;
    // uint8_t not_used;

    uint8_t data_type:1;
    uint8_t ack_request:1;
    uint8_t telepower_return:1;
    uint8_t dec_board_return:1;
    uint8_t afe_board_status:1;
    uint8_t tamp_board_status:1;
    uint8_t diagnostic_return:1;
    uint8_t reserved:1;

    uint8_t telegram[104];
    uint32_t balise_time_location;
    uint32_t balise_distance_location;
    uint32_t crc32;
} GNU_PACK BTM_SDR;

//--------------------------------------------------------------------------------
typedef struct
{
    uint8_t not_used;
    uint8_t frame_count;    
    
    uint8_t atp1_data_type:1;
    uint8_t atp1_ack:1;
    uint8_t atp1_telepower:1;
    uint8_t atp1_dec_board_status:1;
    uint8_t atp1_afe_board_status:1;
    uint8_t atp1_tamp_board_status:1;
    uint8_t atp1_diagnostic_status:1;
    uint8_t atp1_recv_status:1;

    uint8_t atp1_version_l:4;
    uint8_t atp1_version_h:4;

    uint8_t telegram[104];    
    uint16_t error_state;

    uint32_t atp1_time;
    uint32_t atp1_distance;
    uint32_t atp1_crc32;

    uint32_t atp2_time;
    uint32_t atp2_distance;
    uint32_t atp2_crc32;

    uint8_t atp2_data_type:1;
    uint8_t atp2_ack:1;
    uint8_t atp2_telepower:1;
    uint8_t atp2_dec_board_status:1;
    uint8_t atp2_afe_board_status:1;
    uint8_t atp2_tamp_board_status:1;
    uint8_t atp2_diagnostic_status:1;
    uint8_t atp2_recv_status:1;

    uint8_t atp2_version_l:4;
    uint8_t atp2_version_h:4;

} GNU_PACK ATP_RD_STATUS_T;


//--------------------------------------------------------------------------------
// SD Message (ATPU -> BTM)
typedef struct {
    uint8_t fsn;

    uint8_t cnt:1;
    uint8_t ack:1;
    uint8_t reserved:5;
    uint8_t active:1;

    uint16_t speed;
    uint32_t time;
    uint32_t distance;		
    uint32_t crc32;
} GNU_PACK BTM_SD;

//--------------------------------------------------------------------------------
// TIME Message (ATPU -> BTM)
typedef struct {
    uint8_t stx;
    uint8_t length;

    uint8_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;

    uint8_t notused[4];		
    uint32_t crc32;
} GNU_PACK BTM_TIME;

//--------------------------------------------------------------------------------
// SD Message Union
typedef union 
{    
    BTM_SD			sd;
    uint8_t			data[sizeof(BTM_SD)];
} BTM_SD_MSG_T;

//--------------------------------------------------------------------------------
// SDR Message Union
typedef union 
{    
    BTM_SDR			sdr;
    uint8_t			data[sizeof(BTM_SDR)];
} BTM_SDR_MSG_T;

//--------------------------------------------------------------------------------
// TRDP SDR Message
typedef struct {
    PD_HEADER		pd;		
    BTM_SDR			sdr;
} GNU_PACK TRDP_SDR_MSG_T;

//--------------------------------------------------------------------------------
// TRDP SD Message
typedef struct {
    PD_HEADER		pd;
    BTM_SD			sd;
} GNU_PACK TRDP_SD_MSG_T;

//--------------------------------------------------------------------------------
// TRDP SD Message
typedef struct {
    PD_HEADER		pd;
    BTM_TIME		sd;
} GNU_PACK TRDP_SD_TIME_MSG_T;


//--------------------------------------------------------------------------------
// TRDP SD/SDR Message
typedef struct {
  BTM_SDR   sdr[2];
  BTM_SD    sd[2];  
} GNU_PACK BTM_SDRSD_T;


typedef struct {
    uint32_t distance;         // 0~3
    uint32_t distance_error;   // 4~7
    int16_t  speed;            // 8~9
    uint32_t time;             // 10~13
    uint8_t  time_error;       // 14
    uint8_t  seq_num;          // 15
    uint32_t crc32;            // 16~19
} InterfaceV2Frame;


typedef struct
{
    uint16_t tick_l;
    uint16_t tick_h;

    uint8_t fpga_1_develop_ver:4;
    uint8_t fpga_1_minor_ver:4;
    uint8_t fpga_1_major_ver:4;
    uint8_t not_used:4;

    uint8_t fpga_2_develop_ver:4;
    uint8_t fpga_2_minor_ver:4;
    uint8_t fpga_2_major_ver:4;
    uint8_t not_used2:4;

} GNU_PACK DEC_STATUS_T;




//--------------------------------------------------------------------------------
typedef void (*DataReadyCallback)(void *data);


#define BTM_DATA_SIZE    (  \
      sizeof(BTM_SDR)*2     \
    + sizeof(BTM_SD)*2      \
    + sizeof(BTM_SDR)*2     \
    + sizeof(BTM_TIME)      \
    + sizeof(DEC_STATUS_T)  \
    + sizeof(COM_STATUS_T)  \
    + sizeof(ATP_STATUS_T)  \
    + sizeof(DataReadyCallback)  \
    + sizeof(void *)  \
)


typedef struct _btm_data
{
    BTM_SDR         sdr[2];
    BTM_SD          sd[2];
    BTM_SDR         telesdr[2];
    BTM_TIME        btm_time;

    DEC_STATUS_T    dec_status;
    COM_STATUS_T    com_status;
    ATP_STATUS_T    atp_status;

    DataReadyCallback data_ready_callback;
    void *dec_mem_addr;    

    uint8_t         reserved[(1024*1024) - BTM_DATA_SIZE];

} GNU_PACK BTM_DATA_T;


#define TMT_MESSAGE_SIZE  ( \
    sizeof(TMT_HEADER_T)    \
    + sizeof(BTM_SDR)*2     \
    + sizeof(BTM_SD)*2      \
    + sizeof(BTM_SD)*2      \
    + sizeof(BTM_TIME)      \
    + sizeof(DEC_STATUS_T)  \
    + sizeof(COM_STATUS_T)  \
    + sizeof(ATP_STATUS_T)  \
)

typedef struct _tmt_msg
{
    TMT_HEADER_T    header;      
    BTM_SD          sd[2];       
    BTM_SDR         sdr[2];      
    BTM_SDR         telesdr[2]; 
    BTM_TIME        btm_time;        
    DEC_STATUS_T    dec_status;  
    COM_STATUS_T    com_status;  
    ATP_STATUS_T    atp_status;  
} GNU_PACK TMT_MSG_T;


typedef struct _tmt_cmd
{    
    uint8_t data[32];    
    
} GNU_PACK TMT_CMD_T;

typedef struct _tmt_cmd_msg
{
    TMT_HEADER_T    header;      
    TMT_CMD_T       data;
} GNU_PACK TMT_CMD_MSG_T;



//--------------------------------------------------------------------------------
//FPGA Data


typedef struct {
    uint8_t atp1_cnt:1;
    uint8_t atp1_ack:1;
    uint8_t atp1_reserved:5;
    uint8_t atp1_active:1;

    uint8_t  atp1_fsn;
    uint16_t atp1_speed;
    uint16_t atp1_time_h;
    uint16_t atp1_time_l;
    uint16_t atp1_distance_h;
    uint16_t atp1_distance_l;

    uint16_t com_version;

    uint8_t atp2_cnt:1;
    uint8_t atp2_ack:1;
    uint8_t atp2_reserved:5;
    uint8_t atp2_active:1;

    uint8_t  atp2_fsn;
    uint16_t atp2_speed;
    uint16_t atp2_time_h;
    uint16_t atp2_time_l;
    uint16_t atp2_distance_h;
    uint16_t atp2_distance_l;

    uint8_t atp1_status:1;
    uint8_t atp2_status:1;
    uint8_t atp1_reserved2:6;

    uint8_t reserved;

} GNU_PACK ATP_WR_STATUS_T;



#endif // __PROTOCOL_H__