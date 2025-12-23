#ifndef USE_HAL_DRIVER
#include "ICM42688P_WIRE_I2C.h"

ICM42688P_WIRE_I2C::ICM42688P_WIRE_I2C(TwoWire &bus) : i2c_bus(bus) {

	// i2c_bus は初期化リストで初期化済み
}

void ICM42688P_WIRE_I2C::Write(ICM42688P::BANK0 reg_addr, uint8_t* tx_buffer, uint8_t len){

  //読み取り回数分繰り返す
  for(uint8_t i=0; i<len; i++){

    //デバイス選択
    i2c_bus.beginTransmission(i2c_addr);  

    //レジスタアドレス
    i2c_bus.write((uint8_t)reg_addr + i);

    //値の書き込み 
    i2c_bus.write(tx_buffer[i]);

    //送信の終了
    i2c_bus.endTransmission();
  }
}

void ICM42688P_WIRE_I2C::Read(ICM42688P::BANK0 reg_addr, uint8_t* rx_buffer, uint8_t len){

  //読み取り回数分繰り返す
  for(uint8_t i=0; i<len; i++){

    //デバイス選択
    i2c_bus.beginTransmission(i2c_addr);

    //レジスタアドレス
    i2c_bus.write((uint8_t)reg_addr + i);

    //通信継続
    i2c_bus.endTransmission(false);

    //データの取得
    i2c_bus.requestFrom(i2c_addr, single_byte);

    //データの読み取り
    rx_buffer[i] = i2c_bus.read();
  }
}
#endif