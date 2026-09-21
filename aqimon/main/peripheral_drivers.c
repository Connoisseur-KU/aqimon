#include "peripheral_drivers.h"

static QueueHandle_t uart0_queue;


void Init_GPIO(void){
	
	
    // Configure Outputs
    gpio_config_t output_conf = {
        .pin_bit_mask = (1ULL << NETWORK_ST) | (1ULL << SENSORS_ST),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&output_conf);
	
    // Configure Inputs
    gpio_config_t input_conf = {
        .pin_bit_mask = (1ULL << CONF_BUTTON_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_POSEDGE
    };
    gpio_config(&input_conf);

		
}

void blinkLED(uint8_t led, uint8_t n_times, uint16_t on_milis, uint16_t off_milis){
	
	for(int i = 0; i < n_times; i++){
		
		gpio_set_level(led, 1);
		vTaskDelay(on_milis / portTICK_PERIOD_MS);
		gpio_set_level(led, 0);
		vTaskDelay(off_milis / portTICK_PERIOD_MS);				
	}
}


/* ---------------------------------------------------------------------- */
/* Initialize hardware UART                                               */
/* ---------------------------------------------------------------------- */

uint8_t UART_init(uint16_t bdrate, bool prt, uint8_t stbits){
	// Configure UART for MPM10 Sensor: 9600 bps, 8N1
    uart_config_t uart_config = {
        .baud_rate = bdrate,
        .data_bits = UART_DATA_8_BITS,
        .parity = prt,
        .stop_bits = stbits,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
    };
    uart_param_config(MPM_UART_NUM, &uart_config);

    uart_driver_install(MPM_UART_NUM, BUF_SIZE * 2, BUF_SIZE * 2, 100, &uart0_queue, 0);
	return(0);
}


/* ---------------------------------------------------------------------- */
/* I2C read/write helpers                                                 */
/* ---------------------------------------------------------------------- */

esp_err_t i2c_master_init(void)
{
    i2c_config_t conf;
    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = I2C_MASTER_SDA_IO;
    conf.sda_pullup_en = 1;
    conf.scl_io_num = I2C_MASTER_SCL_IO;
    conf.scl_pullup_en = 1;
    conf.clk_stretch_tick = 300;

    ESP_ERROR_CHECK(i2c_driver_install(I2C_PORT_NUM, conf.mode));
    ESP_ERROR_CHECK(i2c_param_config(I2C_PORT_NUM, &conf));
    return ESP_OK;
}

esp_err_t i2c_write_bytes(uint8_t dev_addr, uint8_t reg_addr,
                                  const uint8_t *data, size_t len)
{
    int ret;
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (dev_addr << 1) | I2C_MASTER_WRITE, ACK_CHECK_EN);
    i2c_master_write_byte(cmd, reg_addr, ACK_CHECK_EN);
    i2c_master_write(cmd, (uint8_t *)data, len, ACK_CHECK_EN);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(I2C_PORT_NUM, cmd, 1000 / portTICK_RATE_MS);
    i2c_cmd_link_delete(cmd);
    return ret;
}

esp_err_t i2c_read_bytes(uint8_t dev_addr, uint8_t reg_addr,
                                 uint8_t *data, size_t len)
{
    int ret;
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (dev_addr << 1) | I2C_MASTER_WRITE, ACK_CHECK_EN);
    i2c_master_write_byte(cmd, reg_addr, ACK_CHECK_EN);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(I2C_PORT_NUM, cmd, 1000 / portTICK_RATE_MS);
    i2c_cmd_link_delete(cmd);
    if (ret != ESP_OK) {
        return ret;
    }

    cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (dev_addr << 1) | I2C_MASTER_READ, ACK_CHECK_EN);
    i2c_master_read(cmd, data, len, LAST_NACK_VAL);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(I2C_PORT_NUM, cmd, 1000 / portTICK_RATE_MS);
    i2c_cmd_link_delete(cmd);

    return ret;
}

/* ---------------------------------------------------------------------- */
/* Status LED flashing pattern                                            */
/* ---------------------------------------------------------------------- */

void code_flasher(uint16_t err_code){
	
	switch(err_code){
		
		case BME_GET_CONF_FAIL:
		case BME_SET_CONF_FAIL:
		case BME_SET_HTR_CONF_FAIL:
		case BME_SET_OP_MODE_FAIL:
		case BME_INIT_FAIL:
		blinkLED(SENSORS_ST,2,500,200);
		//if softAP, print debug message to webpage		
		break;
		
		case BSEC_INIT_FAIL:
		case BSEC_SET_CONF_FAIL:
		case BSEC_UP_SUB_FAIL:
		blinkLED(SENSORS_ST,3,200,700);
		//if softAP, print debug message to webpage
		break;
		
		case MPM_BUF_OVERFLOW:
		case MPM_INVALID_FR_HEADER:
		case MPM_CHECKSUM_MISMATCH:
		blinkLED(SENSORS_ST,4,100,700);
		//if softAP, print debug message to webpage
		break;
		
		case BROKER_URL_MISMATCH:
		case WIFI_DISCONNECTED:
		case CONNECT_TO_SSID_FAIL:
		blinkLED(NETWORK_ST,1,100,700);
		break;
		
		case WIFI_INIT_STA_FINISHED:
		case CONNECTED_TO_AP:
		blinkLED(NETWORK_ST,3,100,700);
		break;
		
		default:
		break;
		
	}
	
}
