#include "sensirion_i2c.h"

// #include "sensirion_common.h"
#include "peripheral_drivers.h"
#define NO_ERROR 0
#define STATUS_FAIL 1


// Forward declaration of ESP8266 hardware delay function
// extern void os_delay_us(uint32_t us);

/**
 * Initialize I2C driver using peripheral_drivers library.
 */
void sensirion_i2c_init(void) {
    i2c_master_init();
}

/**
 * Release I2C resources.
 */
void sensirion_i2c_release(void) {
    i2c_driver_delete(I2C_PORT_NUM);
}

/**
 * Select I2C bus (No-op for single-bus setups on ESP8266).
 */
int16_t sensirion_i2c_select_bus(uint8_t bus_idx) {
    (void)bus_idx;
    return NO_ERROR;
}

/**
 * Perform a raw I2C read transaction.
 * Reads `count` bytes from the specified 7-bit slave address.
 */
int8_t sensirion_i2c_read(uint8_t address, uint8_t* data, uint16_t count) {
    if (count == 0 || data == NULL) {
        return NO_ERROR;
    }

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (address << 1) | I2C_MASTER_READ, ACK_CHECK_EN);
    i2c_master_read(cmd, data, count, LAST_NACK_VAL);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(I2C_PORT_NUM, cmd, 1000 / portTICK_RATE_MS);
    i2c_cmd_link_delete(cmd);

    return (ret == ESP_OK) ? NO_ERROR : STATUS_FAIL;
}

/**
 * Perform a raw I2C write transaction.
 * Writes `count` bytes to the specified 7-bit slave address.
 */
int8_t sensirion_i2c_write(uint8_t address, const uint8_t* data, uint16_t count) {
    if (count == 0 || data == NULL) {
        return NO_ERROR;
    }

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (address << 1) | I2C_MASTER_WRITE, ACK_CHECK_EN);
    i2c_master_write(cmd, (uint8_t*)data, count, ACK_CHECK_EN);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(I2C_PORT_NUM, cmd, 1000 / portTICK_RATE_MS);
    i2c_cmd_link_delete(cmd);

    return (ret == ESP_OK) ? NO_ERROR : STATUS_FAIL;
}

/**
 * Sleep execution for a specified duration in microseconds.
 */
void sensirion_sleep_usec(uint32_t useconds) {
    uint32_t msec = useconds / 1000;
    if (msec > 0) {
        vTaskDelay(msec / portTICK_PERIOD_MS);
    }
    uint32_t rem_usec = useconds % 1000;
    if (rem_usec > 0) {
        ets_delay_us(rem_usec);
    }
}