/*
 * capteurs.h
 * TP2 - BMP280 (temperature/pression) + MPU9250 (accelerometre) sur I2C1
 */
#ifndef INC_CAPTEURS_H_
#define INC_CAPTEURS_H_

#include <stdint.h>

#define BMP280_ADDR   (0x77 << 1)
#define BMP280_ID_REG 0xD0
#define BMP280_ID_VAL 0x58
#define BMP280_CTRL   0xF4
#define BMP280_DATA   0xF7   /* press_msb .. temp_xlsb : 6 octets */
#define BMP280_CALIB  0x88   /* 0x88 -> 0xA1 : 26 octets */

#define MPU_ADDR      (0x68 << 1)
#define MPU_WHO_AM_I  0x75
#define MPU_WHO_VAL   0x71
#define MPU_PWR_MGMT1 0x6B
#define MPU_ACCEL_CFG 0x1C
#define MPU_ACCEL_OUT 0x3B

int      BMP280_Init(void);                         /* 0 si OK */
void     BMP280_Read_Raw(int32_t *adc_T, int32_t *adc_P);
int32_t  BMP280_Get_Temperature(void);              /* en 1/100 degC */
uint32_t BMP280_Get_Pressure(void);                 /* en Pa */

int      MPU9250_Init(void);                        /* 0 si OK */
void     MPU9250_Read_Accel(int16_t *ax, int16_t *ay, int16_t *az);
int32_t  MPU9250_Get_Angle(void);                   /* inclinaison en 1/1000 degre */

#endif /* INC_CAPTEURS_H_ */
