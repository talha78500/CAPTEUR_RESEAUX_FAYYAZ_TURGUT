/*
 * capteurs.c
 * TP2 - BMP280 (temperature/pression) + MPU9250 (accelerometre) sur I2C1
 * Reprise et nettoyage du code du TP1.
 */
#include <stdio.h>
#include <math.h>
#include "main.h"
#include "capteurs.h"

extern I2C_HandleTypeDef hi2c1;

static uint16_t dig_T1;
static int16_t  dig_T2, dig_T3;
static uint16_t dig_P1;
static int16_t  dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;
static int32_t  t_fine;

/* ---------- Primitives I2C ---------- */

static HAL_StatusTypeDef I2C_Write_Reg(uint16_t addr, uint8_t reg, uint8_t val)
{
	uint8_t buf[2] = { reg, val };
	return HAL_I2C_Master_Transmit(&hi2c1, addr, buf, 2, HAL_MAX_DELAY);
}

static HAL_StatusTypeDef I2C_Read_Regs(uint16_t addr, uint8_t reg, uint8_t *buf, uint16_t len)
{
	HAL_StatusTypeDef st = HAL_I2C_Master_Transmit(&hi2c1, addr, &reg, 1, HAL_MAX_DELAY);
	if (st != HAL_OK) return st;
	return HAL_I2C_Master_Receive(&hi2c1, addr, buf, len, HAL_MAX_DELAY);
}

/* ---------- BMP280 ---------- */

int BMP280_Init(void)
{
	uint8_t id = 0, rd = 0, calib[26];

	if (I2C_Read_Regs(BMP280_ADDR, BMP280_ID_REG, &id, 1) != HAL_OK || id != BMP280_ID_VAL) {
		printf("BMP280 : ID = 0x%02X -> ERREUR\r\n", id);
		return 1;
	}
	printf("BMP280 : ID = 0x%02X -> OK\r\n", id);

	/* mode normal, P x16, T x2 : ctrl_meas = 010 101 11 = 0x57 */
	I2C_Write_Reg(BMP280_ADDR, BMP280_CTRL, 0x57);
	I2C_Read_Regs(BMP280_ADDR, BMP280_CTRL, &rd, 1);
	printf("BMP280 : ctrl_meas = 0x%02X -> %s\r\n", rd, rd == 0x57 ? "OK" : "ERREUR");

	if (I2C_Read_Regs(BMP280_ADDR, BMP280_CALIB, calib, 26) != HAL_OK) {
		printf("BMP280 : erreur lecture etalonnage\r\n");
		return 1;
	}
	dig_T1 = calib[1]  << 8 | calib[0];
	dig_T2 = calib[3]  << 8 | calib[2];
	dig_T3 = calib[5]  << 8 | calib[4];
	dig_P1 = calib[7]  << 8 | calib[6];
	dig_P2 = calib[9]  << 8 | calib[8];
	dig_P3 = calib[11] << 8 | calib[10];
	dig_P4 = calib[13] << 8 | calib[12];
	dig_P5 = calib[15] << 8 | calib[14];
	dig_P6 = calib[17] << 8 | calib[16];
	dig_P7 = calib[19] << 8 | calib[18];
	dig_P8 = calib[21] << 8 | calib[20];
	dig_P9 = calib[23] << 8 | calib[22];
	return 0;
}

void BMP280_Read_Raw(int32_t *adc_T, int32_t *adc_P)
{
	uint8_t d[6] = {0};
	I2C_Read_Regs(BMP280_ADDR, BMP280_DATA, d, 6);
	*adc_P = ((int32_t)d[0] << 12) | ((int32_t)d[1] << 4) | (d[2] >> 4);
	*adc_T = ((int32_t)d[3] << 12) | ((int32_t)d[4] << 4) | (d[5] >> 4);
}

/* Compensation datasheet BMP280 (entiers 32 bits) : resultat en 1/100 degC */
static int32_t bmp280_compensate_T_int32(int32_t adc_T)
{
	int32_t var1, var2;
	var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * ((int32_t)dig_T2)) >> 11;
	var2 = (((((adc_T >> 4) - ((int32_t)dig_T1)) * ((adc_T >> 4) - ((int32_t)dig_T1))) >> 12) * ((int32_t)dig_T3)) >> 14;
	t_fine = var1 + var2;
	return (t_fine * 5 + 128) >> 8;
}

/* Compensation datasheet BMP280 (entiers 32 bits) : resultat en Pa */
static uint32_t bmp280_compensate_P_int32(int32_t adc_P)
{
	int32_t var1, var2;
	uint32_t p;
	var1 = (((int32_t)t_fine) >> 1) - (int32_t)64000;
	var2 = (((var1 >> 2) * (var1 >> 2)) >> 11) * ((int32_t)dig_P6);
	var2 = var2 + ((var1 * ((int32_t)dig_P5)) << 1);
	var2 = (var2 >> 2) + (((int32_t)dig_P4) << 16);
	var1 = (((dig_P3 * (((var1 >> 2) * (var1 >> 2)) >> 13)) >> 3) + ((((int32_t)dig_P2) * var1) >> 1)) >> 18;
	var1 = ((((32768 + var1)) * ((int32_t)dig_P1)) >> 15);
	if (var1 == 0) return 0;
	p = (((uint32_t)(((int32_t)1048576) - adc_P) - (var2 >> 12))) * 3125;
	if (p < 0x80000000) p = (p << 1) / ((uint32_t)var1);
	else                p = (p / (uint32_t)var1) * 2;
	var1 = (((int32_t)dig_P9) * ((int32_t)(((p >> 3) * (p >> 3)) >> 13))) >> 12;
	var2 = (((int32_t)(p >> 2)) * ((int32_t)dig_P8)) >> 13;
	p = (uint32_t)((int32_t)p + ((var1 + var2 + dig_P7) >> 4));
	return p;
}

int32_t BMP280_Get_Temperature(void)
{
	int32_t adc_T, adc_P;
	BMP280_Read_Raw(&adc_T, &adc_P);
	return bmp280_compensate_T_int32(adc_T);
}

uint32_t BMP280_Get_Pressure(void)
{
	int32_t adc_T, adc_P;
	BMP280_Read_Raw(&adc_T, &adc_P);
	bmp280_compensate_T_int32(adc_T);   /* met a jour t_fine, necessaire pour P */
	return bmp280_compensate_P_int32(adc_P);
}

/* ---------- MPU9250 ---------- */

int MPU9250_Init(void)
{
	uint8_t who = 0;
	I2C_Read_Regs(MPU_ADDR, MPU_WHO_AM_I, &who, 1);
	printf("MPU9250 : WHO_AM_I = 0x%02X -> %s\r\n", who, who == MPU_WHO_VAL ? "OK" : "ERREUR");

	I2C_Write_Reg(MPU_ADDR, MPU_PWR_MGMT1, 0x00);   /* sortie de veille */
	HAL_Delay(100);
	I2C_Write_Reg(MPU_ADDR, MPU_ACCEL_CFG, 0x00);   /* +-2 g */
	return who == MPU_WHO_VAL ? 0 : 1;
}

void MPU9250_Read_Accel(int16_t *ax, int16_t *ay, int16_t *az)
{
	uint8_t a[6] = {0};
	I2C_Read_Regs(MPU_ADDR, MPU_ACCEL_OUT, a, 6);
	*ax = (int16_t)(a[0] << 8 | a[1]);
	*ay = (int16_t)(a[2] << 8 | a[3]);
	*az = (int16_t)(a[4] << 8 | a[5]);
}

/* Angle d'inclinaison autour de Y (axe X par rapport a l'horizontale),
 * calcule a partir de la gravite, en millidegres. */
int32_t MPU9250_Get_Angle(void)
{
	int16_t ax, ay, az;
	MPU9250_Read_Accel(&ax, &ay, &az);
	float angle = atan2f((float)ax, sqrtf((float)ay * ay + (float)az * az)) * 180.0f / 3.14159265f;
	return (int32_t)(angle * 1000.0f);
}
