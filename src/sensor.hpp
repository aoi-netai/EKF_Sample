#ifndef SENSOR_HPP_
#define SENSOR_HPP_

#include <Arduino.h>
#include <Wire.h>
#include <optional>

#include "DFRobot_BMM350.h"
#include "ICM42688P_Wire_I2C.h"
#include "Dps3xx.h"


struct SensorData {
    float accel[3] = {}; // Acceleration data (X, Y, Z) in m/s^2
    float gyro[3] = {};  // Gyroscope data (X, Y, Z) in rad/s
    sBmm350MagData_t mag_data = {}; // Magnetometer data (X, Y, Z) in uT
    float baro = 0.0f;
    float temp = 0.0f;
};

class Sensor {

public:
    Sensor();
    ~Sensor();

    uint8_t begin();
    SensorData getSensorData() { 
        readIMU();
        readMag();
        readBaro();
        return sensor_data; 
    }

private:

    bool readIMU();
    bool readMag();
    bool readBaro();

    SensorData sensor_data;
    TwoWire sensor_i2c{0};
    std::optional<ICM42688P_WIRE_I2C> imu;
    std::optional<DFRobot_BMM350_I2C> bmm350;
    std::optional<Dps3xx> dps3xx;
    
    // Buffers for continuous measurement (same as official example)
    static constexpr uint8_t BUFFER_SIZE = 20;
    float tempBuffer[BUFFER_SIZE] = {0};
    float pressureBuffer[BUFFER_SIZE] = {0};
    
    // RLS calibration parameters for magnetometer
    static constexpr float MAG_RLS_LAMBDA = 0.99f;  // Forgetting factor
    static constexpr float MAG_RLS_INIT_P = 100.0f; // Initial P matrix value
    static constexpr float MAG_EXPECTED_NORM = 1.0f; // Expected normalized magnitude
    static constexpr float MAG_RLS_MIN_NORM = 30.0f; // Minimum norm to start learning (to detect motion)
    static constexpr float MAG_RLS_CONVERGENCE_THRESHOLD = 0.01f; // Convergence threshold for innovation
    static constexpr uint32_t MAG_RLS_MIN_SAMPLES = 500; // Minimum samples before checking convergence
    
    // RLS state: [offset_x, offset_y, offset_z, scale_x, scale_y, scale_z]
    float mag_rls_theta[6] = {0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f};
    float mag_rls_P[6][6] = {};
    bool mag_rls_initialized = false;
    bool mag_rls_motion_detected = false;
    float mag_rls_last_innovation = 1.0f;
    uint32_t mag_rls_sample_count = 0;
    bool mag_rls_converged = false;
    
    void initMagRLS();
    void updateMagRLS(float raw_x, float raw_y, float raw_z);
};
#endif /* SENSOR_HPP_ */