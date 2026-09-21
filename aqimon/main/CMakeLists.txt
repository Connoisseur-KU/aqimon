idf_component_register(SRCS "user_main.c" "bme68x.c" "bsec_midleware.c" "network_utils.c" "peripheral_drivers.c" "mpmcs10.c" "scd30.c" "sensirion_common.c" "sensirion_i2c.c"
                        INCLUDE_DIRS "."
			PRIV_REQUIRES bsec
			REQUIRES mqtt json nvs_flash)

# Fixed-point BME68x output (avoids float printf, which is stripped by
# ESP8266 RTOS SDK's default nano-formatting newlib - see prior fix).
 target_compile_definitions(${COMPONENT_LIB} PRIVATE BME68X_DO_NOT_USE_FPU)
