# EKFライブラリのサンプルコード

https://github.com/Tellicious/InertialEstimators

このリポジトリを使った実装サンプルです

## センサーについて

姿勢推定には6軸IMUと3軸磁力計を使用しています
高度推定には気圧センサーと加速度センサーを使用しています

抽象化のためにSensorクラスにすべての実装をまとめていますが、EKFの更新にはfloat型の変数を渡せばよいので
この実装については、環境に応じて自由に変更してください

### 使用センサー
- ICM42688P (6軸IMU)
- BMM350 (3軸磁力計)
- DPS368 (気圧センサー)

## ビルド環境
- vscode + PlatformIO
- ESP32 (Arduino Framework)
- GNU++17(Sensorクラスでstd::optionalを使用しているため)
   - EKFライブラリはC++11以上で動作します
