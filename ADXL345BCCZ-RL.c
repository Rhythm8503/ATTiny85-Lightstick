/******************************************************************
                       || ADXL345 Header||
******************************************************************/

#include "ADXL345.h"

/******************************************************************
                       || ADXL Variables||
******************************************************************/

int16_t ax, ay, az;

/******************************************************************
                       || ADXL Functions||
******************************************************************/

void init_ADXL345() {
  i2c_write(ADXL345_DEFAULT_ADDRESS, ADXL345_REG_POWER_CTL, 0x08);
  /* Ref ADXL345 Manual 12 of 36, Theory of Operation */
}

void ADXL345_range(uint8_t range) {
  uint8_t format;
  i2c_read(ADXL345_DEFAULT_ADDRESS, ADXL345_REG_DATA_FORMAT, format, 1);

  format &= ~0x0F;  /* clear D3 to D0 */
  format |= range;  /* Set the range bits D1 and D0 */
  format |= 0x08;   /* Set the Full Resolution Mode -> 1000 */

  i2c_write(ADXL345_DEFAULT_ADDRESS, ADXL345_REG_DATA_FORMAT, format);
}

void ADXL345_datarate(uint8_t FREQ) {
  i2c_write(ADXL345_DEFAULT_ADDRESS, ADXL345_REG_BW_RATE, FREQ);
}

void ADXL345_read(void) {
  uint8_t data[6]; /* Declaring array for info, MSB and LSB */

  /* ADXL345 i2C Data Read */
  i2c_read(ADXL345_DEFAULT_ADDRESS, ADXL345_REG_DATAX0, data[0], 1);
  i2c_read(ADXL345_DEFAULT_ADDRESS, ADXL345_REG_DATAX1, data[1], 1);
  i2c_read(ADXL345_DEFAULT_ADDRESS, ADXL345_REG_DATAY0, data[2], 1);
  i2c_read(ADXL345_DEFAULT_ADDRESS, ADXL345_REG_DATAY1, data[3], 1);
  i2c_read(ADXL345_DEFAULT_ADDRESS, ADXL345_REG_DATAZ0, data[4], 1);
  i2c_read(ADXL345_DEFAULT_ADDRESS, ADXL345_REG_DATAZ1, data[5], 1);

  ax = (int16_t)(data[1] << 8 | data[0]);
  ay = (int16_t)(data[3] << 8 | data[2]);
  az = (int16_t)(data[5] << 8 | data[4]);
}




