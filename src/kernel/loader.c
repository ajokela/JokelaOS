#include "loader.h"
#include "pmm.h"
#include "paging.h"
#include "proc.h"
#include "mem.h"

int prog_load(const uint8_t *bin, uint32_t size) {
    if (!bin || size == 0)
        return -1;

    uint32_t npages = (size + PAGE_SIZE - 1) / PAGE_SIZE;

    /* Allocate and copy page by page (frames may not be contiguous) */
    uint32_t code_base = 0;
    for (uint32_t i = 0; i < npages; i++) {
        uint32_t frame = pmm_alloc_frame();
        if (!frame)
            return -1;
        paging_map_page(frame, frame, PG_WRITE | PG_USER);

        if (i == 0)
            code_base = frame;

        /* Copy this page's worth of data */
        uint32_t offset = i * PAGE_SIZE;
        uint32_t chunk  = size - offset;
        if (chunk > PAGE_SIZE)
            chunk = PAGE_SIZE;
        memcpy((void *)frame, bin + offset, chunk);
    }

    /* Allocate user stack (one page, grows down) */
    uint32_t stack_frame = pmm_alloc_frame();
    if (!stack_frame)
        return -1;
    paging_map_page(stack_frame, stack_frame, PG_WRITE | PG_USER);

    return proc_create(code_base, stack_frame + PAGE_SIZE);
}
