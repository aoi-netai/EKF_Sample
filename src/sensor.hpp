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
};
#endif /* SENSOR_HPP_ */