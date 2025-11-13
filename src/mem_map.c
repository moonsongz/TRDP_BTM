#define _GNU_SOURCE
#include "mem_map.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

static inline unsigned long align_down_ul(unsigned long v, unsigned long a)
{ return v & ~(a - 1UL); }

static inline size_t align_up_sz(size_t v, size_t a)
{ return (v + a - 1) & ~(a - 1); }


int mem_init(unsigned long paddr, uint32_t count, MemMapping *m)
{
    if (!m || count == 0) { errno = EINVAL; return -1; }
    m->user_ptr = m->base_ptr = NULL; m->map_len = 0;

    if (count > (SIZE_MAX / 4)) { errno = EOVERFLOW; return -1; }
    size_t bytes = (size_t)count * 4u;

    paddr &= ~(unsigned long)3;

    long page_size_l = sysconf(_SC_PAGESIZE);
    if (page_size_l <= 0) page_size_l = 4096;
    unsigned long page_size = (unsigned long)page_size_l;
 //   unsigned long page_mask = page_size - 1UL;

    unsigned long aligned_paddr = align_down_ul(paddr, page_size);
    size_t head_off = (size_t)(paddr - aligned_paddr);

    if (head_off > SIZE_MAX - bytes) { errno = EOVERFLOW; return -1; }
    size_t need = head_off + bytes;
    size_t map_len = align_up_sz(need, (size_t)page_size);

    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd < 0) {
        fprintf(stderr, "mem_init: open(/dev/mem) failed: %s\n", strerror(errno));
        return -1;
    }

    void *base = mmap(NULL, map_len, PROT_READ | PROT_WRITE,
                      MAP_SHARED, fd, (off_t)aligned_paddr);

    int saved = errno;
    close(fd);
    errno = saved;

    if (base == MAP_FAILED) {
        fprintf(stderr, "mem_init: mmap(phys=0x%lx,len=%zu) failed: %s\n",
                aligned_paddr, map_len, strerror(errno));
        return -1;
    }

    m->base_ptr = base;
    m->map_len  = map_len;
    m->user_ptr = (void *)((unsigned char *)base + head_off);
    return 0;
}

int mem_unmap(MemMapping *m)
{
    if (!m) { errno = EINVAL; return -1; }
    if (!m->base_ptr || m->map_len == 0) return 0;

    if (munmap(m->base_ptr, m->map_len) != 0) {
        fprintf(stderr, "mem_unmap: munmap failed: %s\n", strerror(errno));
        return -1;
    }
    m->base_ptr = NULL;
    m->user_ptr = NULL;
    m->map_len  = 0;
    return 0;
}
