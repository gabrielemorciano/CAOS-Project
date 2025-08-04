#include "hw/arm/s32k3x8_mpu.h"

static const MemoryRegionOps mpu_ops = {
    .read        = s32k3x8_mpu_read,
    .write       = s32k3x8_mpu_write,
    .endianness  = DEVICE_LITTLE_ENDIAN,
    .valid = {  // Only allow 32-bit aligned accesses
        .min_access_size = 4,
        .max_access_size = 4,
    },
};

uint64_t s32k3x8_mpu_read(void *opaque, hwaddr addr, unsigned size)
{
    S32K3X8MpuState *s = S32K3X8_MPU(opaque);
    
    switch (addr) {
    case OFF_TYPE:
        // 8 regions supported, separate instruction and data regions
        return (MPU_REGIONS_MAX << 8) | 0x1;
        
    case OFF_CTRL:
        return s->mpu_ctrl;
        
    case OFF_RNR:
        return s->mpu_rnr;
        
    case OFF_RBAR:
        // If the region number is out of bounds, return 0
        if (s->mpu_rnr >= MPU_REGIONS_MAX) {
            return 0;
        }
        // Return the base address of the currently selected region
        return s->regions[s->mpu_rnr].base_addr;
        
    case OFF_RASR:
        // If the region number is invalid, return 0
        if (s->mpu_rnr >= MPU_REGIONS_MAX) {
            return 0;
        }
        // Return the attribute and size configuration of the selected region
        return s->regions[s->mpu_rnr].attr_size;
        
    default:
        return 0;
    }
}

void s32k3x8_mpu_write(void *opaque, hwaddr addr,
                       uint64_t val, unsigned size)
{
    S32K3X8MpuState *s = S32K3X8_MPU(opaque);
    
    switch (addr) {
    case OFF_CTRL:
        // Only bits [2:0] are writable (EN, HFNMIENA, PRIVDEFENA)
        s->mpu_ctrl = val & 0x7;
        break;
        
    case OFF_RNR:
        // Write to the MPU_RNR (Region Number Register)
        s->mpu_rnr = val & 0x7;
        break;
        
    case OFF_RBAR:
        // Only valid if the currently selected region is in range
        if (s->mpu_rnr >= MPU_REGIONS_MAX) {
            return;
        }
        // Base address must be aligned to 32 bytes (lower 5 bits = 0)
        s->regions[s->mpu_rnr].base_addr = val & 0xFFFFFFE0;
        break;
        
    case OFF_RASR:
        // Only valid if the selected region index is valid
        if (s->mpu_rnr >= MPU_REGIONS_MAX) {
            return;
        }
        // Store full register value (attributes and size)
        s->regions[s->mpu_rnr].attr_size = val;

        // Extract enable bit (bit 0)
        s->regions[s->mpu_rnr].enabled = (val & 0x1) != 0;
        break;
        
    default:
        break;
    }
}

void s32k3x8_mpu_reset(DeviceState *dev)
{
    S32K3X8MpuState *s = S32K3X8_MPU(dev);
    
    // Clear control and region index registers
    s->mpu_ctrl = 0;
    s->mpu_rnr  = 0;
    
    // Reset all region entries
    for (int i = 0; i < MPU_REGIONS_MAX; i++) {
        s->regions[i].base_addr = 0;
        s->regions[i].attr_size = 0;
        s->regions[i].enabled   = false;
    }
}

// Called when the device is realized (instantiated in QEMU)
void s32k3x8_mpu_realize(DeviceState *dev, Error **errp)
{
    S32K3X8MpuState *s = S32K3X8_MPU(dev);
    
    // Initialize MPU state by performing a reset
    s32k3x8_mpu_reset(dev);
    
    // Register the MMIO region for this device
    memory_region_init_io(&s->regs, OBJECT(s), &mpu_ops, s,
                          "s32k3x8_mpu", S32K3X8_MPU_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(s), &s->regs);
}

// Initialize the class for the MPU device
void s32k3x8_mpu_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    
    dc->realize = s32k3x8_mpu_realize;
    dc->desc    = "S32K3X8 Cortex-M7 Memory Protection Unit";

    // Not user-creatable via command-line or QMP
    // It is meant to be instantiated internally by the system
    dc->user_creatable = false;
    
}

static const TypeInfo mpu_info = {
    .name          = TYPE_S32K3X8_MPU,
    .parent        = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(S32K3X8MpuState),
    .class_init    = s32k3x8_mpu_class_init,
};

static void mpu_register_types(void)
{
    type_register_static(&mpu_info);
}

type_init(mpu_register_types);