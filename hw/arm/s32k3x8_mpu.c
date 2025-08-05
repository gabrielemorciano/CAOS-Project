#include "hw/arm/s32k3x8_mpu.h"
#include "hw/arm/armv7m.h"      // per ARMv7MState e generazione eccezione
#include "hw/irq.h"             // per qdev_set_irq
#include "exec/memory.h"        // per cpu_abort
#include "qemu/log.h"


static const MemoryRegionOps mpu_ops = {
    .read        = s32k3x8_mpu_read,
    .write       = s32k3x8_mpu_write,
    .endianness  = DEVICE_LITTLE_ENDIAN,
    .valid = {  // Only allow 32-bit aligned accesses
        .min_access_size = 4,
        .max_access_size = 4,
    },
};

static bool mpu_check_access(S32K3X8MpuState *s, hwaddr addr, bool is_write)
{
    // scorri tutte le regioni abilitate ed effettua il controllo più restrittivo
    for (int i = 0; i < MPU_REGIONS_MAX; i++) {
        if (!s->regions[i].enabled) {
            continue;
        }
        uint32_t base = s->regions[i].base_addr;
        // estrai size in potenza di 2: SIZE field bits [5:1] per ARMv7-M
        unsigned size_field = (s->regions[i].attr_size >> 1) & 0x1F;
        uint32_t region_size = 1u << (size_field + 1);
        if (addr >= base && addr < base + region_size) {
            // estrai AP bits [26:24]
            uint32_t ap = (s->regions[i].attr_size >> 24) & 0x7;
            // AP == 0b000 oppure 0b101/110 non consentono accessi dati
            bool allow = false;
            switch (ap) {
            case 0b011:  // full access
            case 0b010:  // write-OK, read-OK
                allow = true;
                break;
            // aggiungi altri casi se serve
            default:
                allow = false;
            }
            return allow;
        }
    }
    // se non ricade in nessuna regione, rispetta la default map:
    return (s->mpu_ctrl & 0x1) ? false : true;
}


uint64_t s32k3x8_mpu_read(void *opaque, hwaddr addr, unsigned size)
{
    S32K3X8MpuState *s = S32K3X8_MPU(opaque);

    if (!mpu_check_access(s, addr, false)) {
        cpu_abort(CPU(s), "MPU: read violation at address 0x%" HWADDR_PRIx "\n", addr);
    }

    switch (addr) {
    case OFF_TYPE:  return (MPU_REGIONS_MAX << 8) | 0x1;
    case OFF_CTRL:  return s->mpu_ctrl;
    case OFF_RNR:   return s->mpu_rnr;
    case OFF_RBAR:  return s->mpu_rnr < MPU_REGIONS_MAX ? s->regions[s->mpu_rnr].base_addr : 0;
    case OFF_RASR:  return s->mpu_rnr < MPU_REGIONS_MAX ? s->regions[s->mpu_rnr].attr_size : 0;
    default:        return 0;
    }
}


void s32k3x8_mpu_write(void *opaque, hwaddr addr, uint64_t val, unsigned size)
{
    S32K3X8MpuState *s = S32K3X8_MPU(opaque);

    if (!mpu_check_access(s, addr, true)) {
        cpu_abort(CPU(s), "MPU: write violation at address 0x%" HWADDR_PRIx "\n", addr);
    }

    switch (addr) {
    case OFF_CTRL:
        s->mpu_ctrl = val & 0x7;
        break;
    case OFF_RNR:
        s->mpu_rnr = val & 0x7;
        break;
    case OFF_RBAR:
        if (s->mpu_rnr < MPU_REGIONS_MAX)
            s->regions[s->mpu_rnr].base_addr = val & 0xFFFFFFE0;
        break;
    case OFF_RASR:
        if (s->mpu_rnr < MPU_REGIONS_MAX) {
            s->regions[s->mpu_rnr].attr_size = val;
            s->regions[s->mpu_rnr].enabled = (val & 0x1) != 0;
        }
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