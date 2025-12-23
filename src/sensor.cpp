#include "sensor.hpp"

Sensor::Sensor() {
    
    sensor_i2c.begin(14, 21, 400000); // SDA, SCL, frequency
}

Sensor::~Sensor() {

}

uint8_t Sensor::begin() {

    imu.emplace(sensor_i2c);
    bmm350.emplace(&sensor_i2c, 0x14);
    dps3xx.emplace();

    printf("Sensor object created.\n");

    // ==========================================//
    // ICM42688の初期化                           //
    // ==========================================//

    if(imu.has_value() == false || bmm350.has_value() == false) {

        return 1;
    }

    if(imu->Connection() != 0){

        return 2;
    }

    imu->AccelConfig(ICM42688P::ACCEL_Mode::LowNoize, ICM42688P::ACCEL_SCALE::SCALE02g, ICM42688P::ACCEL_ODR::ODR01000hz, ICM42688P::ACCEL_DLPF::ODR40);
    imu->GyroConfig(ICM42688P::GYRO_MODE::LowNoize, ICM42688P::GYRO_SCALE::Dps1000, ICM42688P::GYRO_ODR::ODR01000hz, ICM42688P::GYRO_DLPF::ODR40);

    imu->Calibration(500);

    // ==========================================//
    // BMM350の初期化                             //
    // ==========================================//

    if(bmm350->begin() != 0){

        return 3;
    }

    bmm350->setOperationMode(eBmm350NormalMode);
    bmm350->setPresetMode(BMM350_PRESETMODE_REGULAR);
    bmm350->setRate(BMM350_ODR_400HZ);
    bmm350->setMeasurementXYZ(BMM350_X_EN, BMM350_Y_EN, BMM350_Z_EN);

    // ==========================================//
    // DPS368の初期化                            //
    // ==========================================//

    if(dps3xx.has_value() == false) {

        return 4;
    }

    dps3xx->begin(sensor_i2c, 0x77);
    
    int16_t ret = dps3xx->startMeasureBothCont(7, 0, 7, 0);
    
    if (ret != 0) {

        return 5;
    }

    printf("Sensor initialization completed.\n");

    return 0;
}

// accel m/s^2, gyro rad/s
bool Sensor::readIMU() {

    float raw_accel[3];
    float raw_gyro[3];
    
    if(imu.has_value() == false) {

        return false;
    }

    if(imu->GetData(raw_accel, raw_gyro) != 0){

        return false;
    }

    sensor_data.accel[0] = raw_accel[0];
    sensor_data.accel[1] = raw_accel[1];
    sensor_data.accel[2] = raw_accel[2];

    // Normalize accelerometer data
    float accel_norm = sqrtf(sensor_data.accel[0] * sensor_data.accel[0] + 
                             sensor_data.accel[1] * sensor_data.accel[1] + 
                             sensor_data.accel[2] * sensor_data.accel[2]);
    if (accel_norm > 0.0f) {
        sensor_data.accel[0] /= accel_norm;
        sensor_data.accel[1] /= accel_norm;
        sensor_data.accel[2] /= accel_norm;
    }

    sensor_data.gyro[0] = raw_gyro[0] * (M_PI / 180.0f);
    sensor_data.gyro[1] = raw_gyro[1] * (M_PI / 180.0f);
    sensor_data.gyro[2] = raw_gyro[2] * (M_PI / 180.0f);

    return true;
}

bool Sensor::readMag() {

    if(bmm350.has_value() == false) {

        return false;
    }

    sensor_data.mag_data = bmm350->getGeomagneticData();

    constexpr float mag_offset_x = -8.3296f;
    constexpr float mag_offset_y = 19.1883f;
    constexpr float mag_offset_z = -2.5716f;
    constexpr float mag_scale_x = 0.9844f;
    constexpr float mag_scale_y = 0.8318f;
    constexpr float mag_scale_z = 1.0000f;

    sensor_data.mag_data.x = (sensor_data.mag_data.x - mag_offset_x) * mag_scale_x;
    sensor_data.mag_data.y = (sensor_data.mag_data.y - mag_offset_y) * mag_scale_y;
    sensor_data.mag_data.z = (sensor_data.mag_data.z - mag_offset_z) * mag_scale_z;

    // Normalize magnetometer data
    float mag_norm = sqrtf(sensor_data.mag_data.x * sensor_data.mag_data.x + 
                           sensor_data.mag_data.y * sensor_data.mag_data.y + 
                           sensor_data.mag_data.z * sensor_data.mag_data.z);
    if (mag_norm > 0.0f) {
        sensor_data.mag_data.x /= mag_norm;
        sensor_data.mag_data.y /= mag_norm;
        sensor_data.mag_data.z /= mag_norm;
    }

    return true;
}

bool Sensor::readBaro() {

    if(dps3xx.has_value() == false) {

        return false;
    }
    
    uint8_t tempCount = BUFFER_SIZE;
    uint8_t pressureCount = BUFFER_SIZE;
    
    int16_t ret = dps3xx->getContResults(tempBuffer, tempCount, pressureBuffer, pressureCount);
    
    if (ret == 0) {

        if (tempCount > 0) {

            sensor_data.temp = tempBuffer[tempCount - 1];
        }
        if (pressureCount > 0) {
            
            sensor_data.baro = pressureBuffer[pressureCount - 1] / 100.0f;
        }
    }

    return true;
}