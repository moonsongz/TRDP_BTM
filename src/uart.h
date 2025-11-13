#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <string.h>
#include <linux/serial.h>
#include <sys/ioctl.h>

#define RHM_MODIFIED 1

int setup_uart(const char *device, speed_t baudrate);


#ifdef RHM_MODIFIED

#define V1_MAX_bytes   15  /* 16 bytes */
#define V1_Timeout     10   /* 1000 ms */
#define V2_MAX_bytes   20  /* 16 bytes */
#define V2_Timeout     10   /* 1000 ms */
/* insert bolocking mode for serial mode 13/08/2025 */
int serial_config_blocking(const char *device, speed_t baudrate, int nbytes, int timeout_100ms);

#endif