#include "hw/arm/s32k3x8_mpu.h"

#define MPU_REGIONS_MAX 8

/* Forward declarations */
static void s32k3x8_mpu_reset(DeviceState *dev);

static const MemoryRegionOps mpu_ops = {
    .read        = s32k3x8_mpu_read,
    .write       = s32k3x8_mpu_write,
    .endianness  = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4,
        .max_access_size = 4,
    },
};

uint64_t s32k3x8_mpu_read(void *opaque, hwaddr addr, unsigned size)
{
    S32K3X8MpuState *s = S32K3X8_MPU(opaque);
    
    switch (addr) {
    case OFF_TYPE:
        /* 8 regions supported, separate instruction and data regions */
        return (MPU_REGIONS_MAX << 8) | 0x1;
        
    case OFF_CTRL:
        return s->mpu_ctrl;
        
    case OFF_RNR:
        return s->mpu_rnr;
        
    case OFF_RBAR:
        if (s->mpu_rnr >= MPU_REGIONS_MAX) {
            return 0;
        }
        return s->regions[s->mpu_rnr].base_addr;
        
    case OFF_RASR:
        if (s->mpu_rnr >= MPU_REGIONS_MAX) {
            return 0;
        }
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
        /* Solo i bit 0, 1, 2 sono scrivibili (EN, HFNMIENA, PRIVDEFENA) */
        s->mpu_ctrl = val & 0x7;
        break;
        
    case OFF_RNR:
        /* Solo i bit 0-2 sono validi per 8 regioni */
        s->mpu_rnr = val & 0x7;
        break;
        
    case OFF_RBAR:
        if (s->mpu_rnr >= MPU_REGIONS_MAX) {
            return;
        }
        /* Base address deve essere allineato a 32 byte (bit 4-0 = 0) */
        s->regions[s->mpu_rnr].base_addr = val & 0xFFFFFFE0;
        break;
        
    case OFF_RASR:
        if (s->mpu_rnr >= MPU_REGIONS_MAX) {
            return;
        }
        s->regions[s->mpu_rnr].attr_size = val;
        s->regions[s->mpu_rnr].enabled = (val & 0x1) != 0;
        break;
        
    default:
        break;
    }
}

static void s32k3x8_mpu_reset(DeviceState *dev)
{
    S32K3X8MpuState *s = S32K3X8_MPU(dev);
    
    /* Reset ai valori di default */
    s->mpu_ctrl = 0;
    s->mpu_rnr  = 0;
    
    /* Reset di tutte le regioni */
    for (int i = 0; i < MPU_REGIONS_MAX; i++) {
        s->regions[i].base_addr = 0;
        s->regions[i].attr_size = 0;
        s->regions[i].enabled   = false;
    }
}

void s32k3x8_mpu_realize(DeviceState *dev, Error **errp)
{
    S32K3X8MpuState *s = S32K3X8_MPU(dev);
    
    /* Inizializza lo stato */
    s32k3x8_mpu_reset(dev);
    
    /* Registra la regione MMIO */
    memory_region_init_io(&s->regs, OBJECT(s), &mpu_ops, s,
                          "s32k3x8_mpu", S32K3X8_MPU_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(s), &s->regs);
}

void s32k3x8_mpu_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    
    dc->realize = s32k3x8_mpu_realize;
    dc->desc    = "S32K3X8 Cortex-M7 Memory Protection Unit";
    dc->user_creatable = false;
    
    /* In QEMU moderno, il reset è gestito tramite ResettableClass */
    /* Rimuovi dc->reset = s32k3x8_mpu_reset; */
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