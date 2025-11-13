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


#ifndef __NET_STATISTICS_H__
#define __NET_STATISTICS_H__

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#ifdef USE_RTNETLINK
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>
#include <ifaddrs.h>
#include <linux/if_link.h>

#include "trace_log.h"
#endif

typedef struct port_status
{
    uint8_t link : 2;		   /* 1 : up,  2 : down */
    uint8_t speed : 2;		   /* 1 : 10M  2 : 100M  3 :  1000M(1G) */
    uint8_t duplex : 1;		   /* 1 : full 0 : half */
    uint8_t rstpPortState : 2; /* 2 : discarding   1 : forwarding  0 : Normal */
    uint8_t rev : 1;

    uint32_t rxCount;
    uint32_t rxError;
    uint32_t txCount;
    uint32_t txError;

} __attribute__((__packed__)) ETH_PORT_STATUS_T;

typedef struct net_statistics
{
    ETH_PORT_STATUS_T port[2];    
} __attribute__((__packed__)) NET_STATISTICS_T;

typedef struct netstat
{
    const char *node;
} T_NETSTAT;

int _netStatistics(NET_STATISTICS_T *stat);

#endif // __NET_STATISTICS_H__