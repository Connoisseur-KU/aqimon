#ifndef INC_PERIPHERAL_DRIVERS_H_
#define INC_PERIPHERAL_DRIVERS_H_


// #include <stdbool.h>
// #include <stdint.h>
// #include <string.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_timer.h"
// #include "freertos/queue.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "freertos/queue.h"
#include "driver/i2c.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "my_data_types.h"

#define NETWORK_ST 12
#define SENSORS_ST 13
#define CONF_BUTTON_PIN 2
#define MPM_UART_NUM UART_NUM_0
#define BUF_SIZE (1024)
#define MPM10_FRAME_LEN 32


/* ---------------------------------------------------------------------- */
/* Private defines begin                                                  */
/* ---------------------------------------------------------------------- */
#define I2C_MASTER_SCL_IO           5
#define I2C_MASTER_SDA_IO           4
#define I2C_PORT_NUM                I2C_NUM_0

#define BME68X_I2C_ADDR             BME68X_I2C_ADDR_LOW /* 0x76; use _HIGH (0x77) if SDO is pulled high */

#define ACK_CHECK_EN                0x1
#define LAST_NACK_VAL               0x2


/** Configure the status LED outputs and configuration-button input. */
void Init_GPIO(void);

/** Blink a GPIO LED with the requested count and timing. */
void blinkLED(uint8_t led, uint8_t n_times, uint16_t on_milis, uint16_t off_milis);

/** Configure and install the UART used by the particulate sensor. */
uint8_t UART_init(uint16_t bdrate, bool prt, uint8_t stbits);

/** Initialize the ESP32 I2C master bus. */
esp_err_t i2c_master_init(void);

/** Write a byte array to a register on an I2C device. */
esp_err_t i2c_write_bytes(uint8_t dev_addr, uint8_t reg_addr,
                                  const uint8_t *data, size_t len);

/** Read a byte array from a register on an I2C device. */
esp_err_t i2c_read_bytes(uint8_t dev_addr, uint8_t reg_addr,
                                 uint8_t *data, size_t len);

/** Flash a status LED pattern that identifies an application error code. */
void code_flasher(uint16_t err_code);



#endif /* INC_PERIPHERAL_DRIVERS_H_ */
