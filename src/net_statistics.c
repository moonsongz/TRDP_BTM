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

#include "net_statistics.h"

int _netStatistics(NET_STATISTICS_T *stat)
{
	FILE *fd = NULL;
	static char buf[1024];
    int ret = 0;

	NET_STATISTICS_T netStat;


	T_NETSTAT stats_0[] = {
		{"/sys/class/net/eth0/statistics/tx_bytes"},
		{"/sys/class/net/eth0/statistics/rx_bytes"},
		{"/sys/class/net/eth0/statistics/tx_errors"},
		{"/sys/class/net/eth0/statistics/rx_errors"},
		{"/sys/class/net/eth0/duplex"},
		{"/sys/class/net/eth0/operstate"},
	};

	T_NETSTAT stats_1[] = {
		{"/sys/class/net/eth1/statistics/tx_bytes"},
		{"/sys/class/net/eth1/statistics/rx_bytes"},
		{"/sys/class/net/eth1/statistics/tx_errors"},
		{"/sys/class/net/eth1/statistics/rx_errors"},
		{"/sys/class/net/eth1/duplex"},
		{"/sys/class/net/eth1/operstate"},

	};

	for (int i = 0; i < 6; i++)
	{
		fd = fopen(stats_0[i].node, "r");
		if (fd == NULL)
		{
			// printf(" ERROR : Open Fail %s", stats_0[i].node);
			continue;
		}

		switch (i)
		{
		case 0: //tx_bytes
			ret = fscanf(fd, "%u", &netStat.port[0].txCount);
			break;

		case 1: //rx_bytes
			ret = fscanf(fd, "%u", &netStat.port[0].rxCount);
			break;
		case 2: //tx_errors
			ret = fscanf(fd, "%u", &netStat.port[0].txError);
			break;
		case 3: //rx_errors
			ret = fscanf(fd, "%u", &netStat.port[0].rxError);
			break;
		case 4: //duplex
			ret = fscanf(fd, "%4s", buf);
			netStat.port[0].duplex = ( strstr((const char *)buf, "full") != NULL) ? 1 : 0;
			break;
		case 5: //operstate (link)

			ret = fscanf(fd, "%2s", buf);
			const char* ptr = strstr(buf, "up");

			netStat.port[0].link = (ptr != NULL) ? 1 : 2;

			break;

		default:
			break;
		}
		fclose(fd);
	}


	for (int i = 0; i < 6; i++)
	{
		fd = fopen(stats_1[i].node, "r");
		if (fd == NULL)
		{
			fprintf(stderr, " ERROR : Open Fail %s", stats_1[i].node);
			continue;
		}
		switch (i)
		{
		case 0:		//tx_bytes
			ret = fscanf(fd, "%u", &netStat.port[1].txCount);
			break;

		case 1:		//rx_bytes
			ret = fscanf(fd, "%u", &netStat.port[1].rxCount);
			break;

		case 2:		//tx_errors
			ret = fscanf(fd, "%u", &netStat.port[1].txError);
			break;

		case 3:		//rx_errors
			ret = fscanf(fd, "%u", &netStat.port[1].rxError);
			break;

		case 4:		//duplex
			ret = fscanf(fd, "%4s", buf);
			netStat.port[1].duplex = ( strstr(buf, "full") != NULL) ? 1 : 0;
			break;

		case 5:		//operstate (link)

			ret = fscanf(fd, "%2s", buf);
			const char * ptr = strstr(buf, "up");

			netStat.port[1].link = (ptr != NULL) ? 1 : 2;

			break;

		default:
			break;

		} /* switch */

		fclose(fd);

	} /* for */

	//if(ret < 0) return -1;

	if(stat != NULL) {
		memcpy(stat, &netStat, sizeof(NET_STATISTICS_T));
	}

	return ret;
}