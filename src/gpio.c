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


#include "gpio.h"

int _gpio_export(unsigned int gpio)
{
    int fd;
    int len;    
    int ret = 0;
    char buf[MAX_BUF];

    fd = open(SYSFS_GPIO_DIR "/export", O_WRONLY);
    if (fd < 0)
    {
        fprintf(stderr, "Can't export GPIO %d pin: %s\n", (int)gpio, strerror(errno));
        return fd;
    }
    len = snprintf(buf, sizeof(buf), "%d", (int)gpio);
    ret = write(fd, buf, len);
    close(fd);
    return ret;
}

int _gpio_unexport(unsigned int gpio)
{
    int fd;
    int len;    
    int ret = 0;
    char buf[MAX_BUF];

    fd = open(SYSFS_GPIO_DIR "/unexport", O_WRONLY);
    if (fd < 0)
    {
        fprintf(stderr, "Can't unexport GPIO %d pin: %s\n", (int)gpio, strerror(errno));
        return fd;
    }
    len = snprintf(buf, sizeof(buf), "%d", (int)gpio);
    ret = write(fd, buf, len);
    close(fd);
    return ret;
}

int _gpio_get_dir(unsigned int gpio, unsigned int *dir)
{
    int fd;
    char buf[MAX_BUF];
    int ret = 0;

    snprintf(buf, sizeof(buf), SYSFS_GPIO_DIR "/gpio%d/direction", (int)gpio);
    fd = open(buf, O_RDONLY);
    if (fd < 0)
    {
        fprintf(stderr, "Can't get GPIO %d pin direction: %s\n", (int)gpio, strerror(errno));
        return fd;
    }
    ret = read(fd, &buf, MAX_BUF);
    close(fd);
    
    if (strcasecmp(buf, "in") == 0)
        *dir = GPIO_INPUT;
    else
        *dir = GPIO_OUTPUT;

    return ret;
}

int _gpio_set_dir(unsigned int gpio, unsigned int dir, unsigned int val)
{
    int fd;
    char buf[MAX_BUF];
    int ret = 0;

    snprintf(buf, sizeof(buf), SYSFS_GPIO_DIR "/gpio%d/direction", (int)gpio);
    fd = open(buf, O_WRONLY);
    if (fd < 0)
    {
        fprintf(stderr, "Can't set GPIO %d pin direction: %s\n", (int)gpio, strerror(errno));
        return fd;
    }

    if (dir == GPIO_OUTPUT)
    {
        if (val == GPIO_HIGH)
            ret = write(fd, "high", 5);
        else
            ret = write(fd, "out", 4);
    }
    else
    {
        ret = write(fd, "in", 3);
    }
    close(fd);

    return ret;
}

int _gpio_get_val(unsigned int gpio)
{
    int fd;
    char buf[MAX_BUF];
    int val;
    int ret = 0;

    snprintf(buf, sizeof(buf), SYSFS_GPIO_DIR "/gpio%d/value", (int)gpio);
    fd = open(buf, O_RDONLY);
    if (fd < 0)
    {
        fprintf(stderr, "Can't get GPIO %d pin value: %s\n", (int)gpio, strerror(errno));
        return fd;
    }
    ret = read(fd, buf, 1);
    close(fd);

    if(ret < 0)
    {
        fprintf(stderr, "Can't read GPIO %d pin value: %s\n", (int)gpio, strerror(errno));
        return ret;
    }

    if (buf[0] != '0')
        val = GPIO_HIGH;
    else
        val = GPIO_LOW;
    return val;
}

int _gpio_set_val(unsigned int gpio, unsigned int val)
{
    int fd;
    int ret = 0;
    char buf[MAX_BUF];
    snprintf(buf, sizeof(buf), SYSFS_GPIO_DIR "/gpio%d/value", (int)gpio);
    fd = open(buf, O_WRONLY);
    if (fd < 0)
    {
        fprintf(stderr, "Can't set GPIO %d pin value: %s\n", (int)gpio, strerror(errno));
        return fd;
    }
    if (val == GPIO_HIGH)
        ret = write(fd, "1", 2);
    else
        ret = write(fd, "0", 2);
    close(fd);

    return ret;
}

#if 0
int _gpio_set_edge(unsigned int gpio, const char *edge)
{
    int fd;
    int ret = 0;
    char buf[MAX_BUF];
    snprintf(buf, sizeof(buf), SYSFS_GPIO_DIR "/gpio%d/edge", (int)gpio);
    fd = open(buf, O_WRONLY);
    if (fd < 0)
    {
        fprintf(stderr, "Can't set GPIO %d pin edge: %s\n", (int)gpio, strerror(errno));
        return fd;
    }

    //buff overflow check
    strncpy(buf, edge, strlen(edge));    
    buf[sizeof(buf) - 1] = '\0';
    ret = write(fd, buf, strlen(buf));
    close(fd);
    return ret;
}
#endif

int _gpio_open(unsigned int gpio)
{
    int fd;
    char buf[MAX_BUF];
    snprintf(buf, sizeof(buf), SYSFS_GPIO_DIR "/gpio%d/value", (int)gpio);
    fd = open(buf, O_RDWR | O_NONBLOCK);
    if (fd < 0)
        fprintf(stderr, "Can't open GPIO %d pin: %s\n", (int)gpio, strerror(errno));
    return fd;
}

int _gpio_close(int fd)
{
    return close(fd);
}

int _gpio_read(int fd)
{
    int ret = 0;
    char ch;
    
    lseek(fd, 0, SEEK_SET);
    ret = read(fd, &ch, 1);
    if (ret < 0)
    {
        fprintf(stderr, "Can't read %x %s\n", fd, strerror(errno));
        return ret;
    }
    if (ch != '0')        
        return GPIO_HIGH;
    else        
        return GPIO_LOW;

}

int _gpio_write(int fd, int val)
{
    int ret = 0;

    lseek(fd, 0, SEEK_SET);
    if (val == GPIO_HIGH)
        ret = write(fd, "1", 2);
    else
        ret = write(fd, "0", 2);

    return ret;
}

#if 0
int module_test(int argc, char *argv[])
{
    unsigned int gpio;
    unsigned int val;
    char *end_ptr;
    if (argc < 3)
        exit(1);
    if (strcmp(argv[1], "r") == 0)
    {
        gpio = strtoul(argv[2], &end_ptr, 0);
        gpio_export(gpio);
        //gpio_set_input(gpio);
        gpio_set_dir(gpio, GPIO_INPUT, 0);
        gpio_get_val(gpio, &val);
        gpio_unexport(gpio);
        fprintf(stderr, "gpio%d = %d\n", gpio, val);
    }
    else if (strcmp(argv[1], "w") == 0)
    {
        if (argc < 4)
            exit(1);
        gpio = strtoul(argv[2], &end_ptr, 0);
        val = strtoul(argv[3], &end_ptr, 0);
        gpio_export(gpio);
        //gpio_set_output(gpio, val);
        gpio_set_dir(gpio, GPIO_OUTPUT, val);

        gpio_unexport(gpio);
    }
    else if (strcmp(argv[1], "i") == 0)
    {
        int fd;
        struct pollfd fdset[2];
        int ret;
        if (argc < 4)
            exit(1);
        gpio = strtoul(argv[2], &end_ptr, 0);
        gpio_export(gpio);
        //         gpio_set_input(gpio);
        gpio_set_dir(gpio, GPIO_INPUT, 0);

        gpio_set_edge(gpio, argv[3]); // "none", "falling", "rising", "both"
        fd = gpio_open(gpio);
        gpio_read(gpio, &val);
        while (1)
        {
            memset(fdset, 0, sizeof(fdset));
            fdset[0].fd = STDIN_FILENO;
            fdset[0].events = POLLIN;
            fdset[1].fd = fd;
            fdset[1].events = POLLPRI;
            ret = poll(fdset, 2, 3 * 1000);
            if (ret < 0)
            {
                perror("poll");
                break;
            }
            fprintf(stderr, ".");
            if (fdset[1].revents & POLLPRI)
            {
                fprintf(stderr, "\nGPIO %d interrupt occurred!\n", gpio);
                gpio_read(fdset[1].fd, &val);
            }
            if (fdset[0].revents & POLLIN)
                break;
            fflush(stdout);
        }
        gpio_close(fd);
        gpio_unexport(gpio);
    }
    else
    {
        exit(1);
    }
    return 0;
}
#endif
