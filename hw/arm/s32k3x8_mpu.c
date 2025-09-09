#include "qemu/osdep.h"
#include "hw/arm/s32k3x8_mpu.h"

// Define the MMIO access operations for the MPU device
static const MemoryRegionOps mpu_ops = {
    .read        = s32k3x8_mpu_read,
    .write       = s32k3x8_mpu_write,
    .endianness  = DEVICE_LITTLE_ENDIAN,
    .valid = {  // Only allow aligned 32-bit accesses
        .min_access_size = 4,
        .max_access_size = 4,
    },
};

// Internal helper: checks if a memory access is allowed by the MPU configuration
static bool mpu_check_access(S32K3X8MpuState *s, hwaddr addr, bool is_write)
{
    // Loop through all enabled MPU regions and find the most restrictive match
    for (int i = 0; i < MPU_REGIONS_MAX; i++) {
        if (!s->regions[i].enabled) {
            continue;
        }
        uint32_t base = s->regions[i].base_addr;

        // Extract region size from SIZE field (bits [5:1] in ARMv7-M)
        unsigned size_field = (s->regions[i].attr_size >> 1) & 0x1F;
        uint32_t region_size = 1u << (size_field + 1);

        // Check if the address falls within this region
        if (addr >= base && addr < base + region_size) {
            // Extract access permission (AP) bits [26:24]
            uint32_t ap = (s->regions[i].attr_size >> 24) & 0x7;
            
            bool allow = false;
            switch (ap) {
            case 0b011:  // Full access
            case 0b010:  // Read/write access
                allow = true;
                break;
            default:
                allow = false;
            }
            return allow;
        }
    }
    // If address doesn't match any region, apply default memory map rules
    // If MPU enabled (bit 0 in mpu_ctrl), disallow; otherwise allow
    return (s->mpu_ctrl & 0x1) ? false : true;
}

// Read from MPU registers
uint64_t s32k3x8_mpu_read(void *opaque, hwaddr addr, unsigned size)
{
    S32K3X8MpuState *s = S32K3X8_MPU(opaque);

    // Check read permissions
    if (!mpu_check_access(s, addr, false)) {
        cpu_abort(CPU(s), "MPU: read violation at address 0x%" HWADDR_PRIx "\n", addr);
    }

    // Return register values based on offset
    switch (addr) {
    case OFF_TYPE:  return (MPU_REGIONS_MAX << 8) | 0x1;
    case OFF_CTRL:  return s->mpu_ctrl;
    case OFF_RNR:   return s->mpu_rnr;
    case OFF_RBAR:  return s->mpu_rnr < MPU_REGIONS_MAX ? s->regions[s->mpu_rnr].base_addr : 0;
    case OFF_RASR:  return s->mpu_rnr < MPU_REGIONS_MAX ? s->regions[s->mpu_rnr].attr_size : 0;
    default:        return 0;
    }
}


// Write to MPU registers
void s32k3x8_mpu_write(void *opaque, hwaddr addr, uint64_t val, unsigned size)
{
    S32K3X8MpuState *s = S32K3X8_MPU(opaque);

    // Check write permissions
    if (!mpu_check_access(s, addr, true)) {
        cpu_abort(CPU(s), "MPU: write violation at address 0x%" HWADDR_PRIx "\n", addr);
    }

    // Store values into the appropriate registers
    switch (addr) {
    case OFF_CTRL:
        // Only lowest 3 bits are valid
        s->mpu_ctrl = val & 0x7;
        break;
    case OFF_RNR:
        // Region number range: 0-7
        s->mpu_rnr = val & 0x7;
        break;
    case OFF_RBAR:
        if (s->mpu_rnr < MPU_REGIONS_MAX)
            // Base address alignment
            s->regions[s->mpu_rnr].base_addr = val & 0xFFFFFFE0;
        break;
    case OFF_RASR:
        if (s->mpu_rnr < MPU_REGIONS_MAX) {
            s->regions[s->mpu_rnr].attr_size = val;
            // Enable bit
            s->regions[s->mpu_rnr].enabled = (val & 0x1) != 0;
        }
        break;
    default:
        break;
    }
}

// Reset MPU state to default values
void s32k3x8_mpu_reset(DeviceState *dev)
{
    S32K3X8MpuState *s = S32K3X8_MPU(dev);
    
    // Clear control and region index registers
    s->mpu_ctrl = 0;
    s->mpu_rnr  = 0;
    
    // Disable and clear all regions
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
    
    // Reset the device to default state
    s32k3x8_mpu_reset(dev);
    
    // Create and register the MMIO region for the MPU
    memory_region_init_io(&s->regs, OBJECT(s), &mpu_ops, s,
                          "s32k3x8_mpu", S32K3X8_MPU_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(s), &s->regs);
}

// Initialize the MPU device class in QEMU
void s32k3x8_mpu_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    
    dc->realize = s32k3x8_mpu_realize;
    dc->desc    = "S32K3X8 Cortex-M7 Memory Protection Unit";

    // Not user-creatable via command-line or QMP
    // It is meant to be instantiated internally by the system
    dc->user_creatable = false;
    
}

// QEMU type information for MPU
static const TypeInfo mpu_info = {
    .name          = TYPE_S32K3X8_MPU,
    .parent        = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(S32K3X8MpuState),
    .class_init    = s32k3x8_mpu_class_init,
};

// Register the MPU type with QEMU
static void mpu_register_types(void)
{
    type_register_static(&mpu_info);
}

type_init(mpu_register_types);