#ifndef __CLOCK_ARCH_H__
#define __CLOCK_ARCH_H__
#include <stdint.h>
typedef uint32_t clock_time_t;
#define CLOCK_CONF_SECOND 1000
clock_time_t clock_time(void);
#endif
