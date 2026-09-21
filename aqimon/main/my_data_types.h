#ifndef INC_MY_DATA_TYPES_H_
#define INC_MY_DATA_TYPES_H_


//BME Gas sensor data
typedef struct {
	float bsec_iaq;
	float bsec_stciaq;
	float bsec_co2;
	float bsec_voc;
	float bsec_tempCm;
	float bsec_patm;
	float bsec_humdCm;
	float bsec_GResRaw;
	uint8_t bsec_stbStat;
	uint8_t bsec_runStat;
	uint8_t iaq_accuracy;

} bme688_data_t;


typedef enum{
	BSEC3V3_3S04D = 1,
	BSEC3V3_3S28D = 2,
	BSEC3V3_3HS04D = 3,
	BSEC3V3_3HS28D = 4,

} bsec_calibration_settings_t;


// typedef enum{
	// BME_GET_CONF_FAIL = 1,
	// BME_SET_CONF_FAIL = 2,
	// BME_SET_HTR_CONF_FAIL = 3,
	// BME_SET_OP_MODE_FAIL = 4,
	// BME_INIT_FAIL = 5,
	// BSEC_INIT_FAIL =6,
	// BSEC_SET_CONF_FAIL = 7,
	// BSEC_UP_SUB_FAIL = 8,
	// MPM_BUF_OVERFLOW = 9,
	// MPM_PARITY_ERROR = 10
	// MPM_INVALID_FR_HEADER = 11,
	// MPM_CHECKSUM_MISMATCH = 12,
	// MPM_NO_ERROR = 13,
	// BROKER_URL_MISMATCH = 14,
	// WIFI_DISCONNECTED = 15,
	// WIFI_INIT_STA_FINISHED = 16,
	// CONNECTED_TO_AP = 17, 
	// CONNECT_TO_SSID_FAIL = 18 

// } status_codes_t;

#define BME_GET_CONF_FAIL 	 1
#define BME_SET_CONF_FAIL 	 2
#define BME_SET_HTR_CONF_FAIL 	 3
#define BME_SET_OP_MODE_FAIL 	 4
#define BME_INIT_FAIL 	 5
#define BSEC_INIT_FAIL 	6
#define BSEC_SET_CONF_FAIL 	 7
#define BSEC_UP_SUB_FAIL 	 8
#define MPM_BUF_OVERFLOW 	 9
#define MPM_PARITY_ERROR 	 10
#define MPM_INVALID_FR_HEADER 	 11
#define MPM_CHECKSUM_MISMATCH 	 12
#define MPM_NO_ERROR 	 13
#define BROKER_URL_MISMATCH 	 14
#define WIFI_DISCONNECTED 	 15
#define WIFI_INIT_STA_FINISHED 	 16
#define CONNECTED_TO_AP 	 17 
#define CONNECT_TO_SSID_FAIL 	 18 


//Particulate senseor data
typedef struct {
    uint16_t pm1_0_standard;
    uint16_t pm2_5_standard;
    uint16_t pm_10_standard;
    uint16_t pm1_0_atmospheric;
    uint16_t pm2_5_atmospheric;
    uint16_t pm10_atmospheric;
    uint16_t particles_0_3um;
    uint16_t particles_0_5um;
    uint16_t particles_1_0um;
    uint16_t particles_2_5um;
    uint16_t particles_5_0um;
    uint16_t particles_10um;
    uint8_t error;
} mpm10_data_t;




#endif /* INC_MY_DATA_TYPES_H_ */