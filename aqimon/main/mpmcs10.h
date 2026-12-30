#ifndef INC_MPMCS10_H_
#define INC_MPMCS10_H_

// #include "freertos/queue.h"
// #include "driver/uart.h"
#include "peripheral_drivers.h"
#include "my_data_types.h"


#define MPM_UART_NUM UART_NUM_0
#define BUF_SIZE (1024)
#define MPM10_FRAME_LEN 32

// 



/* ---------------------------------------------------------------------- */
/* Initialize hardware UART                                               */
/* ---------------------------------------------------------------------- */

// uint8_t UART_init(uint16_t bdrate, bool prt, uint8_t stbits){
	// // Configure UART for MPM10 Sensor: 9600 bps, 8N1
    // uart_config_t uart_config = {
        // .baud_rate = bdrate,
        // .data_bits = UART_DATA_8_BITS,
        // .parity = prt,
        // .stop_bits = stbits,
        // .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
    // };
    // uart_param_config(MPM_UART_NUM, &uart_config);

    // uart_driver_install(MPM_UART_NUM, BUF_SIZE * 2, BUF_SIZE * 2, 100, &uart0_queue, 0);
	// return(0);
// }


/**
 *      __  __ ___ __  __   _  _     _               
 *     |  \/  | _ \  \/  | | || |___| |_ __  ___ _ _ 
 *     | |\/| |  _/ |\/| | | __ / -_) | '_ \/ -_) '_|
 *     |_|  |_|_| |_|  |_| |_||_\___|_| .__/\___|_|  
 *                                    |_|            
 */
// static QueueHandle_t uart0_queue;

/** Validate an MPM10 frame and populate its particulate measurement values. */
void parse_mpm10_frame(const uint8_t *data, mpm10_data_t *sensor_data);

#endif /* INC_MPMCS10_H_ */