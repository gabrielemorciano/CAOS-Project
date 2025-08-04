#ifndef HW_ARM_S32K3X8_MPU_H
#define HW_ARM_S32K3X8_MPU_H

#include "qemu/osdep.h"
#include "hw/sysbus.h"
#include "qom/object.h"

// MPU registers base and size
#define S32K3X8_MPU_BASE    0xE000ED90
#define S32K3X8_MPU_SIZE    0x20

// Register offsets from base 
#define OFF_TYPE   0x00  // MPU_TYPE
#define OFF_CTRL   0x04  // MPU_CTRL
#define OFF_RNR    0x08  // MPU_RNR 
#define OFF_RBAR   0x0C  // MPU_RBAR
#define OFF_RASR   0x10  // MPU_RASR 

#define MPU_REGIONS_MAX 8
#define TYPE_S32K3X8_MPU  "s32k3x8_mpu"
OBJECT_DECLARE_TYPE(S32K3X8MpuState, s32k3x8_mpu, S32K3X8_MPU)

// State for the emulated MPU device
typedef struct S32K3X8MpuState {
    SysBusDevice parent_obj;
    MemoryRegion regs;

    // MPU registers
    uint32_t mpu_ctrl;    // EN, HFNMIENA, PRIVDEFENA
    uint32_t mpu_rnr;     // current region index

    // Region descriptors
    struct {
        uint32_t base_addr;
        uint32_t attr_size;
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