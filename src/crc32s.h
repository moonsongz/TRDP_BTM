#ifndef CRC32S_H
#define CRC32S_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h> // bool
#include <linux/input.h>
#include <stdint.h>
#include "btm_type.h"
#include "trace_log.h"

void init_crc_table(void);
bool verify_crc32(const uint8_t *data, uint32_t length_with_crc);
unsigned int set_crc32_init_value(unsigned int start);
uint32_t eim_crc(BTM_SD* sd);
unsigned int update_crc(unsigned int crc_accum, unsigned char *data_blk_ptr,unsigned int data_blk_size);
uint32_t Cal_CRC32(const uint8_t *data, size_t length);
#endif