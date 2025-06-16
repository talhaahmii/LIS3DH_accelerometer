#include <stdio.h>
#include <stdlib.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include "lis3dh.h"

#define SLEEP_TIME_MS 3000

// interrupt can be uncommented if you want to use it

// static struct gpio_callback cb;

// const struct gpio_dt_spec int1_spec = {
//     .dt_flags = GPIO_PULL_UP | GPIO_ACTIVE_LOW,
//     .pin = 11,
//     .port = DEVICE_DT_GET(DT_NODELABEL(gpio0))};

// void int_cb(const struct device *port,
//             struct gpio_callback *cb,
//             uint32_t pins)
// {
//   printk("Interrupt triggered on pin %u\n", int1_spec.pin);

// uint8_t src;
// lis3dh_read_reg(0x31, &src, 1);  // Read INT1_SRC to clear interrupt

// if (src & BIT(6)) {
//     printk("Motion detected!\n");
// }
// }

// bool init_acc_gpio_and_int(void)
// {
//   if (!device_is_ready(int1_spec.port))
//   {
//     printk("GPIO port not ready\n");
//     return false;
//   }

//   int err = gpio_pin_configure_dt(&int1_spec, GPIO_INPUT);
//   if (err)
//   {
//     printk("int1 input init failed (%d)\n", err);
//     return false;
//   }

//   err = gpio_pin_interrupt_configure_dt(&int1_spec, GPIO_INT_EDGE_BOTH);
//   if (err)
//   {
//     printk("int1 interrupt init failed (%d)\n", err);
//     return false;
//   }

//   gpio_init_callback(&cb, int_cb, BIT(int1_spec.pin));
//   err = gpio_add_callback(int1_spec.port, &cb);
//   if (err)
//   {
//     printk("Failed to add int1 callback (%d)\n", err);
//     return false;
//   }

//   printk("Interrupt on pin %u configured.\n", int1_spec.pin);
//   return true;
// }

__attribute__((optimize("O0"))) int main(void)
{
  int ret;

  if (!device_is_ready(lis3dh_spi.bus))
  {
    printf("SPI bus %s is not ready\n", lis3dh_spi.bus->name);
    return 0;
  }

  int16_t x, y, z;
  // init_acc_gpio_and_int();
  lis3dh_init();
  ret = lis3dh_enable_temp();
  if (ret < 0)
  {
    printk("Failed to enable temperature\n");
    return ret;
  }
  // Trigger if any axis has > 500mg movement lasting >= 30ms
  //  lis3dh_config_motion_interrupt(500, 0);

  while (1)
  {

    ret = lis3dh_get_accel(&x, &y, &z);

    if (ret == -EAGAIN)
    {
      printk("No new data available yet\n");
    }
    else if (ret == 0)
    {
      float x_g = x * lis3dh_sensitivity_g_per_lsb;
      float y_g = y * lis3dh_sensitivity_g_per_lsb;
      float z_g = z * lis3dh_sensitivity_g_per_lsb;
      printk("X: %d, Y: %d, Z: %d\n", x, y, z);
      printk("Xg: %d.%03d, Yg: %d.%03d, Zg: %d.%03d\n",
             (int)x_g, abs((int)(x_g * 1000) % 1000),
             (int)y_g, abs((int)(y_g * 1000) % 1000),
             (int)z_g, abs((int)(z_g * 1000) % 1000));
    }
    else
    {
      printk("Error reading acceleration: %d\n", ret);
    }

    int8_t temp_raw;
    lis3dh_read_temp(&temp_raw);
    printk("Temp raw: %d\n", temp_raw);
    // Optional: convert
    printk("Estimated Temp: %.1d°C\n", 25 + temp_raw); // relative to baseline

    k_msleep(SLEEP_TIME_MS);
  }

  return 0;
}