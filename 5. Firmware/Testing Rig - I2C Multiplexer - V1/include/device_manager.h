/**
 * @file device_manager.h
 * @brief TCA9548A Device Manager
 * @author Sarah Tallack
 * @version 1
 * @date 2025
 * 
 * @details This driver provides a structure for storing a directory of available TCA devices, along with devices connected to each channel
 */

#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H

#include "tca9548a.h" 

// --- Configuration ---
#define MAX_TCA_DEVICES_ON_BUS      8 // Max possible TCA9548A devices (0x70-0x77)
#define MAX_DEVICES_PER_CHANNEL     4 // Max sensors you expect on a single channel

// --- Sensor-Specific Definitions ---

// 1. Enum to identify sensor types
typedef enum {
    SENSOR_TYPE_AS7341,
    SENSOR_TYPE_TMP117, // Example: Temp/Humidity/Pressure
    SENSOR_TYPE_VEML3328  // Example: IMU
} SensorType;

// 2. Forward declare our main structs
struct SensorDevice;
struct TCADevice;

// // 3. Define sensor-specific data structures
// typedef struct {
//     float temperature;
//     float humidity;
//     float pressure;
// } BME280_Data;

// typedef struct {
//     int16_t accel_x, accel_y, accel_z;
//     int16_t gyro_x, gyro_y, gyro_z;
// } MPU6050_Data;


// --- Hierarchical Structures ---

/**
 * @brief Represents a single sensor or I2C device.
 * This is the lowest level in our hierarchy.
 */
typedef struct SensorDevice {
    uint8_t address;          // The 7-bit I2C address of the sensor
    SensorType type;          // The type of sensor
    void* data;               // Pointer to a sensor-specific data struct (e.g., BME280_Data)
    
    // Function pointer for reading data from this specific sensor
    bool (*read_sensor_data)(struct SensorDevice* self); 
    
    bool is_initialized;
} SensorDevice;

/**
 * @brief Represents one of the 8 channels on a TCA9548A.
 */
typedef struct {
    SensorDevice devices[MAX_DEVICES_PER_CHANNEL];
    uint8_t device_count;
} TCAChannel;

/**
 * @brief Represents a single TCA9548A multiplexer device.
 */
typedef struct TCADevice {
    TCA9548A_Handle_t handle; // The driver handle for this specific TCA
    uint8_t address;          // The I2C address of this TCA (0x70-0x77)
    TCAChannel channels[8];   // Array of its 8 channels
} TCADevice;

/**
 * @brief The top-level manager for the entire I2C bus.
 */
typedef struct {
    I2C_HandleTypeDef* hi2c;  // Main I2C bus handle
    TCADevice tca_devices[MAX_TCA_DEVICES_ON_BUS];
    uint8_t tca_count;
} I2CBusManager;


// --- Function Prototypes ---

void DeviceManager_Init(I2CBusManager* manager, I2C_HandleTypeDef* hi2c);
void DeviceManager_ReadAllSensors(I2CBusManager* manager);

#endif // DEVICE_MANAGER_H