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


#include "btm_io.h"

#ifdef USE_GPIO_MEMMAP

/**
 * @brief 물리 메모리 주소에 대한 메모리 맵핑을 초기화합니다
 *
 * 이 함수는 물리 메모리를 가상 주소 공간으로 맵핑하여 직접 메모리 접근을 가능하게 합니다.
 * 페이지 정렬과 /dev/mem 장치를 통한 메모리 맵핑을 처리합니다.
 *
 * @param paddr 맵핑할 물리 주소
 * @param count 맵핑할 4바이트 워드의 수
 * @return 맵핑된 메모리 영역에 대한 포인터 (성공시), NULL (실패시)
 *
 * 함수 동작:
 * 1. /dev/mem 장치를 엽니다
 * 2. 주소를 페이지 경계에 정렬합니다
 * 3. 물리 메모리를 가상 주소 공간으로 맵핑합니다
 * 4. 요청된 물리 주소에 대한 조정된 가상 주소를 반환합니다
 *
 * @note /dev/mem 접근을 위해 root 권한이 필요합니다
 * @note 맵핑된 메모리는 사용 완료 후 반드시 해제되어야 합니다
 */
#if 0
 int initDecMmap()
{
    void *aligned_vaddr;
    void *mem;
    unsigned long paddr = 0x50000000;

    unsigned long aligned_paddr;
    uint32_t aligned_size;
    int page_size = getpagesize();
    int fd;

   /* WEIM init */

    aligned_paddr = paddr & ~(page_size - 1);
    aligned_size = paddr - aligned_paddr + (0x1000 * 2);
    aligned_size = (aligned_size + page_size - 1) & ~(page_size - 1);

    if ((fd = open("/dev/mem", O_RDWR | O_SYNC, 0)) < 0) {
        TRACE_ERR("Can't open /dev/mem");
        return -1;
    }

    aligned_vaddr = mmap(NULL, aligned_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, aligned_paddr);
    if (aligned_vaddr == MAP_FAILED)
    {
        TRACE_ERR("Error mapping address");
        close(fd);
        return -1;
    }
    close(fd);
    fpga_mem_addr = (char *)aligned_vaddr + (paddr - aligned_paddr);

   TRACE_INFO("FPGA MMAP Success [%p]", fpga_mem_addr);

  return 0;
}
#endif

#endif  // USE_GPIO_MEMMAP

int export_gpio(const char *gpio)
{
    int fd = open("/sys/class/gpio/export", O_WRONLY);
    if (fd < 0) return -1;
    write(fd, gpio, strlen(gpio));
    close(fd);
    return 0;
}

int set_gpio_dir(const char *gpio, const char *dir)
{
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%s/direction", gpio);
    int fd = open(path, O_WRONLY);
    if (fd < 0) return -1;
    write(fd, dir, strlen(dir));
    close(fd);
    return 0;
}

int set_gpio_edge(const char *gpio, const char *edge)
{
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%s/edge", gpio);
    int fd = open(path, O_WRONLY);
    if (fd < 0) return -1;
    write(fd, edge, strlen(edge));
    close(fd);
    return 0;
}
#if 0
int mem_init(unsigned long paddr, uint32_t count, void **mem_out)
/* return: 0 성공, -1 실패 (errno 설정). *mem_out에 가상주소 기록 */
{
    if (!mem_out || count == 0) { errno = EINVAL; return -1; }

    // 4바이트 정렬
    paddr &= ~(unsigned long)3;

    long page_size = sysconf(_SC_PAGESIZE);
    if (page_size <= 0) page_size = 4096;
    unsigned long page_mask = (unsigned long)page_size - 1;

    unsigned long aligned_paddr = paddr & ~page_mask;

    // 길이 계산(오버플로 방지)
    if (count > (SIZE_MAX / 4)) { errno = EOVERFLOW; return -1; }
    size_t bytes = (size_t)count * 4u;

    size_t head_off = (size_t)(paddr - aligned_paddr);
    if (head_off > SIZE_MAX - bytes) { errno = EOVERFLOW; return -1; }

    size_t map_len = head_off + bytes;
    map_len = (map_len + (size_t)page_size - 1) & ~((size_t)page_size - 1);

    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd < 0) {
        fprintf(stderr, "mem_init: open(/dev/mem) failed: %s\n", strerror(errno));
        return -1;
    }

    void *map_base = mmap(NULL, map_len, PROT_READ | PROT_WRITE,
                          MAP_SHARED, fd, (off_t)aligned_paddr);

    int saved = errno;
    close(fd);            // mmap 후 fd 누수 방지
    errno = saved;

    if (map_base == MAP_FAILED) {
        fprintf(stderr, "mem_init: mmap failed: %s\n", strerror(errno));
        return -1;
    }

    *mem_out = (void *)((char *)map_base + (paddr - aligned_paddr));
    return 0;
}

void *mem_init(unsigned long paddr, uint32_t count)
{
    int fd;

    void *aligned_vaddr;
    void *mem;

    unsigned long aligned_paddr;
    uint32_t aligned_size;
    int page_size = getpagesize();

    	/* WEIM init */
	fd = open("/dev/mem", O_RDWR | O_SYNC);

	if (fd < 0) {
		TRACE_ERR("Can't open /dev/mem");
		return NULL;
	}

    paddr &= ~(4 - 1);

    aligned_paddr = paddr & ~(page_size - 1);
    aligned_size = paddr - aligned_paddr + (count * 4);
    aligned_size = (aligned_size + page_size - 1) & ~(page_size - 1);

    aligned_vaddr = mmap(NULL, aligned_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, aligned_paddr);
    if (aligned_vaddr == MAP_FAILED)
    {
        TRACE_ERR("Error mapping address");
        close(fd);
        return NULL;
    }

    mem = (char *)aligned_vaddr + (paddr - aligned_paddr);

    return mem;
}
#endif
/**
 * @brief BTM 시스템의 GPIO 핀을 초기화합니다
 *
 * 이 함수는 USE_GPIO_MEMMAP 정의 여부에 따라 두 가지 방식으로 GPIO를 초기화합니다:
 *
 * USE_GPIO_MEMMAP이 정의되지 않은 경우:
 * - 랙 ID, 통신 신호 및 상태 표시기용 GPIO 핀을 내보냅니다
 * - 핀 방향(입력/출력)을 설정합니다
 * - 출력 핀의 초기값을 설정합니다
 *
 * USE_GPIO_MEMMAP이 정의된 경우:
 * - GPIO1, GPIO2, GPIO4용 메모리 매핑된 GPIO 레지스터를 초기화합니다
 * - 레지스터 직접 접근을 통해 핀 방향을 설정합니다
 * - GPIO1: 13,17번 핀은 출력, 16번 핀은 입력
 * - GPIO2: 16번 핀은 출력, 12,13,14,17번 핀은 입력
 * - GPIO4: 22번 핀은 출력, 17번 핀은 입력
 *
 * @return 초기화 성공시 0 반환
 */
int btm_gpio_init()
{

#ifndef USE_GPIO_MEMMAP

	_gpio_export(RACK_ID_0	);
	_gpio_export(RACK_ID_1	);
	_gpio_export(RX_READY	);
	_gpio_export(Tel_EN		);
	_gpio_export(DEC_READ	);
	_gpio_export(FAULT   	);
	_gpio_export(DEC_SET  	);
	_gpio_export(TEL_LED	);
	_gpio_export(DEC_STATUS	);
	_gpio_export(DEC_WRITE);

	_gpio_set_dir(RACK_ID_0	, GPIO_INPUT, 0);
	_gpio_set_dir(RACK_ID_1	, GPIO_INPUT, 0);
	_gpio_set_dir(RX_READY	, GPIO_INPUT, 0);
	_gpio_set_dir(DEC_SET  	, GPIO_INPUT, 0);
	_gpio_set_dir(TEL_LED	, GPIO_INPUT, 0);
	_gpio_set_dir(DEC_STATUS, GPIO_INPUT, 0);

    _gpio_set_dir(Tel_EN	, GPIO_OUTPUT, 0);
	_gpio_set_dir(DEC_READ	, GPIO_OUTPUT, 0);
	_gpio_set_dir(DEC_WRITE , GPIO_OUTPUT, 0);
	_gpio_set_dir(FAULT   	, GPIO_OUTPUT, 0);

    _gpio_set_val(Tel_EN	, 0);
	_gpio_set_val(DEC_READ	, 0);
	_gpio_set_val(DEC_WRITE , 0);
	_gpio_set_val(FAULT   	, 0);


#else


    // GPIO1
    gpio1_dr    = (uint32_t *)mem_init(GPIO1_DR_ADDR, 1);
    gpio1_gdir  = (uint32_t *)mem_init(GPIO1_GDIR_ADDR, 1);
    gpio1_psr   = (uint32_t *)mem_init(GPIO1_PSR_ADDR, 1);

    //GPIO2
    gpio2_dr    = (uint32_t *)mem_init(GPIO2_DR_ADDR, 1);
    gpio2_gdir  = (uint32_t *)mem_init(GPIO2_GDIR_ADDR, 1);
    gpio2_psr   = (uint32_t *)mem_init(GPIO2_PSR_ADDR, 1);

    //GPIO4
    gpio4_dr    = (uint32_t *)mem_init(GPIO4_DR_ADDR, 1);
    gpio4_gdir  = (uint32_t *)mem_init(GPIO4_GDIR_ADDR, 1);
    gpio4_psr   = (uint32_t *)mem_init(GPIO4_PSR_ADDR, 1);

    //Direction 설정
    *gpio1_gdir |=  ((1 << 13 ) | (0 << 16) | (1 << 17)) ; // 13, 17 out, 16 in
    *gpio1_gdir &= ~((0 << 13 ) | (1 << 16) | (0 << 17)) ; // 13, 17 out, 16 in

    *gpio2_gdir |=  ((0 << 12 ) | (0 << 13) | (0 << 14 ) | (1 << 16) | (0 << 17)); // 16 out
    *gpio2_gdir &= ~((1 << 12 ) | (1 << 13) | (1 << 14 ) | (0 << 16) | (1 << 17)); // 12, 13, 14 in, 17 in

    *gpio4_gdir |=  ((0 << 17)  | (1 << 22)); // 22 out
    *gpio4_gdir &= ~((1 << 17)  | (0 << 22));   // 17 in


#endif  // USE_GPIO_MEMMAP

	TRACE_INFO("GPIO init success");

	return 0;
}


/**
 * @brief GPIO 핀에서 랙 ID를 가져옵니다
 *
 * 이 함수는 다음 두 가지 방식 중 하나로 랙 ID를 읽어옵니다:
 * - USE_GPIO_MEMMAP이 정의되지 않은 경우 RACK_ID_1과 RACK_ID_0 핀을 직접 읽음
 * - USE_GPIO_MEMMAP이 정의된 경우 메모리 매핑된 GPIO를 사용
 *
 * @return int 2비트 랙 ID 값(0-3)
 */
int fpga_get_gpio_rack_id()
{
#ifndef USE_GPIO_MEMMAP

	int id = 0;

	id  = _gpio_get_val(RACK_ID_1) << 1;
	id |= _gpio_get_val(RACK_ID_0);

#else

    int id = 0;
    id = ((*gpio2_dr) >> 13) & 0x03;

#endif  // USE_GPIO_MEMMAP

	return id;
}


#if 0
/**
 * @brief FPGA GPIO RX 준비 상태를 가져옵니다
 *
 * 이 함수는 FPGA GPIO 인터페이스에서 RX_READY 신호를 읽어옵니다.
 * 구현은 직접 메모리 매핑을 사용하는지 또는 GPIO 드라이버 함수를
 * 사용하는지에 따라 달라집니다.
 *
 * @return int RX가 준비되면 1, 준비되지 않았으면 0을 반환
 */

int fpga_get_gpio_rx_ready()
{
#ifndef USE_GPIO_MEMMAP

	return _gpio_get_val(RX_READY);

#else

    return (*gpio1_dr >> 16) & 0x1;

#endif  // USE_GPIO_MEMMAP
}
#endif

/**
 * @brief FPGA의 GPIO 쓰기 값을 설정합니다
 *
 * 이 함수는 컴파일 플래그에 따라 GPIO 쓰기 핀 상태를 제어합니다.
 * USE_GPIO_MEMMAP이 정의되지 않은 경우 _gpio_write 함수를 사용합니다.
 * USE_GPIO_MEMMAP이 정의된 경우 gpio2_dr 레지스터의 16번 비트를 직접 조작합니다.
 *
 * FPGA Write 후 1ms 대기 후 다시 0으로 설정
 *
 * @param val 쓰기 값 (0 또는 0이 아닌 값)
 *           - 0: GPIO 핀을 Low로 설정
 *           - 0이 아닌 값: GPIO 핀을 High로 설정
 *
 * @note 함수 동작은 USE_GPIO_MEMMAP 컴파일 플래그에 따라 달라집니다
 */
void fpga_set_gpio_write(int val)
{
#ifndef USE_GPIO_MEMMAP

	_gpio_write(DEC_WRITE, val);

#else
    if (val == 0)
        *gpio2_dr &= ~(1 << 16);
    else
        *gpio2_dr |= (1 << 16);

#endif  // USE_GPIO_MEMMAP
}


/**
 * @brief FPGA GPIO 텔레그램 활성화 핀의 상태를 설정합니다
 *
 * 이 함수는 USE_GPIO_MEMMAP 정의 여부에 따라 GPIO 헬퍼 함수 또는
 * 직접 메모리 매핑을 통해 텔레그램 활성화 신호를 제어합니다.
 *
 * Telepowering 제어
 *
 * @param val 핀 상태를 설정할 정수 값:
 *            0 = 핀 클리어 (텔레그램 비활성화)
 *            1 = 핀 설정 (텔레그램 활성화)
 *
 * @note USE_GPIO_MEMMAP이 정의된 경우, GPIO1 데이터 레지스터의 17번 비트를 직접 조작
 * @note USE_GPIO_MEMMAP이 정의되지 않은 경우, _gpio_write() 헬퍼 함수 사용
 */
void fpga_set_gpio_tel_en(int val)
{
#ifndef USE_GPIO_MEMMAP
    _gpio_write(Tel_EN, val);
#else
    if (val == 0)
        *gpio1_dr &= ~(1 << 17);
    else
        *gpio1_dr |= (1 << 17);
#endif  // USE_GPIO_MEMMAP
}


/**
 * @brief FPGA 읽기 작업을 위한 GPIO 상태를 설정합니다
 *
 * FPGA 읽기 기능을 위한 GPIO 핀 상태를 제어합니다. 동작은
 * GPIO 메모리 매핑(USE_GPIO_MEMMAP) 사용 여부 또는 표준 GPIO 접근 방식에 따라 달라집니다.
 *
 * CPU에서 DEC의 데이터를 읽어가기 전 신호 전송
 *
 * @param val 설정할 값:
 *            - 0: GPIO1 데이터 레지스터의 13번 비트를 클리어 (메모리 매핑된 경우)
 *            - 0이 아닌 값: GPIO1 데이터 레지스터의 13번 비트를 설정 (메모리 매핑된 경우)
 *
 * @note USE_GPIO_MEMMAP이 정의되지 않은 경우, DEC_READ 파라미터와 함께 _gpio_get_val() 함수를 사용합니다
 */
void fpga_set_gpio_status_read(int val)
{
#ifndef USE_GPIO_MEMMAP

	_gpio_get_val(DEC_READ);

#else
    if (val == 0)
        *gpio1_dr &= ~(1 << 13);
    else
        *gpio1_dr |= (1 << 13);

#endif  // USE_GPIO_MEMMAP
}


/**
 * @brief FPGA GPIO 고장 신호를 설정합니다
 *
 * FPGA GPIO 인터페이스의 고장 신호 출력 핀을 제어합니다.
 * 컴파일 플래그 USE_GPIO_MEMMAP에 따라 메모리 매핑 방식 또는
 * GPIO 드라이버 함수를 사용하여 핀 상태를 설정합니다.
 *
 * 고장 감지, DEC가 고장모드로 들어감
 *
 * @param val 설정할 값 (0 = 고장 신호 해제, 0이 아닌 값 = 고장 신호 설정)
 *
 * @note USE_GPIO_MEMMAP이 정의된 경우, GPIO4 데이터 레지스터의 22번 비트를 직접 수정
 * @note USE_GPIO_MEMMAP이 정의되지 않은 경우, _gpio_write() 드라이버 함수 사용
 */
void fpga_set_gpio_fault(int val)
{
#ifndef USE_GPIO_MEMMAP

	_gpio_write(FAULT, val);

#else
    if (val == 0)
        *gpio4_dr &= ~(1 << 22);
    else
        *gpio4_dr |= (1 << 22);
#endif  // USE_GPIO_MEMMAP
}


//-----------------------------------------------------------------------------------------------
/**
 * @brief FPGA GPIO 고장 상태를 읽어옵니다
 *
 * 이 함수는 다음 두 가지 방식 중 하나로 고장 상태를 읽어옵니다:
 * - USE_GPIO_MEMMAP이 정의되지 않은 경우 GPIO 핀을 _gpio_read()로 읽음
 * - USE_GPIO_MEMMAP이 정의된 경우 GPIO4 DR 레지스터의 22번 비트를 직접 읽음
 *
 * @return int 고장 핀의 상태 (1비트)
 */
int fpga_get_gpio_fault()
{
#ifndef USE_GPIO_MEMMAP
    return _gpio_read(FAULT);
#else
    return (*gpio4_dr >> 22) & 0x1;
#endif  // USE_GPIO_MEMMAP
}


//-----------------------------------------------------------------------------------------------
// DEC 상태 ( 0=고장 , 1=정상상)
//-----------------------------------------------------------------------------------------------
/**
 * @brief 디코더 GPIO 핀의 현재 상태를 가져옴
 *
 * 이 함수는 USE_GPIO_MEMMAP 설정에 따라 직접 GPIO 접근 또는
 * 메모리 매핑된 IO를 통해 디코더 상태를 가져옵니다.
 *
 * @return int 디코더가 활성화되면 1, 그렇지 않으면 0을 반환
 *             - GPIO 사용: DEC_STATUS 핀의 값 반환
 *             - 메모리 맵 사용: GPIO2 데이터 레지스터의 17번 비트 반환
 */
int fpga_get_gpio_dec_status()
{
#ifndef USE_GPIO_MEMMAP
	return _gpio_get_val(DEC_STATUS);
#else
    return (*gpio2_dr >> 17) & 0x1;
#endif  // USE_GPIO_MEMMAP
}


/**
 * @brief 다양한 GPIO 핀의 상태를 가져옴
 *
 * 이 함수는 10개의 서로 다른 GPIO 핀의 상태를 읽어서 상태 배열에 저장합니다.
 * 이 함수는 USE_GPIO_MEMMAP 정의에 따라 두 가지 모드로 동작합니다:
 * 1. 직접 GPIO 접근 함수 사용
 * 2. 메모리 매핑된 GPIO 레지스터 사용
 *
 * 읽어오는 GPIO 핀들:
 * - RACK_ID_0
 * - RACK_ID_1
 * - RX_READY
 * - Tel_EN
 * - DEC_READ
 * - FAULT
 * - DEC_SET
 * - TEL_LED
 * - DEC_STATUS
 * - DEC_WRITE
 *
 * @param[out] status GPIO 상태를 저장할 크기 10의 uint8_t 배열 포인터
 * @return int 성공시 0 반환, GPIO MEMMAP이 초기화되지 않은 경우 -1 반환
 */
int get_gpio_status(uint8_t *status)
{
#ifndef USE_GPIO_MEMMAP
    status[0] = _gpio_get_val(RACK_ID_0);
    status[1] = _gpio_get_val(RACK_ID_1);
    status[2] = _gpio_get_val(RX_READY);
    status[3] = _gpio_get_val(Tel_EN);
    status[4] = _gpio_get_val(DEC_READ);
    status[5] = _gpio_get_val(FAULT);
    status[6] = _gpio_get_val(DEC_SET);
    status[7] = _gpio_get_val(TEL_LED);
    status[8] = _gpio_get_val(DEC_STATUS);
    status[9] = _gpio_get_val(DEC_WRITE);
#else
    if(gpio1_dr == NULL || gpio2_dr == NULL || gpio4_dr == NULL)
    {
        TRACE_ERR("GPIO MEMMAP is not initialized");
        return -1;
    }

    status[0] = (*gpio2_dr >> 13) & 0x1;    //RACK_ID_1
    status[1] = (*gpio2_dr >> 14) & 0x1;    //RACK_ID_0
    status[2] = (*gpio1_dr >> 16) & 0x1;    //RX_READY
    status[3] = (*gpio1_dr >> 17) & 0x1;    //Tel_EN
    status[4] = (*gpio1_dr >> 13) & 0x1;    //DEC_READ
    status[5] = (*gpio4_dr >> 22) & 0x1;    //FAULT
    status[6] = (*gpio4_dr >> 17) & 0x1;    //DEC_SET
    status[7] = (*gpio2_dr >> 12) & 0x1;    //TEL_LED
    status[8] = (*gpio2_dr >> 17) & 0x1;    //DEC_STATUS
    status[9] = (*gpio2_dr >> 16) & 0x1;    //DEC_WRITE

#endif  // USE_GPIO_MEMMAP

	return 0;
}

//-----------------------------------------------------------------------------------------------
/* libgpiod */
#ifdef USE_LIBGPIOD
void *threadDecDataReady(void *param)
{
    unsigned int gpio;
    struct gpiod_chip *input_chip;
    struct gpiod_line *input_line;
    unsigned int input_line_num;

    input_chip  = gpiod_chip_open_by_name("gpiochip0");
    input_line  = gpiod_chip_get_line(input_chip, gpio);

    gpiod_line_request_both_edges_events(input_line, CONSUMER);


    struct timespec ts = { 1, 0 }; // 1 sec
    struct gpiod_line_event event;
    int ret = 0;

    while(g_run)
    {

        ret = gpiod_line_event_wait(input_line, &ts);
        if (ret < 0) {
            perror("Wait event notification failed\n");
            quit = true;

        } else if (ret == 0) {
            continue;
        }

        ret = gpiod_line_event_read(input_line, &event);
        if (ret < 0) {
            perror("Read last event notification failed\n");
            continue;
        }

        switch(event.event_type) {
            case GPIOD_LINE_EVENT_RISING_EDGE:
                emit releaseKeyEvent(m_gpio);
                break;

            case GPIOD_LINE_EVENT_FALLING_EDGE:
                emit pressKeyEvent(m_gpio);
                break;
        }
    }

    gpiod_line_release(input_line);
    gpiod_chip_close(input_chip);

}
#endif  // USE_LIBGPIOD


