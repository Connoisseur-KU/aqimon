#include "mpmcs10.h"


void parse_mpm10_frame(const uint8_t *data, mpm10_data_t *sensor_data) {
    // Reset flags
    sensor_data->error = MPM_NO_ERROR;

    // Frame synchronization check
    if (data[0] != 0x42 || data[1] != 0x4D) {
        sensor_data->error = MPM_INVALID_FR_HEADER;
        return;
    }

    // Checksum verification
    uint16_t calculated_checksum = 0;
    for (int i = 0; i < 30; i++) {
        calculated_checksum += data[i];
    }
    
    uint16_t received_checksum = (data[30] << 8) | data[31];
    if (calculated_checksum != received_checksum) {
        sensor_data->error = MPM_CHECKSUM_MISMATCH;
        return;
    }

    // Populate struct with standard units (ug/m3 and particle counts)
    sensor_data->pm1_0_standard = (data[4] << 8) | data[5];
    sensor_data->pm2_5_standard = (data[6] << 8) | data[7];
    sensor_data->pm_10_standard = (data[8] << 8) | data[9];
    
    sensor_data->pm1_0_atmospheric = (data[10] << 8) | data[11];
    sensor_data->pm2_5_atmospheric = (data[12] << 8) | data[13];
    sensor_data->pm10_atmospheric = (data[14] << 8) | data[15];
    
    sensor_data->particles_0_3um = (data[16] << 8) | data[17];
    sensor_data->particles_0_5um = (data[18] << 8) | data[19];
    sensor_data->particles_1_0um = (data[20] << 8) | data[21];
    sensor_data->particles_2_5um = (data[22] << 8) | data[23];
    sensor_data->particles_5_0um = (data[24] << 8) | data[25];
    sensor_data->particles_10um = (data[26] << 8) | data[27];
    
    sensor_data->error = MPM_NO_ERROR;

}