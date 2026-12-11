#ifndef DWT_H_
#define DWT_H_

#include "main.h"

static inline void cycle_counter_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0u;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static inline void cycle_counter_reset(void)
{
    DWT->CYCCNT = 0u;
}

static inline void cycle_counter_enable(void)
{
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static inline void cycle_counter_disable(void)
{
    DWT->CTRL &= ~DWT_CTRL_CYCCNTENA_Msk;
}

static inline uint32_t cycle_counter_get(void)
{
    return DWT->CYCCNT;
}

static inline uint32_t cycle_counter_get_time_us(void)
{
    uint32_t cycles_per_us = SystemCoreClock / 1000000u;
    return cycles_per_us == 0u ? 0u : DWT->CYCCNT / cycles_per_us;
}

#endif
