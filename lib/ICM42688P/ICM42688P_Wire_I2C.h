#ifndef INC_ICM42688P_WIRE_I2C_H_
#define INC_ICM42688P_WIRE_I2C_H_


#ifndef USE_HAL_DRIVER
#include "ICM42688P.h"
#include <Wire.h>

class ICM42688P_WIRE_I2C: public ICM42688P{

	public:

		ICM42688P_WIRE_I2C(TwoWire &bus);

	private:

		void Write(ICM42688P::BANK0 reg_addr, uint8_t* TxBuffer, uint8_t Len);
		void Read(ICM42688P::BANK0 reg_addr, uint8_t* RxBuffer, uint8_t Len);

		TwoWire &i2c_bus;
		uint8_t i2c_addr = 0x69;

    	uint8_t single_byte = 1;
};
#endif /* USE_HAL_DRIVER */
#endif /* INC_ICM42688P_WIRE_I2C_H_ */