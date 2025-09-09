#ifndef HW_ARM_S32K3X8_MPU_H
#define HW_ARM_S32K3X8_MPU_H

#include "hw/sysbus.h"
#include "qom/object.h"
#include "hw/arm/armv7m.h"                
#include "exec/memory.h"        

// MPU registers base and size
#define S32K3X8_MPU_BASE    0xE000ED90
#define S32K3X8_MPU_SIZE    0x20

// Offsets of registers from the MPU base address
// MPU_TYPE: number of supported regions, MPU present flag
#define OFF_TYPE   0x00 
// MPU_CTRL: enable, default memory map, privileged access
#define OFF_CTRL   0x04  
// MPU_RNR: region number register (selects active region)
#define OFF_RNR    0x08  
// MPU_RBAR: base address of selected region
#define OFF_RBAR   0x0C  
// MPU_RASR: size, access permissions, enable bit
#define OFF_RASR   0x10  

// Maximum number of MPU regions supported
#define MPU_REGIONS_MAX 8

// QEMU object type name for this MPU
#define TYPE_S32K3X8_MPU  "s32k3x8_mpu"

// Declare QOM type and casting helpers
OBJECT_DECLARE_TYPE(S32K3X8MpuState, s32k3x8_mpu, S32K3X8_MPU)

// Structure representing the state of the emulated MPU device
typedef struct S32K3X8MpuState {
    // Parent QEMU SysBusDevice
    SysBusDevice parent_obj;
    // MMIO region representing MPU registers
    MemoryRegion regs;

    // MPU registers
    uint32_t mpu_ctrl;    // Control register (enable flags)
    uint32_t mpu_rnr;     // Current region index

    // Configuration for each MPU region
    struct {
        // Base address of the region
        uint32_t base_addr;
        // Attributes (access permissions, size, enable)
        uint32_t attr_size;
        // Whether the region is active
        bool enabled;
    } regions[8];
} S32K3X8MpuState;

// Function prototypes
uint64_t s32k3x8_mpu_read(void *opaque, hwaddr addr, unsigned size);
void s32k3x8_mpu_write(void *opaque, hwaddr addr, uint64_t val, unsigned size);
void s32k3x8_mpu_realize(DeviceState *dev, Error **errp);
void s32k3x8_mpu_class_init(ObjectClass *klass, void *data);
void s32k3x8_mpu_reset(DeviceState *dev);

#endif /* HW_ARM_S32K3X8_MPU_H */