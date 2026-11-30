#include "problem.h"

int vm_run(const int32_t *code, size_t len, size_t max_steps,
           int32_t *out, size_t out_cap, size_t *out_len)
{
    /* your code here */
    (void)code; (void)len; (void)max_steps; (void)out; (void)out_cap;
    *out_len = 0;
    return VM_OK;
}
