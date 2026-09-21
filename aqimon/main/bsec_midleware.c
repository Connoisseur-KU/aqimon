#include "bsec_midleware.h"
#include "peripheral_drivers.h"

#ifdef DEBUG_BME
static const char *TAG = "BME68x_LOG";
#endif



/**
 *      ___ __  __ ___  __  ___         _   ___ ___    __ __    ___ ___ ___ ___ 
 *     | _ )  \/  | __|/ / ( _ )_ __   /_\ | _ \_ _|  / /_\ \  | _ ) __| __/ __|
 *     | _ \ |\/| | _|/ _ \/ _ \ \ /  / _ \|  _/| |  < <___> > | _ \__ \ _| (__ 
 *     |___/_|  |_|___\___/\___/_\_\ /_/ \_\_| |___|  \_\ /_/  |___/___/___\___|
 *                                                                              
 */

BME68X_INTF_RET_TYPE bme68x_i2c_read(uint8_t reg_addr, uint8_t *reg_data,
                                             uint32_t length, void *intf_ptr)
{
    uint8_t dev_addr = *(uint8_t *)intf_ptr;
    return (i2c_read_bytes(dev_addr, reg_addr, reg_data, length) == ESP_OK)
           ? BME68X_OK : BME68X_E_COM_FAIL;
}

BME68X_INTF_RET_TYPE bme68x_i2c_write(uint8_t reg_addr, const uint8_t *reg_data,
                                              uint32_t length, void *intf_ptr)
{
    uint8_t dev_addr = *(uint8_t *)intf_ptr;
    return (i2c_write_bytes(dev_addr, reg_addr, reg_data, length) == ESP_OK)
           ? BME68X_OK : BME68X_E_COM_FAIL;
}

void bme68x_delay_us(uint32_t period, void *intf_ptr)
{
    (void)intf_ptr;
    uint32_t ms = period / 1000;
    if (ms == 0) {
        ms = 1;
    }
    uint32_t ticks = ms / portTICK_RATE_MS;
    vTaskDelay(ticks == 0 ? 1 : ticks);
}

/* Monotonic timestamp in nanoseconds, as BSEC expects. */
int64_t get_timestamp_ns(void)
{
    return (int64_t)esp_timer_get_time() * INT64_C(1000);
}



/* ---------------------------------------------------------------------- */
/*
 *      ___ ___ ___ ___    __ __    _               __  ___            _          
 *     | _ ) __| __/ __|  / /_\ \  | |__ _ __  ___ / / ( _ )_ __  __ _| |_  _ ___ 
 *     | _ \__ \ _| (__  < <___> > | '_ \ '  \/ -_) _ \/ _ \ \ / / _` | | || / -_)
 *     |___/___/___\___|  \_\ /_/  |_.__/_|_|_\___\___/\___/_\_\ \__, |_|\_,_\___|
 *                                                               |___/            
 *
 * ---------------------------------------------------------------------- */

/* Populate one bsec_input_t entry. signal_dimensions must be 1 per
 * bsec_datatypes.h ("reserved for future use, shall be set to 1"). */
static inline void bsec_fill_input(bsec_input_t *in, uint8_t sensor_id,
                                    float signal, int64_t time_stamp)
{
    in->sensor_id = sensor_id;
    in->signal = signal;
    in->time_stamp = time_stamp;
    in->signal_dimensions = 1;
}


/* Apply BSEC's requested sensor settings to the bme68x driver and take one
 * forced-mode reading. Returns true and fills *data if a reading was taken. */
bool bme68x_apply_settings_and_measure(struct bme68x_dev *bme,
                                               const bsec_bme_settings_t *settings,
                                               struct bme68x_data *data)
{
    struct bme68x_conf conf;
    struct bme68x_heatr_conf heatr_conf;
    int8_t rslt;
    uint8_t n_fields;
    uint32_t del_period;

    rslt = bme68x_get_conf(&conf, bme);
    if (rslt != BME68X_OK) {
#ifdef DEBUG_BME
        ESP_LOGE(TAG, "bme68x_get_conf failed: %d", rslt);
#endif        
        return false;
    }

    conf.os_temp = settings->temperature_oversampling;
    conf.os_pres = settings->pressure_oversampling;
    conf.os_hum  = settings->humidity_oversampling;
    conf.filter  = BME68X_FILTER_OFF;
    conf.odr     = BME68X_ODR_NONE;

    rslt = bme68x_set_conf(&conf, bme);
    if (rslt != BME68X_OK) {
#ifdef DEBUG_BME
        ESP_LOGE(TAG, "bme68x_set_conf failed: %d", rslt);
#endif        
        return false;
    }

    heatr_conf.enable    = settings->run_gas ? BME68X_ENABLE : BME68X_DISABLE;
    heatr_conf.heatr_temp = settings->heater_temperature;
    heatr_conf.heatr_dur  = settings->heater_duration;

    rslt = bme68x_set_heatr_conf(BME68X_FORCED_MODE, &heatr_conf, bme);
    if (rslt != BME68X_OK) {
#ifdef DEBUG_BME
        ESP_LOGE(TAG, "bme68x_set_heatr_conf failed: %d", rslt);
#endif        
        return false;
    }

    rslt = bme68x_set_op_mode(BME68X_FORCED_MODE, bme);
    if (rslt != BME68X_OK) {
#ifdef DEBUG_BME
        ESP_LOGE(TAG, "bme68x_set_op_mode failed: %d", rslt);
#endif        
        return false;
    }

    del_period = bme68x_get_meas_dur(BME68X_FORCED_MODE, &conf, bme)
                 + ((uint32_t)heatr_conf.heatr_dur * 1000);
    bme->delay_us(del_period, bme->intf_ptr);

    rslt = bme68x_get_data(BME68X_FORCED_MODE, data, &n_fields, bme);
    if (rslt != BME68X_OK || n_fields == 0) {
#ifdef DEBUG_BME
        ESP_LOGW(TAG, "bme68x_get_data: rslt=%d n_fields=%d", rslt, n_fields);
#endif        
        return false;
    }

    return true;
}


/* Feed one bme68x reading into BSEC and print whatever outputs come back. */
void bsec_process_data(void *bsec_inst, int64_t currTimeNs,
                               const bsec_bme_settings_t *settings,
                               const struct bme68x_data *data,
							   bme688_data_t *bme_sensor_output)
{
    bsec_input_t inputs[BSEC_MAX_PHYSICAL_SENSOR];
    uint8_t n_input = 0;
    bsec_output_t outputs[BSEC_NUMBER_OUTPUTS];
    uint8_t n_output = BSEC_NUMBER_OUTPUTS;
    bsec_library_return_t bsec_status;

    if (settings->process_data & BSEC_PROCESS_TEMPERATURE) {
#ifdef BME68X_USE_FPU
        float temp_c = data->temperature;
#else
        float temp_c = data->temperature / 100.0f;
#endif
        bsec_fill_input(&inputs[n_input++], BSEC_INPUT_TEMPERATURE, temp_c, currTimeNs);

        /* Heat-source compensation input; 0 if you have no external heat
         * source offset to declare (e.g. self-heating from a nearby MCU). */
        bsec_fill_input(&inputs[n_input++], BSEC_INPUT_HEATSOURCE, 0.0f, currTimeNs);
    }

    if (settings->process_data & BSEC_PROCESS_HUMIDITY) {
#ifdef BME68X_USE_FPU
        float hum_pct = data->humidity;
#else
        float hum_pct = data->humidity / 1000.0f;
#endif
        bsec_fill_input(&inputs[n_input++], BSEC_INPUT_HUMIDITY, hum_pct, currTimeNs);
    }

    if (settings->process_data & BSEC_PROCESS_PRESSURE) {
#ifdef BME68X_USE_FPU
        float pres_pa = data->pressure;
#else
        float pres_pa = (float)data->pressure;
#endif
        bsec_fill_input(&inputs[n_input++], BSEC_INPUT_PRESSURE, pres_pa, currTimeNs);
    }

    if ((settings->process_data & BSEC_PROCESS_GAS) &&
        (data->status & BME68X_GASM_VALID_MSK)) {
#ifdef BME68X_USE_FPU
        float gas_ohm = data->gas_resistance;
#else
        float gas_ohm = (float)data->gas_resistance;
#endif
        bsec_fill_input(&inputs[n_input++], BSEC_INPUT_GASRESISTOR, gas_ohm, currTimeNs);
    }

    if (n_input == 0) {
        return;
    }

    memset(outputs, 0, sizeof(outputs));
    bsec_status = bsec_do_steps(bsec_inst, inputs, n_input, outputs, &n_output);

    if (bsec_status != BSEC_OK) {
#ifdef DEBUG_BME
        ESP_LOGW(TAG, "bsec_do_steps returned %d", (int)bsec_status);
#endif
        return;
    }

    if (n_output == 0) {
        return;
    }


    for (uint8_t i = 0; i < n_output; i++) {
        switch (outputs[i].sensor_id) {
            case BSEC_OUTPUT_IAQ:
				bme_sensor_output->iaq_accuracy = outputs[i].accuracy;
				bme_sensor_output->bsec_iaq = outputs[i].signal;
                break;
				
            case BSEC_OUTPUT_STATIC_IAQ:
                bme_sensor_output->bsec_stciaq = outputs[i].signal;
                break;
				
            case BSEC_OUTPUT_CO2_EQUIVALENT:
                bme_sensor_output->bsec_co2 = outputs[i].signal;
                break;
				
            case BSEC_OUTPUT_BREATH_VOC_EQUIVALENT:
                bme_sensor_output->bsec_voc = outputs[i].signal;
                break;
            
			case BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_TEMPERATURE:
                bme_sensor_output->bsec_tempCm = outputs[i].signal;
                break;
				
            case BSEC_OUTPUT_RAW_PRESSURE:
                bme_sensor_output->bsec_patm = (outputs[i].signal / 100.0f);
                break;
				
            case BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_HUMIDITY:
                bme_sensor_output->bsec_humdCm = outputs[i].signal;
                break;
				
            case BSEC_OUTPUT_RAW_GAS:
                bme_sensor_output->bsec_GResRaw = outputs[i].signal;
                break;
				
            case BSEC_OUTPUT_STABILIZATION_STATUS:
                bme_sensor_output->bsec_stbStat = (uint8_t) outputs[i].signal;
                break;
				
            case BSEC_OUTPUT_RUN_IN_STATUS:
                bme_sensor_output->bsec_runStat = (uint8_t) outputs[i].signal;
                break;
				
            default:
                break;
        }
    }

}