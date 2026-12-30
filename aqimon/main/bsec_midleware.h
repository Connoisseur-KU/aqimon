/* 
 *
 * Wiring:
 *   BME688 SDA -> GPIO4
 *   BME688 SCL -> GPIO5
 *   BME688 VDD -> 3.3V, GND -> GND
 *
 * This uses BSEC's MULTI-INSTANCE API (every bsec_* call takes an explicit
 * `void *inst` instance pointer as its first argument. The instance is
 * allocated at runtime with bsec_get_instance_size().
 */


#ifndef INC_BSEC_MIDLEWARE_H_
#define INC_BSEC_MIDLEWARE_H_



// #include <stdbool.h>
// #include <stdint.h>
// #include <string.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_timer.h"
// #include "driver/i2c.h"
// #include "driver/gpio.h"
// #include "esp_err.h"
// #include "ESP_LOG.h"

#include "driver/i2c.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "ESP_LOG.h"

#include "bme68x.h"
#include "bme68x_defs.h"
#include "bsec_interface.h"
#include "bsec_datatypes.h"
#include "my_data_types.h"


// #define I2C_MASTER_SCL_IO           5
// #define I2C_MASTER_SDA_IO           4
// #define I2C_PORT_NUM                I2C_NUM_0

// #define BME68X_I2C_ADDR             BME68X_I2C_ADDR_LOW /* 0x76; use _HIGH (0x77) if SDO is pulled high */

// #define ACK_CHECK_EN                0x1
// #define LAST_NACK_VAL               0x2

// #define DEBUG_BME
/* ---------------------------------------------------------------------- */
/* I2C read/write helpers                                                 */
/* ---------------------------------------------------------------------- */

// esp_err_t i2c_master_init(void);

// esp_err_t i2c_write_bytes(uint8_t dev_addr, uint8_t reg_addr,
                                  // const uint8_t *data, size_t len);

// esp_err_t i2c_read_bytes(uint8_t dev_addr, uint8_t reg_addr,
                                 // uint8_t *data, size_t len);



/**
 *      ___ __  __ ___  __  ___         _   ___ ___    __ __    ___ ___ ___ ___ 
 *     | _ )  \/  | __|/ / ( _ )_ __   /_\ | _ \_ _|  / /_\ \  | _ ) __| __/ __|
 *     | _ \ |\/| | _|/ _ \/ _ \ \ /  / _ \|  _/| |  < <___> > | _ \__ \ _| (__ 
 *     |___/_|  |_|___\___/\___/_\_\ /_/ \_\_| |___|  \_\ /_/  |___/___/___\___|
 *                                                                              
 */
/** Read BME68x registers through the ESP32 I2C bus. */
BME68X_INTF_RET_TYPE bme68x_i2c_read(uint8_t reg_addr, uint8_t *reg_data,
                                             uint32_t length, void *intf_ptr);

/** Write BME68x registers through the ESP32 I2C bus. */
BME68X_INTF_RET_TYPE bme68x_i2c_write(uint8_t reg_addr, const uint8_t *reg_data,
                                              uint32_t length, void *intf_ptr);

/** Delay for the requested microseconds using the FreeRTOS scheduler. */
void bme68x_delay_us(uint32_t period, void *intf_ptr);


/** Return a monotonic timestamp in nanoseconds for BSEC. */
int64_t get_timestamp_ns(void);



/**
 *      ___ __  __ ___  __  ___         _   ___ ___    ___ _          
 *     | _ )  \/  | __|/ / ( _ )_ __   /_\ | _ \_ _|  / __| |_  _ ___ 
 *     | _ \ |\/| | _|/ _ \/ _ \ \ /  / _ \|  _/| |  | (_ | | || / -_)
 *     |___/_|  |_|___\___/\___/_\_\ /_/ \_\_| |___|  \___|_|\_,_\___|
 *                                                                    
 */


/* Apply BSEC's requested sensor settings to the bme68x driver and take one
 * forced-mode reading. Returns true and fills *data if a reading was taken. */
bool bme68x_apply_settings_and_measure(struct bme68x_dev *bme,
                                               const bsec_bme_settings_t *settings,
                                               struct bme68x_data *data);

/* Feed one bme68x reading into BSEC and print whatever outputs come back. */
void bsec_process_data(void *bsec_inst, int64_t currTimeNs,
                               const bsec_bme_settings_t *settings,
                               const struct bme68x_data *data,
							   bme688_data_t *bme_sensor_output);


#endif /* INC_BSEC_MIDLEWARE_H_ */
