#include "uart.h"


/* insert bolocking mode for serial mode */
int serial_config_blocking(const char *device, speed_t baudrate,
                           int nbytes, int timeout_100ms)
{
    int fd = open(device, O_RDWR | O_NOCTTY);
    if (fd < 0) { perror("open"); return -1; }

    /* 혹시라도 O_NONBLOCK으로 열렸다면 해제 */
    int fl = fcntl(fd, F_GETFL);
    if (fl != -1) fcntl(fd, F_SETFL, fl & ~O_NONBLOCK);

    struct termios tio;
    if (tcgetattr(fd, &tio) < 0) { perror("tcgetattr"); close(fd); return -1; }

    cfmakeraw(&tio);                      /* 입력/출력 모두 raw */
    tio.c_cflag |= (CLOCAL | CREAD);      /* 수신 허용, 모뎀신호 무시 */
#ifdef CRTSCTS
    tio.c_cflag &= ~CRTSCTS;              /* HW flow off (필요시 켜십시오) */
#endif
    tio.c_cflag &= ~CSIZE;  tio.c_cflag |= CS8;  /* 8-bit */
    tio.c_cflag &= ~PARENB;                /* No parity */
    tio.c_cflag &= ~CSTOPB;                /* 1 stop bit */
    tio.c_iflag &= ~(IXON | IXOFF | IXANY);/* SW flow off */
    tio.c_oflag &= ~OPOST;                 /* 출력 후처리 금지(이미 cfmakeraw가 끄지만 안전핀) */

    if (cfsetispeed(&tio, baudrate) < 0 || cfsetospeed(&tio, baudrate) < 0) {
        perror("cfset*speed"); close(fd); return -1;
    }

    if (nbytes < 1) nbytes = 1;
    if (timeout_100ms < 0) timeout_100ms = 0;
    if (timeout_100ms > 255) timeout_100ms = 255; /* 최대 25.5초 */

    /* VMIN/VTIME 규칙:
       - VMIN>0, VTIME>0 : 첫 바이트는 무한대 대기, 첫 바이트 수신 후 인터바이트 타임아웃(0.1s*VTIME) */
    tio.c_cc[VMIN]  = (cc_t)nbytes;
    tio.c_cc[VTIME] = (cc_t)timeout_100ms;

    if (tcsetattr(fd, TCSANOW, &tio) < 0) { perror("tcsetattr"); close(fd); return -1; }
    /* 기존 쓰레기 버퍼 정리 */

    tcflush(fd, TCIOFLUSH);

	fl = fcntl(fd, F_GETFL);
	if (fl == -1) { perror("fcntl F_GETFL"); /* handle */ }

	if (fcntl(fd, F_SETFL, fl & ~O_NONBLOCK) == -1) {
    	perror("fcntl F_SETFL"); /* handle */
		}

    return fd;
}

int setup_uart(const char *device, speed_t baudrate) {
    int fd = open(device, O_RDWR | O_NOCTTY);
    if (fd < 0) {
        perror("open");
        return -1;
    }

#if 1
    struct termios options;
    tcgetattr(fd, &options);

    // Baud rate
    cfsetispeed(&options, baudrate);
    cfsetospeed(&options, baudrate);

    // 기본 설정: 8N1, no flow control, raw mode
    options.c_cflag |= (CLOCAL | CREAD);   // Enable receiver, local mode
    options.c_cflag &= ~CSIZE;
    options.c_cflag |= CS8;                // 8-bit
    options.c_cflag &= ~PARENB;            // No parity
    options.c_cflag &= ~CSTOPB;            // 1 stop bit
    options.c_cflag &= ~CRTSCTS;           // No hardware flow control

    options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG); // raw input
    options.c_iflag &= ~(IXON | IXOFF | IXANY);         // no software flow ctrl
    options.c_oflag |= OPOST;                          // raw output

    tcsetattr(fd, TCSANOW, &options);
#else
	struct termios newtio;

	memset(&newtio, 0, sizeof(newtio));
	newtio.c_cflag = _uartSpeed(baudrate);
	newtio.c_cflag |= (CLOCAL | CREAD);
	newtio.c_cflag |= CS8;
	newtio.c_cflag &= ~PARENB;
	newtio.c_cflag &= ~CSTOPB;
	newtio.c_cflag &= ~CSIZE;
	newtio.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);

	newtio.c_oflag &= ~OPOST;

	tcsetattr(fd, TCSANOW, &newtio);
	tcflush(fd, TCIOFLUSH);

    /* RS485 */
    struct serial_rs485 rs485conf;
	if (ioctl(fd, TIOCGRS485, &rs485conf) < 0)
	{
		printf("Error: TIOCGRS485 ioctl not supported.\n");
	}
	rs485conf.flags |= SER_RS485_ENABLED;
	/* Set logical level for RTS pin equal to 1 when sending: */
	rs485conf.flags |= SER_RS485_RTS_ON_SEND;
	/* or, set logical level for RTS pin equal to 0 after sending: */
	rs485conf.flags &= ~(SER_RS485_RTS_AFTER_SEND);
	/* Set this flag if you want to receive data even whilst sending data */
	rs485conf.flags &= ~(SER_RS485_RX_DURING_TX);

	if (ioctl(fd, TIOCSRS485, &rs485conf) < 0)
	{
		printf("Error: TIOCSRS485 ioctl not supported.\n");
	}

#endif
    return fd;
}
/*************************************************************/
/*********************************************************** */
#if 0
static int _uartSpeed(int s)
{
	switch (s) {
	case 9600:
		return B9600;
	case 19200:
		return B19200;
	case 38400:
		return B38400;
	case 57600:
		return B57600;
	case 115200:
		return B115200;
	case 230400:
		return B230400;
	case 460800:
		return B460800;
	case 500000:
		return B500000;
	case 576000:
		return B576000;
	case 921600:
		return B921600;
	case 1000000:
		return B1000000;
	case 1152000:
		return B1152000;
	case 1500000:
		return B1500000;
	case 2000000:
		return B2000000;
	case 2500000:
		return B2500000;
	case 3000000:
		return B3000000;
	case 3500000:
		return B3500000;
	case 4000000:
		return B4000000;
	default:
		return B0;
	}
}
#endif
/*************************************************************/
/*********************************************************** */
