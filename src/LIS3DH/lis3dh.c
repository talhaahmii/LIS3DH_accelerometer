// main.c
#include <stdio.h>
#include <stdlib.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include "lis3dh.h"

#define SPIOP SPI_WORD_SET(8) | SPI_TRANSFER_MSB
struct spi_dt_spec lis3dh_spi = SPI_DT_SPEC_GET(DT_NODELABEL(lis3dh), SPIOP, 0);

float lis3dh_sensitivity_g_per_lsb = 0.001f; // default ±2g
uint8_t shift;
// =====================
// Function Declarations
// =====================
int lis3dh_read_reg(uint8_t reg, uint8_t *data, uint8_t size);
int lis3dh_write_reg(uint8_t reg, const uint8_t *data, uint8_t size);

int32_t lis3dh_read_reg(uint8_t reg, uint8_t *data, uint8_t size)
{
    int ret;

    if (data == NULL || size == 0)
    {
        return -EINVAL;
    }

    uint8_t tx_buffer = reg | 0x80; // Set MSB for read
    struct spi_buf tx_spi_buf = {
        .buf = (void *)&tx_buffer,
        .len = 1};
    struct spi_buf_set tx_spi_buf_set = {
        .buffers = &tx_spi_buf,
        .count = 1};

    uint8_t rx_buffer[size + 1];
    struct spi_buf rx_spi_bufs = {
        .buf = rx_buffer,
        .len = size + 1};
    struct spi_buf_set rx_spi_buf_set = {
        .buffers = &rx_spi_bufs,
        .count = 1};

    ret = spi_transceive_dt(&lis3dh_spi, &tx_spi_buf_set, &rx_spi_buf_set);
    if (ret < 0)
    {
        printk("spi_transceive_dt() failed, err: %d", ret);
        return ret;
    }

    memcpy(data, rx_buffer + 1, size);

    return 0;
}

int32_t lis3dh_write_reg(uint8_t reg, const uint8_t *data, uint8_t size)
{
    if (data == NULL || size == 0)
        return -EINVAL;

    uint8_t tx_buffer[size + 1];
    tx_buffer[0] = reg & 0x3F; // Clear MSB for write
    memcpy(&tx_buffer[1], data, size);

    struct spi_buf tx_buf = {
        .buf = tx_buffer,
        .len = size + 1};
    struct spi_buf_set tx_bufs = {
        .buffers = &tx_buf,
        .count = 1};

    return spi_write_dt(&lis3dh_spi, &tx_bufs);
}

int lis2dh12_set_odr(uint16_t hz)
{
    uint8_t odr_bits;
    uint8_t ctrl1;

    // Translate Hz to ODR bits
    switch (hz)
    {
    case 1:
        odr_bits = 0x10;
        break; // 0001
    case 10:
        odr_bits = 0x20;
        break;
    case 25:
        odr_bits = 0x30;
        break;
    case 50:
        odr_bits = 0x40;
        break;
    case 100:
        odr_bits = 0x50;
        break;
    case 200:
        odr_bits = 0x60;
        break;
    case 400:
        odr_bits = 0x70;
        break;
    case 1250:
        odr_bits = 0x90;
        break; // 1.25 kHz
    default:
        return -EINVAL; // unsupported
    }

    // Read CTRL_REG1 (0x20)
    if (lis3dh_read_reg(LIS3DH_REG_CTRL1, &ctrl1, 1) < 0)
        return -EIO;

    // Clear ODR bits [7:4], keep the rest
    ctrl1 &= 0x0F;
    ctrl1 |= odr_bits;

    // Write updated ODR
    return lis3dh_write_reg(LIS3DH_REG_CTRL1, &ctrl1, 1);
}

/*
 * LIS3DH Full-Scale (FS) Settings — CTRL_REG4[5:4]
 *
 * FS1 | FS0 | Full-Scale Range | Sensitivity (High-Res mode)
 * ----|-----|------------------|-----------------------------
 *  0  |  0  | ±2g              | 1 mg/LSB (0.001 g/LSB)
 *  0  |  1  | ±4g              | 2 mg/LSB (0.002 g/LSB)
 *  1  |  0  | ±8g              | 4 mg/LSB (0.004 g/LSB)
 *  1  |  1  | ±16g             | 12 mg/LSB (0.012 g/LSB)
 *
 * Note:
 * - Lower full-scale = higher sensitivity (better resolution)
 * - Sensitivity is used to convert raw 12-bit readings to real acceleration:
 *     accel_g = raw_val * sensitivity
 *     accel_ms2 = accel_g * 9.80665
 *
 * Example:
 *     raw = 500 (in ±2g mode) → accel_g = 500 * 0.001 = 0.5g
 */

/**
 * @brief Set full-scale measurement range (in g)
 *
 * @param range One of: 2, 4, 8, or 16
 * @return 0 on success, negative error code on failure
 */
int lis3dh_set_range(uint8_t range_g)
{
    uint8_t ctrl4;
    // first read ctrl4
    if (lis3dh_read_reg(LIS3DH_REG_CTRL4, &ctrl4, 1) < 0)
        return -EIO;

    // Clear FS[4:5] bits
    ctrl4 &= ~(BIT(4) | BIT(5));

    switch (range_g)
    {
    case 2:
        // FS = 00 (±2g)
        ctrl4 |= (0 << 4);
        lis3dh_sensitivity_g_per_lsb = 0.001f;
        break;
    case 4:
        // FS = 01 (±4g)
        ctrl4 |= (1 << 4);
        lis3dh_sensitivity_g_per_lsb = 0.002f;
        break;
    case 8:
        // FS = 10 (±8g)
        ctrl4 |= (2 << 4);
        lis3dh_sensitivity_g_per_lsb = 0.004f;
        break;
    case 16:
        // FS = 11 (±16g)
        ctrl4 |= (3 << 4);
        lis3dh_sensitivity_g_per_lsb = 0.012f;
        break;
    default:
        return -EINVAL;
    }

    return lis3dh_write_reg(LIS3DH_REG_CTRL4, &ctrl4, 1);
}

int lis3dh_init(void)
{
    int ret;
    uint8_t who_am_i = 0;
    // Read register WHO_AM_I
    ret = lis3dh_read_reg(LIS3DH_REG_WHO_AM_I, &who_am_i, 1);
    if (ret == 0)
    {
        printk("WHO_AM_I value: 0x%02X\n", who_am_i);
        if (who_am_i == 0x33)
        { // 0x33 - expected value for lis3dh
            printk("lis3dh successfully identified\n");
        }
        else
        {
            printk("Unexpected value WHO_AM_I\n");
        }
    }
    else
    {
        printk("Error reading WHO_AM_I: %d\n", ret);
    }

    // CTRL_REG1: 0x57 = 0b01010111  // 0101 100 HZ, 0 high resolution/normal mode L-pen bit, 111 all axis enable
    // - ODR = 100Hz
    // - All axes enabled (X, Y, Z)
    // - Normal mode/high res mode
    uint8_t ctrl1 = 0x57;
    ret = lis3dh_write_reg(LIS3DH_REG_CTRL1, &ctrl1, 1); // CTRL_REG1
    if (ret < 0)
    {
        printk("Failed to write CTRL_REG1\n");
        return ret;
    }
    // set HZ
    lis2dh12_set_odr(100); // set 100 hz frequency
    // set range
    ret = lis3dh_set_range(4); // Set ±4g
    if (ret < 0)
    {
        printk("Failed to set range\n");
    }

    // already set control register while seting range
    uint8_t ctrl4 = 0x00;

    // Read back CTRL4 to determine FS bits
    if (lis3dh_read_reg(LIS3DH_REG_CTRL4, &ctrl4, 1))
        return -EIO;

    if (lis3dh_read_reg(LIS3DH_REG_CTRL1, &ctrl1, 1)) // CTRL_REG1
        return -EIO;

    bool high_res = ctrl4 & BIT(3);
    bool low_power = ctrl1 & BIT(3);

    if ((high_res == 0) && (low_power == 1))
    {
        shift = 8; // 8 bit low power
    }
    else if ((high_res == 1) && (low_power == 0))
    {
        shift = 4; // 12 bit high resolution
    }
    else if ((high_res == 0) && (low_power == 0))
    {
        shift = 6; // 10 bit  normal mode
    }

    uint8_t fs = (ctrl4 >> 4) & 0x03; // get FS 4 and 5 bits

    switch (fs)
    {
    case 0: // ±2g
        lis3dh_sensitivity_g_per_lsb = 0.001f;
        break;
    case 1: // ±4g
        lis3dh_sensitivity_g_per_lsb = 0.002f;
        break;
    case 2: // ±8g
        lis3dh_sensitivity_g_per_lsb = 0.004f;
        break;
    case 3: // ±16g
        lis3dh_sensitivity_g_per_lsb = 0.012f;
        break;
    }

    return ret;
}

int lis3dh_get_accel(int16_t *x, int16_t *y, int16_t *z)
{
    uint8_t status;
    int ret;

    // 1. Check if new data is available
    ret = lis3dh_read_reg(LIS3DH_REG_STATUS, &status, 1);
    if (ret < 0)
    {
        return ret;
    }

    if (!(status & BIT(3)))
    {
        // ZYXDA bit is 0 → no new data
        return -EAGAIN; // try again later
    }

    // 2. Read accelerometer data
    uint8_t buffer[6];
    ret = lis3dh_read_reg(LIS3DH_REG_OUT_X_L | 0xC0, buffer, 6); // auto-increment 0b1100 0000- 1st bit for read and second bit 

    if (ret < 0)
        return ret;

    *x = ((int16_t)(buffer[1] << 8) | buffer[0]) >> shift;
    *y = ((int16_t)(buffer[3] << 8) | buffer[2]) >> shift;
    *z = ((int16_t)(buffer[5] << 8) | buffer[4]) >> shift;

    return 0;
}

int lis3dh_config_motion_interrupt(uint16_t threshold_mg, uint8_t duration_odr_units)
{
    uint8_t val;
    int ret = 0;
    // 1. Route INT1 signal to INT1 pin
    val = 0x40;                            // I1_INT1 enable
    ret = lis3dh_write_reg(LIS3DH_REG_CTRL3, &val, 1); // CTRL_REG3
    if (ret < 0)
    {
        printk("Failed to write CTRL_REG1\n");
        return ret;
    }
    // 2. Enable latched interrupt (optional but useful)
    val = 0x08;
    lis3dh_write_reg(LIS3DH_REG_CTRL5, &val, 1); // CTRL_REG5

    // 3. Enable high-event interrupt on X, Y, Z (OR combination)
    val = 0x2A;                            // XHIE + YHIE + ZHIE (bit 1, 3, 5)
    ret = lis3dh_write_reg(LIS3DH_REG_INT1_CFG, &val, 1); // INT1_CFG
    if (ret < 0)
    {
        printk("Failed to write CTRL_REG1\n");
        return ret;
    }
    // 4. Set threshold in 16mg/LSB units
    val = 0x10;                            // threshold_mg / 16;
    ret = lis3dh_write_reg(LIS3DH_REG_INT1_THS, &val, 1); // INT1_THS
    if (ret < 0)
    {
        printk("Failed to write CTRL_REG1\n");
        return ret;
    }
    // 5. Set duration in ODR periods (e.g., 1 = 10ms @ 100Hz)
    ret = lis3dh_write_reg(LIS3DH_REG_INT1_DURATION, &duration_odr_units, 1); // INT1_DURATION
    if (ret < 0)
    {
        printk("Failed to write CTRL_REG1\n");
        return ret;
    }
    return 0;
}



int lis3dh_enable_temp(void)
{
    uint8_t temp_cfg = 0xC0;
    return lis3dh_write_reg(LIS3DH_REG_TEMP_CFG_REG, &temp_cfg, 1); // TEMP_CFG_REG: enable temp + ADC
}

int lis3dh_read_temp(int8_t *temp)
{
    return lis3dh_read_reg(LIS3DH_REG_OUT_ADC3_H, (uint8_t *)temp, 1); // OUT_ADC3_H: as temp is 8 bits so it only in high byte of ADC3, no need to check low byte
}