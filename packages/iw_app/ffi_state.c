#include <stdatomic.h>
#include <stdint.h>

static _Atomic uint64_t g_iw_shield_handle = 0;

uint64_t iw_ffi_get_handle(void) {
    return atomic_load_explicit(&g_iw_shield_handle, memory_order_acquire);
}

void iw_ffi_set_handle(uint64_t handle) {
    atomic_store_explicit(&g_iw_shield_handle, handle, memory_order_release);
}

uint64_t iw_ffi_swap_handle(uint64_t handle) {
    return atomic_exchange_explicit(&g_iw_shield_handle, handle, memory_order_acq_rel);
}
