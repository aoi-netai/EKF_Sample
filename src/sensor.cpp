#include "sensor.hpp"
#include <math.h>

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

    // Initialize RLS for magnetometer calibration
    initMagRLS();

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

    // ==========================================//
    // Magnetometer RLS Calibration              //
    // ==========================================//
    printf("Starting magnetometer RLS calibration.\n");
    printf("Please wait for motion detection, then move the sensor around in all directions...\n");
    
    uint32_t last_print_time = millis();
    while (!mag_rls_converged) {
        readMag();
        
        // Print status every 1 second
        uint32_t current_time = millis();
        if (current_time - last_print_time >= 1000) {
            if (!mag_rls_motion_detected) {
                printf("Waiting for motion detection...\n");
            } else {
                printf("mag calibration: samples=%lu, innovation=%.4f\n", 
                       mag_rls_sample_count, mag_rls_last_innovation);
            }
            last_print_time = current_time;
        }
    }
    
    printf("Magnetometer calibration converged!\n");
    printf("Calibration parameters - offsets: [%.4f, %.4f, %.4f], scales: [%.4f, %.4f, %.4f]\n",
           mag_rls_theta[0], mag_rls_theta[1], mag_rls_theta[2],
           mag_rls_theta[3], mag_rls_theta[4], mag_rls_theta[5]);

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

    // Update RLS calibration with raw magnetometer data
    updateMagRLS(sensor_data.mag_data.x, sensor_data.mag_data.y, sensor_data.mag_data.z);

    // Apply RLS-estimated calibration
    float calibrated_x = (sensor_data.mag_data.x - mag_rls_theta[0]) * mag_rls_theta[3];
    float calibrated_y = (sensor_data.mag_data.y - mag_rls_theta[1]) * mag_rls_theta[4];
    float calibrated_z = (sensor_data.mag_data.z - mag_rls_theta[2]) * mag_rls_theta[5];

    sensor_data.mag_data.x = calibrated_x;
    sensor_data.mag_data.y = calibrated_y;
    sensor_data.mag_data.z = calibrated_z;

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

void Sensor::initMagRLS() {
    // Initialize P matrix as identity matrix scaled by initial value
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 6; j++) {
            mag_rls_P[i][j] = (i == j) ? MAG_RLS_INIT_P : 0.0f;
        }
    }
    
    // Initialize theta: [offset_x, offset_y, offset_z, scale_x, scale_y, scale_z]
    mag_rls_theta[0] = 0.0f;
    mag_rls_theta[1] = 0.0f;
    mag_rls_theta[2] = 0.0f;
    mag_rls_theta[3] = 1.0f;
    mag_rls_theta[4] = 1.0f;
    mag_rls_theta[5] = 1.0f;
    
    mag_rls_initialized = true;
}

void Sensor::updateMagRLS(float raw_x, float raw_y, float raw_z) {
    if (!mag_rls_initialized) {
        return;
    }

    // Apply current calibration estimate to get calibrated values
    float cal_x = (raw_x - mag_rls_theta[0]) * mag_rls_theta[3];
    float cal_y = (raw_y - mag_rls_theta[1]) * mag_rls_theta[4];
    float cal_z = (raw_z - mag_rls_theta[2]) * mag_rls_theta[5];

    // Calculate current norm
    float norm_squared = cal_x * cal_x + cal_y * cal_y + cal_z * cal_z;
    float norm = sqrtf(norm_squared);
    
    // Avoid division by zero
    if (norm < 1e-6f) {
        return;
    }

    // Wait for sensor motion before starting RLS learning
    // (to avoid learning when sensor is stationary)
    if (!mag_rls_motion_detected) {
        // The raw norm in uT should be significant (not near zero)
        // When calibrated norm is high, it usually means sensor is being moved
        if (norm > MAG_RLS_MIN_NORM) {
            mag_rls_motion_detected = true;
            printf("Motion detected! Starting magnetometer calibration learning...\n");
        } else {
            // Not moving yet, just track sample count but don't update RLS
            mag_rls_sample_count++;
            return;
        }
    }

    // Observation model: the normalized magnitude should be 1.0
    // Measurement: ||m_cal|| should equal MAG_EXPECTED_NORM
    // Innovation: y = norm - MAG_EXPECTED_NORM
    float innovation = norm - MAG_EXPECTED_NORM;
    
    // Track sample count and innovation for convergence monitoring
    mag_rls_sample_count++;
    mag_rls_last_innovation = fabs(innovation);
    
    // Check convergence after minimum samples collected
    if (mag_rls_sample_count >= MAG_RLS_MIN_SAMPLES) {
        mag_rls_converged = (mag_rls_last_innovation < MAG_RLS_CONVERGENCE_THRESHOLD);
    }

    // Regressor vector h (partial derivatives of ||m_cal|| w.r.t. theta)
    float h[6];
    
    // Partial derivatives w.r.t. offsets: ∂||m_cal||/∂offset_i = -scale_i * m_cal_i / ||m_cal||
    h[0] = -mag_rls_theta[3] * cal_x / norm;
    h[1] = -mag_rls_theta[4] * cal_y / norm;
    h[2] = -mag_rls_theta[5] * cal_z / norm;
    
    // Partial derivatives w.r.t. scales: ∂||m_cal||/∂scale_i = (raw_i - offset_i) * m_cal_i / ||m_cal||
    h[3] = (raw_x - mag_rls_theta[0]) * cal_x / norm;
    h[4] = (raw_y - mag_rls_theta[1]) * cal_y / norm;
    h[5] = (raw_z - mag_rls_theta[2]) * cal_z / norm;

    // RLS update: P = (1/lambda) * (P - (P*h*h'*P) / (lambda + h'*P*h))
    // Kalman gain: K = P*h / (lambda + h'*P*h)
    
    // Calculate h'*P*h
    float hPh = 0.0f;
    for (int i = 0; i < 6; i++) {
        float temp = 0.0f;
        for (int j = 0; j < 6; j++) {
            temp += mag_rls_P[i][j] * h[j];
        }
        hPh += h[i] * temp;
    }

    float denominator = MAG_RLS_LAMBDA + hPh;
    
    // Avoid division by zero
    if (fabs(denominator) < 1e-9f) {
        return;
    }

    // Calculate K = P*h / denominator
    float K[6];
    for (int i = 0; i < 6; i++) {
        float temp = 0.0f;
        for (int j = 0; j < 6; j++) {
            temp += mag_rls_P[i][j] * h[j];
        }
        K[i] = temp / denominator;
    }

    // Update parameters: theta = theta + K * innovation
    for (int i = 0; i < 6; i++) {
        mag_rls_theta[i] += K[i] * innovation;
    }

    // Enforce constraints to prevent divergence
    // Scale factors should be positive
    mag_rls_theta[3] = fmaxf(0.1f, mag_rls_theta[3]);
    mag_rls_theta[4] = fmaxf(0.1f, mag_rls_theta[4]);
    mag_rls_theta[5] = fmaxf(0.1f, mag_rls_theta[5]);

    // Update P matrix: P = (1/lambda) * (P - K*h'*P)
    float temp_P[6][6];
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 6; j++) {
            float khP = 0.0f;
            for (int k = 0; k < 6; k++) {
                khP += K[i] * h[k] * mag_rls_P[k][j];
            }
            temp_P[i][j] = (mag_rls_P[i][j] - khP) / MAG_RLS_LAMBDA;
        }
    }
    
    // Copy updated P back
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 6; j++) {
            mag_rls_P[i][j] = temp_P[i][j];
        }
    }
}