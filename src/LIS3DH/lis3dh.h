// lis2dh12.h
#ifndef LIS2DH12_H
#define LIS2DH12_H

// =====================
// LIS3DH Register Map
// =====================
#define LIS3DH_REG_WHO_AM_I 0x0F
#define LIS3DH_REG_OUT_ADC3_H 0x0D
#define LIS3DH_REG_TEMP_CFG_REG 0x1F
#define LIS3DH_REG_CTRL1 0x20
#define LIS3DH_REG_CTRL3 0x22
#define LIS3DH_REG_CTRL4 0x23
#define LIS3DH_REG_CTRL5 0x24
#define LIS3DH_REG_STATUS 0x27
#define LIS3DH_REG_OUT_X_L 0x28
#define LIS3DH_REG_INT1_CFG 0x30
#define LIS3DH_REG_INT1_SRC 0x31
#define LIS3DH_REG_INT1_THS 0x32
#define LIS3DH_REG_INT1_DURATION 0x33

// =====================
// WHO_AM_I Expected Value
// =====================
#define LIS3DH_WHO_AM_I_VAL 0x33

extern struct spi_dt_spec lis3dh_spi;
extern float lis3dh_sensitivity_g_per_lsb;

// =====================
// Function Declarations
// =====================
int lis3dh_init(void);
int lis3dh_get_accel(int16_t *x, int16_t *y, int16_t *z);
int lis3dh_set_range(uint8_t range_g);
int lis2dh12_set_odr(uint16_t hz);
int lis3dh_enable_temp(void);
int lis3dh_read_temp(int8_t *temp);
int lis3dh_config_motion_interrupt(uint16_t threshold_mg, uint8_t duration);

#endif // LIS2DH12_H