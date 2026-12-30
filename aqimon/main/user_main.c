

#include "network_utils.h"
#include "bsec_midleware.h"
#include "mpmcs10.h"
#include "scd30.h"
#include "driver/adc.h"
#include "cJSON.h"


static esp_mqtt_client_handle_t mqtt_mpm = NULL;
static QueueHandle_t uart0_queue;

/* Pick the header matching the config variant you built the "bsec" */
/* component with (see components/bsec/CMakeLists.txt BSEC_CONFIG_VARIANT). */
 #include "bsec_iaq.h"
/* ---------------------------------------------------------------------- */
/* Hardware UART configuration                                               */
/* ---------------------------------------------------------------------- */
/* Match this to the config variant: BSEC_SAMPLE_RATE_LP for *_3s_* variants,
 * BSEC_SAMPLE_RATE_ULP for *_300s_* variants. */
// #define BSEC_SAMPLE_RATE     BSEC_SAMPLE_RATE_LP
static float BSEC_SAMPLE_RATE;
#define MQTT_TOPIC1          "aqimon1/particulate"
#define MQTT_TOPIC2          "aqimon1/gaseous"
// #define MQTT_TOPIC3          "aqimon1/debug_msg"
/* ---------------------------------------------------------------------- */
/* Private defines end                                                    */
/* ---------------------------------------------------------------------- */
#define NETWORK_ST 12
#define SENSORS_ST 13
#define CONF_BUTTON_PIN 2
#define MPM_UART_NUM UART_NUM_0
#define BUF_SIZE (1024)
#define MPM10_FRAME_LEN 32
/* ---------------------------------------------------------------------- */
/* Private defines begin                                                  */
/* ---------------------------------------------------------------------- */


// #define DEBUG_MAIN
#ifdef DEBUG_MAIN
static const char *TAG = "AQIMONLOGS";
#endif  


/****************************************************************************
 *       _____           _                   _______        _        
 *      / ____|         | |                 |__   __|      | |       
 *     | (___  _   _ ___| |_ ___ _ __ ___      | | __ _ ___| | _____ 
 *      \___ \| | | / __| __/ _ \ '_ ` _ \     | |/ _` / __| |/ / __|
 *      ____) | |_| \__ \ ||  __/ | | | | |    | | (_| \__ \   <\__ \
 *     |_____/ \__, |___/\__\___|_| |_| |_|    |_|\__,_|___/_|\_\___/
 *              __/ |                                                
 *             |___/                                                 
 ****************************************************************************/
/** Run BME688/BSEC initialization and continuously publish gas-sensor output. */
static void bsec_task(void *arg)
{
    struct bme68x_dev bme;
    int8_t rslt;
    bsec_library_return_t bsec_status;
	bsec_calibration_settings_t CALIBRATION_SETTING;
    void *bsec_inst = NULL;
    uint8_t work_buffer[BSEC_MAX_PROPERTY_BLOB_SIZE];
	bme688_data_t bme_sensor_output;
	uint8_t bme68x_dev_addr = BME68X_I2C_ADDR;
    /* Multi-instance API: allocate the instance buffer ourselves. */
    size_t inst_size = bsec_get_instance_size();
    bsec_inst = malloc(inst_size);
    if (bsec_inst == NULL) {
#ifdef DEBUG_MAIN
        ESP_LOGE(TAG, "Failed to allocate %u bytes for BSEC instance", (unsigned)inst_size);
#endif        
		vTaskDelete(NULL);
        return;
    }
#ifdef DEBUG_MAIN
    ESP_LOGI(TAG, "BSEC instance size: %u bytes", (unsigned)inst_size);
#endif
    i2c_master_init();
    vTaskDelay(200 / portTICK_RATE_MS);
    bme.intf = BME68X_I2C_INTF;
    bme.intf_ptr = &bme68x_dev_addr;
    bme.read = bme68x_i2c_read;
    bme.write = bme68x_i2c_write;
    bme.delay_us = bme68x_delay_us;
    bme.amb_temp = 25;
    rslt = bme68x_init(&bme);
    if (rslt != BME68X_OK) {
#ifdef DEBUG_MAIN
        ESP_LOGE(TAG, "bme68x_init failed: %d - aborting", rslt);
#endif        
		free(bsec_inst);
        vTaskDelete(NULL);
        return;
    }
#ifdef DEBUG_MAIN	
    ESP_LOGI(TAG, "BME688 found. Chip ID: 0x%02x", bme.chip_id);
#endif
    bsec_status = bsec_init(bsec_inst);
    if (bsec_status != BSEC_OK) {
#ifdef DEBUG_MAIN
        ESP_LOGE(TAG, "bsec_init failed: %d - aborting", (int)bsec_status);
#endif
        free(bsec_inst);
        vTaskDelete(NULL);
        return;
    }
    bsec_version_t version;
    bsec_get_version(bsec_inst, &version);
#ifdef DEBUG_MAIN
    ESP_LOGI(TAG, "BSEC version: %d.%d.%d.%d",
             version.major, version.minor, version.major_bugfix, version.minor_bugfix);
#endif
	CALIBRATION_SETTING = BSEC3V3_3S04D;	//Get from NVS from user input
	
	switch(CALIBRATION_SETTING){
		
		case BSEC3V3_3S04D:
		BSEC_SAMPLE_RATE = (float) BSEC_SAMPLE_RATE_LP;
		bsec_status = bsec_set_configuration(bsec_inst, iaq_33v_3s_4d, sizeof(iaq_33v_3s_4d),
											 work_buffer, sizeof(work_buffer));
		break;
		
		case BSEC3V3_3S28D:
		BSEC_SAMPLE_RATE = (float) BSEC_SAMPLE_RATE_LP;
		bsec_status = bsec_set_configuration(bsec_inst, iaq_33v_3s_28d, sizeof(iaq_33v_3s_28d),
											 work_buffer, sizeof(work_buffer));
		break;
		
		case BSEC3V3_3HS04D:
		BSEC_SAMPLE_RATE = (float) BSEC_SAMPLE_RATE_ULP;
		bsec_status = bsec_set_configuration(bsec_inst, iaq_33v_300s_4d, sizeof(iaq_33v_300s_4d),
											 work_buffer, sizeof(work_buffer));
		break;
		
		case BSEC3V3_3HS28D:
		BSEC_SAMPLE_RATE = (float) BSEC_SAMPLE_RATE_ULP;
		bsec_status = bsec_set_configuration(bsec_inst, iaq_33v_300s_28d, sizeof(iaq_33v_300s_28d),
											 work_buffer, sizeof(work_buffer));
		break;
		
		default:
		break;
		
	}
	if (bsec_status != BSEC_OK) {
#ifdef DEBUG_MAIN
        ESP_LOGE(TAG, "bsec_set_configuration failed: %d - aborting", (int)bsec_status);
#endif
        free(bsec_inst);
        vTaskDelete(NULL);
        return;
    }
    /* Ask BSEC for the outputs we want. */
    bsec_sensor_configuration_t requested_outputs[10];
    uint8_t n_requested = 0;
    requested_outputs[n_requested].sensor_id = BSEC_OUTPUT_IAQ;
    requested_outputs[n_requested].sample_rate = BSEC_SAMPLE_RATE; 
	n_requested++;
	requested_outputs[n_requested].sensor_id = BSEC_OUTPUT_STATIC_IAQ;
    requested_outputs[n_requested].sample_rate = BSEC_SAMPLE_RATE; 
	n_requested++;
    requested_outputs[n_requested].sensor_id = BSEC_OUTPUT_CO2_EQUIVALENT;
    requested_outputs[n_requested].sample_rate = BSEC_SAMPLE_RATE; 
	n_requested++;
    requested_outputs[n_requested].sensor_id = BSEC_OUTPUT_BREATH_VOC_EQUIVALENT;
    requested_outputs[n_requested].sample_rate = BSEC_SAMPLE_RATE; 
	n_requested++;
    requested_outputs[n_requested].sensor_id = BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_TEMPERATURE;
    requested_outputs[n_requested].sample_rate = BSEC_SAMPLE_RATE; 
	n_requested++;
    requested_outputs[n_requested].sensor_id = BSEC_OUTPUT_RAW_PRESSURE;
    requested_outputs[n_requested].sample_rate = BSEC_SAMPLE_RATE; 
	n_requested++;
    requested_outputs[n_requested].sensor_id = BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_HUMIDITY;
    requested_outputs[n_requested].sample_rate = BSEC_SAMPLE_RATE; 
	n_requested++;
    requested_outputs[n_requested].sensor_id = BSEC_OUTPUT_RAW_GAS;
    requested_outputs[n_requested].sample_rate = BSEC_SAMPLE_RATE; 
	n_requested++;
    requested_outputs[n_requested].sensor_id = BSEC_OUTPUT_STABILIZATION_STATUS;
    requested_outputs[n_requested].sample_rate = BSEC_SAMPLE_RATE; 
	n_requested++;
    requested_outputs[n_requested].sensor_id = BSEC_OUTPUT_RUN_IN_STATUS;
    requested_outputs[n_requested].sample_rate = BSEC_SAMPLE_RATE; 
	n_requested++;
    bsec_sensor_configuration_t required_sensor_settings[1];
    uint8_t n_required_sensor_settings = BSEC_MAX_PHYSICAL_SENSOR;
    bsec_status = bsec_update_subscription(bsec_inst, requested_outputs, n_requested,
                                            required_sensor_settings,
                                            &n_required_sensor_settings);
    if (bsec_status != BSEC_OK) {
#ifdef DEBUG_MAIN
        ESP_LOGE(TAG, "bsec_update_subscription failed: %d - aborting", (int)bsec_status);
#endif
		free(bsec_inst);
        vTaskDelete(NULL);
        return;
    }
#ifdef DEBUG_MAIN
    ESP_LOGI(TAG, "BSEC subscription set. Entering measurement loop.");
#endif
    while (1) {
        bsec_bme_settings_t sensor_settings;
        int64_t currTimeNs = get_timestamp_ns();
        bsec_status = bsec_sensor_control(bsec_inst, currTimeNs, &sensor_settings);
        if (bsec_status != BSEC_OK) {
#ifdef DEBUG_MAIN
            ESP_LOGW(TAG, "bsec_sensor_control returned %d", (int)bsec_status);
#endif
		vTaskDelay(1000 / portTICK_RATE_MS);
            continue;
        }
        if (sensor_settings.trigger_measurement && sensor_settings.op_mode != BME68X_SLEEP_MODE) {
            struct bme68x_data data;
            if (bme68x_apply_settings_and_measure(&bme, &sensor_settings, &data)) {
                int64_t measTimeNs = get_timestamp_ns();
                bsec_process_data(bsec_inst, measTimeNs, &sensor_settings, &data, &bme_sensor_output); //get sensor data here
            }
        }
		
		//Publish data to broker
		cJSON *json_root = cJSON_CreateObject(); 		// Create the parent JSON object
		if (json_root == NULL) 
			return;
		
		cJSON_AddNumberToObject(json_root, "iaq_accuracy", bme_sensor_output.iaq_accuracy);
		cJSON_AddNumberToObject(json_root, "iaq", bme_sensor_output.bsec_iaq);
		cJSON_AddNumberToObject(json_root, "static_iaq", bme_sensor_output.bsec_stciaq);
		cJSON_AddNumberToObject(json_root, "co2_equivalent", bme_sensor_output.bsec_co2);
		cJSON_AddNumberToObject(json_root, "voc_equivalent", bme_sensor_output.bsec_voc);
		cJSON_AddNumberToObject(json_root, "temp_C", bme_sensor_output.bsec_tempCm);
		cJSON_AddNumberToObject(json_root, "p_atm", bme_sensor_output.bsec_patm);
		cJSON_AddNumberToObject(json_root, "rel_hum", bme_sensor_output.bsec_humdCm);
		cJSON_AddNumberToObject(json_root, "raw_gas_res", bme_sensor_output.bsec_GResRaw);
		cJSON_AddNumberToObject(json_root, "stabilization", bme_sensor_output.bsec_stbStat);
		cJSON_AddNumberToObject(json_root, "run_in", bme_sensor_output.bsec_runStat);
		
		// Convert the JSON object to a string and publish it
		char *json_string = cJSON_PrintUnformatted(json_root);
		if (json_string != NULL) {
			if (mqtt_mpm != NULL) {
				esp_mqtt_client_publish(mqtt_mpm, MQTT_TOPIC1, json_string, 0, 1, 0);
			}
			free(json_string); // Free the string buffer generated by cJSON
		}
		
		// Free the JSON root object to prevent memory leaks
		cJSON_Delete(json_root);		
		
		/* Sleep until BSEC wants to be called again. */
        currTimeNs = get_timestamp_ns();
        int64_t sleep_ns = sensor_settings.next_call - currTimeNs;
        if (sleep_ns > 0) {
            uint32_t sleep_ms = (uint32_t)(sleep_ns / 1000000);
            if (sleep_ms == 0) {
                sleep_ms = 1;
            }
            vTaskDelay(sleep_ms / portTICK_RATE_MS == 0 ? 1 : sleep_ms / portTICK_RATE_MS);
        }
    }/*End of infinite loop*/
}
/** Receive, synchronize, parse, and publish MPM10 particulate frames. */
static void particulate_sensor_task(void *pvParameters)
{
    uart_event_t event;
    uint8_t *mpm_buff = (uint8_t *) malloc(BUF_SIZE);
    uint8_t mpm_frame_buffer[MPM10_FRAME_LEN];
    int frame_index = 0;
    mpm10_data_t mpm_sensor_output;
    for (;;) {
        if (xQueueReceive(uart0_queue, (void *)&event, (portTickType)portMAX_DELAY)) {
            switch (event.type) {
			case UART_DATA:
			uart_read_bytes(MPM_UART_NUM, mpm_buff, event.size, portMAX_DELAY);
			
			// Simple sliding window for frame synchronization
			for (int i = 0; i < event.size; i++) {
				if (frame_index == 0 && mpm_buff[i] != 0x42) {
					continue; // Wait for header byte 1
				}
				if (frame_index == 1 && mpm_buff[i] != 0x4D) {
					frame_index = 0; // Reset if header byte 2 is incorrect
					continue;
				}
				
				mpm_frame_buffer[frame_index++] = mpm_buff[i];
				
				// Full frame received
				if (frame_index == MPM10_FRAME_LEN) {
					parse_mpm10_frame(mpm_frame_buffer, &mpm_sensor_output); //get sensor data here
					frame_index = 0; // Reset for the next frame
#ifdef DEBUG_MAIN2
			ESP_LOGI(TAG, "uart data received %d", (int)UART_DATA);
#endif
				}
			}
			break;
			case UART_FIFO_OVF:
#ifdef DEBUG_MAIN2
			ESP_LOGW(TAG, "uart fifo buffer overflow %d", (int)UART_FIFO_OVF);
#endif
			case UART_BUFFER_FULL:
#ifdef DEBUG_MAIN2
			ESP_LOGW(TAG, "uart fifo buffer full %d", (int)UART_BUFFER_FULL);
#endif
			uart_flush_input(MPM_UART_NUM);
			xQueueReset(uart0_queue);
			frame_index = 0; 
			mpm_sensor_output.error = MPM_BUF_OVERFLOW;
			break;
			case UART_PARITY_ERR:
#ifdef DEBUG_MAIN2
				ESP_LOGW(TAG, "uart parity error %d", (int)UART_PARITY_ERR);
#endif
			break;
			case UART_FRAME_ERR:
#ifdef DEBUG_MAIN2
			ESP_LOGW(TAG, "uart frame error %d", (int)UART_FRAME_ERR);
#endif
			mpm_sensor_output.error = MPM_PARITY_ERROR;
			break;
			default:
			break;
		}
        }
		
		// Create the parent JSON object
		cJSON *json_root = cJSON_CreateObject();
		if (json_root == NULL) 
			return;
		
		cJSON_AddNumberToObject(json_root, "pm1_0_standard", mpm_sensor_output.pm1_0_standard);
		cJSON_AddNumberToObject(json_root, "pm2_5_standard", mpm_sensor_output.pm2_5_standard);
		cJSON_AddNumberToObject(json_root, "pm_10_standard", mpm_sensor_output.pm_10_standard);
		cJSON_AddNumberToObject(json_root, "pm1_0_atmospheric", mpm_sensor_output.pm1_0_atmospheric);
		cJSON_AddNumberToObject(json_root, "pm2_5_atmospheric", mpm_sensor_output.pm2_5_atmospheric);
		cJSON_AddNumberToObject(json_root, "pm10_atmospheric", mpm_sensor_output.pm10_atmospheric);
		cJSON_AddNumberToObject(json_root, "particles_0_3um", mpm_sensor_output.particles_0_3um);
		cJSON_AddNumberToObject(json_root, "particles_0_5um", mpm_sensor_output.particles_0_5um);
		cJSON_AddNumberToObject(json_root, "particles_1_0um", mpm_sensor_output.particles_1_0um);
		cJSON_AddNumberToObject(json_root, "particles_2_5um", mpm_sensor_output.particles_2_5um);
		cJSON_AddNumberToObject(json_root, "particles_5_0um", mpm_sensor_output.particles_5_0um);
		cJSON_AddNumberToObject(json_root, "particles_10_um", mpm_sensor_output.particles_10um);
		
		// Convert the JSON object to a string and publish it
		char *json_string = cJSON_PrintUnformatted(json_root);
		if (json_string != NULL) {
			if (mqtt_mpm != NULL) {
				esp_mqtt_client_publish(mqtt_mpm, MQTT_TOPIC1, json_string, 0, 1, 0);
			}
			free(json_string); // Free the string buffer generated by cJSON
		}
		
		// Free the JSON root object to prevent memory leaks
		cJSON_Delete(json_root);
    
	}/*End of outer infinite loop*/
    free(mpm_buff);
    vTaskDelete(NULL);
}


/** Probe the SCD30 and continuously publish CO2 and climate measurements. */
void scd30_task(void *pvParameters) {
    // sensirion_i2c_init();

    // Probe SCD30 sensor
    while (scd30_probe() != NO_ERROR) {
#ifdef DEBUG_MAIN
        // printf("SCD30 sensor probing failed!\n");
		ESP_LOGE(TAG, "SCD30 sensor probing failed!");

#endif
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
#ifdef DEBUG_MAIN
	ESP_LOGI(TAG, "SCD30 detected successfully");
    // printf("SCD30 detected successfully.\n");
#endif
    // Start periodic measurement (0 = default pressure compensation)
    scd30_start_periodic_measurement(0);

    while (1) {
        uint16_t data_ready = 0;
        if (scd30_get_data_ready(&data_ready) == NO_ERROR && data_ready) {
            float co2_ppm, temperature, humidity;
            if (scd30_read_measurement(&co2_ppm, &temperature, &humidity) == NO_ERROR) {
#ifdef DEBUG_MAIN
				ESP_LOGI(TAG, "CO2 ppm: %.1f Temp: %.1f Humidity: %.1f ",co2_ppm, temperature, humidity);
                // printf("CO2: %.2f ppm, Temp: %.2f degC, Humidity: %.2f %%\n",
                       // co2_ppm, temperature, humidity);
#endif

		// Create the parent JSON object
		cJSON *json_root = cJSON_CreateObject();
		if (json_root == NULL) 
			return;
		
		cJSON_AddNumberToObject(json_root, "SCD_CO2 ppm", co2_ppm);
		cJSON_AddNumberToObject(json_root, "SCD_temp C", temperature);
		cJSON_AddNumberToObject(json_root, "SCD_RH", humidity);
		
		// Convert the JSON object to a string and publish it
		char *json_string = cJSON_PrintUnformatted(json_root);
		if (json_string != NULL) {
			if (mqtt_mpm != NULL) {
				esp_mqtt_client_publish(mqtt_mpm, MQTT_TOPIC2, json_string, 0, 1, 0);
			}
			free(json_string); // Free the string buffer generated by cJSON
		}
		
		// Free the JSON root object to prevent memory leaks
		cJSON_Delete(json_root);

            }
        }
        vTaskDelay(2000 / portTICK_PERIOD_MS);
    }
}

/**
 *                      _          __                  _   _             
 *                     (_)        / _|                | | (_)            
 *      _ __ ___   __ _ _ _ __   | |_ _   _ _ __   ___| |_ _  ___  _ __  
 *     | '_ ` _ \ / _` | | '_ \  |  _| | | | '_ \ / __| __| |/ _ \| '_ \ 
 *     | | | | | | (_| | | | | | | | | |_| | | | | (__| |_| | (_) | | | |
 *     |_| |_| |_|\__,_|_|_| |_| |_|  \__,_|_| |_|\___|\__|_|\___/|_| |_|
 *                                                                       
 *                                                                       
 */
/** Initialize hardware and networking, then start all AQIMON sensor tasks. */
void app_main(void)
{
	
	Init_GPIO();
	UART_init(9600,UART_PARITY_DISABLE,UART_STOP_BITS_1);
    sensirion_i2c_init();
	
	
	ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());	
	wifi_init_sta();
	mqtt_app_start();
	
    xTaskCreate(bsec_task, "bsec_task", 8192, NULL, 10, NULL);
	xTaskCreate(particulate_sensor_task, "particulate_sensor_task", 4096, NULL, 12, NULL);
    xTaskCreate(scd30_task, "scd30_task", 2048, NULL, 5, NULL);
	
}

/*
aqimon/
├── CMakeLists.txt
├── sdkconfig
├── sdkconfig.old
├── components/
│   ├── bsec/                  <-- Vendor BSEC library (unchanged)
│   ├── bme68x/                <-- Isolated BME68x driver
│   │   ├── CMakeLists.txt
│   │   ├── include/
│   │   │   ├── bme68x.h
│   │   │   └── bme68x_defs.h
│   │   └── bme68x.c
│   ├── scd30/                 <-- SCD30 + Sensirion dependencies grouped together
│   │   ├── CMakeLists.txt
│   │   ├── include/
│   │   │   ├── scd30.h
│   │   │   ├── sensirion_common.h
│   │   │   └── sensirion_i2c.h
│   │   ├── scd30.c
│   │   ├── sensirion_common.c
│   │   └── sensirion_i2c.c
│   └── network_utils/         <-- Networking helpers extracted
│       ├── CMakeLists.txt
│       ├── include/
│       │   └── network_utils.h
│       └── network_utils.c
└── main/                      <-- Strictly application logic and orchestration
    ├── CMakeLists.txt
    ├── user_main.c
    ├── bsec_midleware.c
    ├── bsec_midleware.h
    ├── my_data_types.h
    ├── peripheral_drivers.c
    ├── peripheral_drivers.h
    └── component.mk (if using legacy make, or rely on CMake)

*/