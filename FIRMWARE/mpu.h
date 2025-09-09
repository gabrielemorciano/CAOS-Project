#ifndef MPU_H
#define MPU_H

#include <stdint.h>

// MPU register addresses
// MPU Type register (number of regions, etc.)
#define MPU_TYPE    (*((volatile uint32_t*)0xE000ED90))
// MPU Control register (enable, default map, NMI settings)
#define MPU_CTRL    (*((volatile uint32_t*)0xE000ED94))
// MPU Region Number register (selects which region to configure)
#define MPU_RNR     (*((volatile uint32_t*)0xE000ED98))
// MPU Region Base Address register
#define MPU_RBAR    (*((volatile uint32_t*)0xE000ED9C))
// MPU Region Attribute and Size register
#define MPU_RASR    (*((volatile uint32_t*)0xE000EDA0))

// System Control Block registers
#define SCB_SHCSR   (*((volatile uint32_t*)0xE000ED24))

void mpu_init(void);

#endif