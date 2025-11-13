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

#ifndef __GPIO_HANDLER_H__
#define __GPIO_HANDLER_H__

#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/mman.h>

#include "trace_log.h"


#define GPIO_OUTPUT     0
#define GPIO_INPUT      1
#define GPIO_HIGH       1
#define GPIO_LOW        0



#define GPIO_NONE       "none"
#define GPIO_FALLING    "falling"
#define GPIO_RISING     "rising"
#define GPIO_BOTH       "both"

#define SYSFS_GPIO_DIR  "/sys/class/gpio"

#define MAX_BUF 64


int _gpio_export(unsigned int gpio);
int _gpio_unexport(unsigned int gpio);
int _gpio_get_dir(unsigned int gpio, unsigned int *dir);
int _gpio_set_dir(unsigned int gpio, unsigned int dir, unsigned int val);
int _gpio_get_val(unsigned int gpio);
int _gpio_set_val(unsigned int gpio, unsigned int val);

int _gpio_open(unsigned int gpio);
int _gpio_close(int fd);
int _gpio_read(int fd);
int _gpio_write(int fd, int val);

#if 0
int _gpio_set_edge(unsigned int gpio, const char *edge);
#endif


#endif // __GPIO_HANDLER_H__