/**
 * @file tca9548a.c
 * @brief TCA9548A 8-Channel I2C Switch Driver Implementation for STM32
 * @author Sarah Tallack
 * @version 1.0.0
 * @date 2024
 */

 // In device_manager.c

#include "device_manager.h"
#include <stdio.h>  // For debug prints
#include <stdlib.h> // For malloc

// --- Forward Declarations for Sensor-Specific Functions ---
// static bool read_bme280_data(SensorDevice* sensor);
// static bool read_mpu6050_data(SensorDevice* sensor);
static void register_sensor(SensorDevice* sensor, uint8_t address);

/**
 * @brief Initializes the entire device hierarchy.
 * Discovers TCAs, then discovers sensors on each channel of each TCA.
 */
void DeviceManager_Init(I2CBusManager* manager, I2C_HandleTypeDef* hi2c) {
    if (!manager || !hi2c) return;

    manager->hi2c = hi2c;
    manager->tca_count = 0;

    printf("Starting device discovery...\n");

    // 1. Discover all TCA9548A devices on the main bus
    TCA9548A_DeviceInfo_t tca_info;
    TCA9548A_DetectDevices(hi2c, &tca_info);
    manager->tca_count = tca_info.num_devices;

    if (manager->tca_count == 0) {
        printf("No TCA9548A devices found.\n");
        return;
    }

    printf("Found %d TCA9548A device(s).\n", manager->tca_count);

    // 2. For each TCA found, initialize it and scan its channels
    for (int i = 0; i < manager->tca_count; i++) {
        TCADevice* current_tca = &manager->tca_devices[i];
        current_tca->address = tca_info.addresses[i];

        // Initialize the TCA driver for this specific device
        if (TCA9548A_Init(&current_tca->handle, hi2c, current_tca->address) != TCA9548A_OK) {
            printf("Failed to initialize TCA at 0x%02X\n", current_tca->address);
            continue; // Skip this TCA if it fails to init
        }
        
        printf("Scanning channels for TCA at 0x%02X...\n", current_tca->address);

        // 3. Scan each of the 8 channels on the current TCA
        for (int ch = 0; ch < 8; ch++) {
            current_tca->channels[ch].device_count = 0;
            
            // Switch to the current channel
            TCA9548A_EnableSingleChannel(&current_tca->handle, ch);
            
            // HAL_Delay(5); // Small delay might help bus settle

            // Scan for devices on this now-active channel
            for (uint8_t addr = 0x08; addr < 0x78; addr++) {
                if (HAL_I2C_IsDeviceReady(hi2c, addr << 1, 2, 10) == HAL_OK) {
                    
                    if (current_tca->channels[ch].device_count < MAX_DEVICES_PER_CHANNEL) {
                        SensorDevice* new_sensor = &current_tca->channels[ch].devices[current_tca->channels[ch].device_count];
                        
                        // Register the sensor (identify it, assign functions, etc.)
                        register_sensor(new_sensor, addr);

                        printf("  -> Found device 0x%02X on TCA 0x%02X, Channel %d\n", addr, current_tca->address, ch);
                        
                        current_tca->channels[ch].device_count++;
                    }
                }
            }
        }
        // Disable all channels on the current TCA to leave it in a clean state
        TCA9548A_DisableAllChannels(&current_tca->handle);
    }
    printf("Device discovery complete.\n");
}

/**
 * @brief This function identifies a sensor by its I2C address and populates
 * the SensorDevice struct with the correct type, data structure, and read function.
 */
// static void register_sensor(SensorDevice* sensor, uint8_t address) {
//     sensor->address = address;
//     sensor->is_initialized = false;

//     // Identify sensor by its known default address
//     switch (address) {
//         // case 0x77:
//         //     sensor->type = SENSOR_TYPE_BME280;
//         //     sensor->data = malloc(sizeof(BME280_Data)); // Allocate memory for its data
//         //     sensor->read_sensor_data = read_bme280_data;
//         //     sensor->is_initialized = true;
//         //     break;

//         // case 0x69:
//         //     sensor->type = SENSOR_TYPE_MPU6050;
//         //     sensor->data = malloc(sizeof(MPU6050_Data));
//         //     sensor->read_sensor_data = read_mpu6050_data;
//         //     sensor->is_initialized = true;
//         //     break;

//         default:
//             sensor->type = SENSOR_TYPE_UNKNOWN;
//             sensor->data = NULL;
//             sensor->read_sensor_data = NULL;
//             break;
//     }
// }

/**
 * @brief Iterates through the entire directory and reads data from every registered sensor.
 */
void DeviceManager_ReadAllSensors(I2CBusManager* manager) {
    // Iterate through each TCA multiplexer
    for (int i = 0; i < manager->tca_count; i++) {
        TCADevice* current_tca = &manager->tca_devices[i];

        // Iterate through each channel on the TCA
        for (int ch = 0; ch < 8; ch++) {
            if (current_tca->channels[ch].device_count > 0) {
                
                // --- THIS IS THE CRITICAL STEP ---
                // Select the channel before communicating with devices on it
                TCA9548A_EnableSingleChannel(&current_tca->handle, ch);

                // Iterate through each sensor on the now-active channel
                for (int d = 0; d < current_tca->channels[ch].device_count; d++) {
                    SensorDevice* sensor = &current_tca->channels[ch].devices[d];
                    
                    if (sensor->is_initialized && sensor->read_sensor_data != NULL) {
                        // Call the specific read function for this sensor
                        sensor->read_sensor_data(sensor);
                    }
                }
            }
        }
        // It's good practice to disable all channels when done
        TCA9548A_DisableAllChannels(&current_tca->handle);
    }
}


// --- Placeholder Sensor-Specific Read Functions ---

// static bool read_bme280_data(SensorDevice* sensor) {
//     if (!sensor || !sensor->data) return false;
    
//     // The I2C bus is already switched to the correct channel by the manager
//     printf("Reading BME280 at 0x%02X... ", sensor->address);
    
//     BME280_Data* data = (BME280_Data*)sensor->data;
    
//     // *** YOUR BME280 I2C READ LOGIC GOES HERE ***
//     // Example: hal_status = HAL_I2C_Mem_Read(...)
//     data->temperature = 25.5f; // Placeholder value
//     data->humidity = 45.1f;    // Placeholder value
    
//     printf("Temp: %.2f C\n", data->temperature);
//     return true;
// }

