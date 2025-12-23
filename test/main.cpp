#include <Dps3xx.h>
/**
 * @details This example shows how to read several results for the temperature
 *          and the pressure from the DPS3xx buffer. The DPS3xx can hold up
 *          to 32 value inside the buffer. If this value is reach no further
 *          values are stored. 
 */


// Dps3xx Object
Dps3xx Dps3xxPressureSensor = Dps3xx();

void setup()
{

  /*
   * Call begin to initialize Dps3xxPressureSensor
   * The parameter 0x76 is the bus address. The default address is 0x77
   * and does not need to be given. Dps3xxPressureSensor.begin(Wire, 0x76);
   * Use the line below instead to use the default I2C address.
   */

  Wire.begin(14, 21, 100000); // SDA, SCL, frequency
  Dps3xxPressureSensor.begin(Wire);

  /*
   * temperature measure rate (value from 0 to 7)
   * 2^temp_mr temperature measurement results per second
   */
  int16_t temp_mr = 2;

  /*
   * temperature oversampling rate (value from 0 to 7)
   * 2^temp_osr internal temperature measurements per result
   * A higher value increases precision
   */
  int16_t temp_osr = 2;
 
  /*
   * pressure measure rate (value from 0 to 7)
   * 2^prs_mr pressure measurement results per second
   */
  int16_t prs_mr = 2;

  /*
   * pressure oversampling rate (value from 0 to 7)
   * 2^prs_osr internal pressure measurements per result
   * A higher value increases precision
   */
  int16_t prs_osr = 2;

  /*
   * startMeasureBothCont enables background mode
   * temperature and pressure ar measured automatically
   * High precision and hgh measure rates at the same time are not available.
   * Consult Datasheet (or trial and error) for more information
   */
  int16_t ret = Dps3xxPressureSensor.startMeasureBothCont(temp_mr, temp_osr, prs_mr, prs_osr);
  /*
   * Use one of the commented lines below instead to measure only temperature or pressure
   * int16_t ret = Dps3xxPressureSensor.startMeasureTempCont(temp_mr, temp_osr);
   * int16_t ret = Dps3xxPressureSensor.startMeasurePressureCont(prs_mr, prs_osr);
   */

  if (ret != 0)
  {
    printf("Init FAILED! ret = %d\n", ret);
  }
  else
  {
    printf("Init complete!\n");
  }
}

void loop()
{
  uint8_t pressureCount = 20;
  float pressure[pressureCount];
  uint8_t temperatureCount = 20;
  float temperature[temperatureCount];

  /*
   * This function writes the results of continuous measurements to the arrays given as parameters
   * The parameters temperatureCount and pressureCount should hold the sizes of the arrays temperature and pressure when the function is called
   * After the end of the function, temperatureCount and pressureCount hold the numbers of values written to the arrays
   * Note: The Dps3xx cannot save more than 32 results. When its result buffer is full, it won't save any new measurement results
   */
  int16_t ret = Dps3xxPressureSensor.getContResults(temperature, temperatureCount, pressure, pressureCount);

  if (ret != 0)
  {
    printf("\n\n");
    printf("FAIL! ret = %d\n", ret);
  }
  else
  {
    printf("\n\n");
    printf("%d temperature values found: \n", temperatureCount);
    for (int16_t i = 0; i < temperatureCount; i++)
    {
      printf("%f degrees of Celsius\n", temperature[i]);
    }

    printf("\n");
    printf("%d pressure values found: \n", pressureCount);
    for (int16_t i = 0; i < pressureCount; i++)
    {
      printf("%f Pascal\n", pressure[i]);
    }
  }

  // Wait some time, so that the Dps3xx can refill its buffer
  delay(10000);
}