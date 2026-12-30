# AQIMON Function Reference

## Application and Tasks

| Function | Description |
|---|---|
| `app_main()` | Initializes GPIO, UART, I2C, NVS, networking, MQTT, and the AQIMON FreeRTOS tasks. |
| `bsec_task()` | Runs BME688 initialization, BSEC processing, sensor reads, and publishes gaseous sensor JSON. |
| `particulate_sensor_task()` | Reads MPM10 UART frames, validates and parses particulate measurements, and publishes JSON. |
| `scd30_task()` | Probes and polls the SCD30, then publishes CO2, temperature, and humidity JSON. |

## Peripheral and Board Support

| Function | Description |
|---|---|
| `Init_GPIO()` | Configures status LED outputs and the configuration-button input. |
| `blinkLED()` | Blinks a GPIO LED for a requested number of cycles. |
| `UART_init()` | Configures and installs the UART used by the particulate sensor. |
| `i2c_master_init()` | Initializes the ESP32 I2C master on the configured SDA and SCL pins. |
| `i2c_write_bytes()` | Writes bytes to a register of an I2C device. |
| `i2c_read_bytes()` | Reads bytes from a register of an I2C device. |
| `code_flasher()` | Displays a sensor or network error by flashing the appropriate status LED pattern. |

## Network and MQTT

| Function | Description |
|---|---|
| `wifi_init_sta()` | Initializes Wi-Fi station mode and waits for an AP connection or retry timeout. |
| `mqtt_app_start()` | Creates and starts the MQTT client and registers its event handler. |
| `event_handler()` | Handles Wi-Fi start, disconnect, retry, and IP acquisition events. |
| `mqtt_event_handler_cb()` | Processes MQTT connection and disconnection events. |
| `mqtt_event_handler()` | ESP-IDF callback adapter that forwards MQTT events to the event handler. |

## BME688 and BSEC

| Function | Description |
|---|---|
| `bme68x_i2c_read()` | Adapts the BME68x I2C register read callback to ESP-IDF I2C. |
| `bme68x_i2c_write()` | Adapts the BME68x I2C register write callback to ESP-IDF I2C. |
| `bme68x_delay_us()` | Implements the BME68x microsecond delay callback with FreeRTOS timing. |
| `get_timestamp_ns()` | Returns a monotonic timestamp for BSEC in nanoseconds. |
| `bsec_fill_input()` | Builds one physical-sensor input record for BSEC. |
| `bme68x_apply_settings_and_measure()` | Applies BSEC settings and takes one forced-mode BME688 measurement. |
| `bsec_process_data()` | Converts a BME688 reading into BSEC inputs and stores the generated outputs. |

## MPM10 Particulate Sensor

| Function | Description |
|---|---|
| `parse_mpm10_frame()` | Validates an MPM10 frame, verifies its checksum, and populates the measurement structure. |

## SCD30 CO2 Sensor

| Function | Description |
|---|---|
| `scd30_probe()` | Checks whether an SCD30 is available on the I2C bus. |
| `scd30_start_periodic_measurement()` | Starts continuous CO2, temperature, and humidity measurements. |
| `scd30_stop_periodic_measurement()` | Stops continuous measurements. |
| `scd30_read_measurement()` | Reads available CO2, temperature, and humidity values. |
| `scd30_set_measurement_interval()` | Sets the continuous measurement interval. |
| `scd30_get_data_ready()` | Checks whether a new SCD30 measurement is available. |
| `scd30_set_temperature_offset()` | Sets the SCD30 temperature compensation offset. |
| `scd30_set_altitude()` | Enables altitude-based CO2 compensation. |
| `scd30_get_automatic_self_calibration()` | Reads the automatic self-calibration state. |
| `scd30_enable_automatic_self_calibration()` | Enables or disables automatic self-calibration. |
| `scd30_set_forced_recalibration()` | Recalibrates the SCD30 against a known CO2 reference. |
| `scd30_read_serial()` | Reads the SCD30 serial number. |
| `scd30_get_driver_version()` | Returns the SCD30 driver version string. |
| `scd30_get_configured_address()` | Returns the configured I2C address. |

## BME68x Low-Level Driver

| Function | Description |
|---|---|
| `bme68x_init()` | Validates and initializes the BME68x device interface and reads its chip ID. |
| `bme68x_set_regs()` | Writes one or more BME68x register values. |
| `bme68x_get_regs()` | Reads one or more BME68x register values. |
| `bme68x_soft_reset()` | Performs a software reset of the BME68x device. |
| `bme68x_set_op_mode()` | Sets sleep, forced, or parallel operating mode. |
| `bme68x_get_op_mode()` | Reads the current operating mode. |
| `bme68x_get_meas_dur()` | Calculates the expected measurement duration. |
| `bme68x_get_data()` | Reads measurement fields after a forced or parallel-mode cycle. |
| `bme68x_set_conf()` | Configures oversampling, filtering, and output data rate. |
| `bme68x_get_conf()` | Reads the current sensor configuration. |
| `bme68x_set_heatr_conf()` | Configures heater enable state, temperature, and duration. |
| `bme68x_get_heatr_conf()` | Reads the current heater configuration. |
| `bme68x_selftest_check()` | Runs the BME68x low-level self-test. |

## Sensirion I2C Support

| Function | Description |
|---|---|
| `sensirion_i2c_init()` | Initializes the I2C hardware and software used by Sensirion sensors. |
| `sensirion_i2c_release()` | Releases Sensirion I2C resources. |
| `sensirion_i2c_select_bus()` | Selects the I2C bus used by subsequent sensor operations. |
| `sensirion_i2c_read()` | Reads a byte count from a 7-bit I2C sensor address. |
| `sensirion_i2c_write()` | Writes a byte buffer to a 7-bit I2C sensor address. |
| `sensirion_sleep_usec()` | Waits for an approximately specified number of microseconds. |
| `sensirion_bytes_to_uint32_t()` | Converts four big-endian bytes to a 32-bit integer. |
| `sensirion_bytes_to_float()` | Converts four big-endian bytes to a float. |
| `sensirion_common_generate_crc()` | Calculates the Sensirion CRC-8 value for a byte buffer. |
| `sensirion_common_check_crc()` | Checks a byte buffer against an expected CRC-8 value. |
| `sensirion_i2c_general_call_reset()` | Sends a general-call reset to I2C devices that support it. |
| `sensirion_fill_cmd_send_buf()` | Builds a Sensirion command buffer with argument CRC bytes. |
| `sensirion_i2c_read_words()` | Reads and decodes one or more sensor words. |
| `sensirion_i2c_read_words_as_bytes()` | Reads sensor words as a raw byte stream. |
| `sensirion_i2c_write_cmd()` | Sends a sensor command over I2C. |
| `sensirion_i2c_write_cmd_with_args()` | Sends a sensor command with argument words. |
| `sensirion_i2c_delayed_read_cmd()` | Sends a command, waits, and reads the sensor response. |
| `sensirion_i2c_read_cmd()` | Sends a command and immediately performs a word read. |

Vendor BME68x and SCD30 header files contain additional low-level driver APIs. Their existing declarations and comments provide parameter and return-value details.
