#ifndef __MEM_MAP_H__
#define __MEM_MAP_H__
#pragma once
#include <stddef.h>
#include <stdint.h>

typedef struct {
    void   *user_ptr;   // 요청 paddr 기준 실사용 포인터 (오프셋 적용)
    void   *base_ptr;   // 페이지 정렬된 mmap 시작 주소
    size_t  map_len;    // mmap된 전체 길이(페이지 정렬 반영)
} MemMapping;

// paddr: 시작 물리주소(워드 정렬 권장), count: 32-bit word 개수
// 성공 0, 실패 -1 (errno 설정)
int mem_init(unsigned long paddr, uint32_t count, MemMapping *m);

// mem_init()로 만든 매핑 해제. 성공 0, 실패 -1.
int mem_unmap(MemMapping *m);
#endif
