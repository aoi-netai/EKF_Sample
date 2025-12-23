#include "AHRS_Attitude_EKF.h"
#include "altitudeKF.h"
#include "sensor.hpp"
#include "Arduino.h"

// Attitude EKF
AHRS_Attitude_EKF* ahrsEKF = nullptr;

// Altitude EKF
altitudeState_t* altitudeEKF = nullptr;

// センサーデータ
Sensor sensor;

// 定数
const float GRAVITY = 9.81f;  // 重力加速度 (m/s^2)
const float LOOP_TIME_S = 0.02f;  // ループ時間 (50 Hz)

// ループカウンタ（デバッグ出力用）
uint32_t atttitude_loop_count = 0;
uint32_t altitude_loop_count = 0;

void AttitudeEKF_update();
void AltitudeEKF_update();

void setup() {

  // 0) シリアル通信の初期化待機など
  delay(1000);

  // 1) センサーの初期化
  uint8_t sensor_status = sensor.begin();

  if(sensor_status != 0){

    Serial.printf("Sensor initialization failed with error code: %d\n", sensor_status);
    while(1);
  }

  // 2) AHRS EKFの設定
  ahrsEKF = new AHRS_Attitude_EKF(GRAVITY, LOOP_TIME_S);

  // 3) AltitudeEKFの設定
  altitudeEKF = new altitudeState_t;

  // 4) 気圧センサーから温度と気圧の初期値を取得(100回実行して平均値を採用)
  float baro_sum = 0.0f;
  float temp_sum = 0.0f;
  const uint16_t CALIBRATION_SAMPLES = 100;

  for(uint16_t i = 0; i < CALIBRATION_SAMPLES; i++) {
    SensorData sensor_data = sensor.getSensorData();
    baro_sum += sensor_data.baro;
    temp_sum += sensor_data.temp;
    delay(10); // サンプリング間隔 10ms
  }

  float baro_avg = baro_sum / CALIBRATION_SAMPLES;
  float temp_avg = temp_sum / CALIBRATION_SAMPLES;

  printf("Calibration complete - Avg Pressure: %.2f hPa, Avg Temperature: %.2f C\n", baro_avg, temp_avg);

  // 5) AltitudeEKFの初期化
  altitudeKF_init(altitudeEKF, baro_avg, temp_avg);
}

void loop() {

  // 現在の時刻を取得
  static unsigned long lastTime = millis();
  unsigned long currentTime = millis();
  bool wait_loop = false;

  // 次のループまで待機
  while(currentTime - lastTime < 20){

    currentTime = millis();
    wait_loop = true;
    
  }

  if(wait_loop == false){

    printf("Loop overrun detected!\n");
  }
  wait_loop = false;
  lastTime = currentTime;

  AttitudeEKF_update();
  //AltitudeEKF_update();
}

void AttitudeEKF_update(){

  // 1) センサーデータの取得
  SensorData sensor_data = sensor.getSensorData();

  // 2) EKF 予測ステップ
  ahrsEKF->prediction();

  // 3) EKF 更新ステップ（センサーデータを使用）
  //　ジャイロ: rad / s、加速度: 正規化済み、磁気センサ: 正規化済み
  ahrsEKF->update_accel(sensor_data.accel[0], sensor_data.accel[1], sensor_data.accel[2]);
  ahrsEKF->update_gyro(sensor_data.gyro[0], sensor_data.gyro[1], sensor_data.gyro[2]);
  ahrsEKF->update_mag(sensor_data.mag_data.x, -sensor_data.mag_data.y, sensor_data.mag_data.z);

  // 4) 推定状態からオイラー角を計算
  ahrsEKF->euler_angles();

  // 5) オイラー角を度単位で取得
  float angle[3] = {0};
  angle[0] = ahrsEKF->Roll * (180.0f / M_PI) -180;   // Roll
  angle[1] = ahrsEKF->Pitch * (180.0f / M_PI);  // Pitch
  angle[2] = ahrsEKF->Yaw * (180.0f / M_PI) + 180;    // Yaw

  // 6) デバッグ出力
  atttitude_loop_count++;
  if(atttitude_loop_count % 10 == 0){

    //printf("Roll: %.2f, Pitch: %.2f, Yaw: %.2f\n", angle[0], angle[1], angle[2]);
  }
}

void AltitudeEKF_update() {

  // 1) センサーデータの取得
  SensorData sensor_data = sensor.getSensorData();

  // 2) 姿勢推定からのオイラー角（ラジアン）
  axis3f_t angles = {
    ahrsEKF->Roll,
    ahrsEKF->Pitch,
    ahrsEKF->Yaw
  };

  // 3) 加速度データ（m/s^2）
  axis3f_t accel = {
    sensor_data.accel[0],
    sensor_data.accel[1],
    sensor_data.accel[2]
  };

  // 4) 気圧センサーの温度（単位確認：℃から K に変換）
  float temp_kelvin = sensor_data.temp + 273.15f;

  // 5) Altitude KF 予測ステップ
  altitudeKF_prediction(altitudeEKF);

  // 6) Altitude KF 更新ステップ（気圧と加速度で更新）
  altitudeKF_updateBaroAccel(altitudeEKF, sensor_data.baro, accel, 0.0f, angles);

  // 7) デバッグ出力
  altitude_loop_count++;
  if(altitude_loop_count % 10 == 0){

    //printf("Altitude: %.2f m, RoC: %.2f m/s, Vertical Accel: %.2f m/s^2\n", altitudeEKF->alt, altitudeEKF->RoC, altitudeEKF->vAcc);
    printf("baro: %.2f hPa, Altitude: %.2f m\n", sensor_data.baro, altitudeEKF->alt);
  }
}