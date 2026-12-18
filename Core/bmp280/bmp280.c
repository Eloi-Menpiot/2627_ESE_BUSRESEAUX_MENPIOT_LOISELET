/*
 * bmp280.c
 *
 *  Created on: Dec 18, 2026
 *      Author: ese
 */

#include "main.h"
#include <stdio.h>
#include <stdint.h>
#include "bmp280.h"

extern I2C_HandleTypeDef hi2c1;

#define BMP280_ADDR       (0x77 << 1)   // use (0x76 << 1) if SDO is tied to GND
#define BMP280_REG_ID     0xD0
#define BMP280_REG_CTRL   0xF4
#define BMP280_REG_CALIB  0x88
#define BMP280_REG_DATA   0xF7
#define BMP280_ID_VALUE   0x58
#define BMP280_CTRL_VALUE 0x57          // T x2, P x16, normal mode
#define PRINT_PERIOD_MS   500

#define BMP280_REG_CONFIG  0xF5
#define BMP280_CONFIG_VALUE 0xA0

static uint16_t dig_T1; static int16_t dig_T2, dig_T3;
static uint16_t dig_P1; static int16_t dig_P2, dig_P3, dig_P4, dig_P5,
dig_P6, dig_P7, dig_P8, dig_P9;
static int32_t t_fine;
static uint8_t initialized = 0;
static uint32_t last_tick = 0;

static int reg_read(uint8_t reg, uint8_t *buf, uint16_t len)
{
	if (HAL_I2C_Master_Transmit(&hi2c1, BMP280_ADDR, &reg, 1, HAL_MAX_DELAY) != HAL_OK) return -1;
	if (HAL_I2C_Master_Receive(&hi2c1, BMP280_ADDR, buf, len, HAL_MAX_DELAY) != HAL_OK) return -1;
	return 0;
}

static int reg_write(uint8_t reg, uint8_t val)
{
	uint8_t data[2] = { reg, val };
	return (HAL_I2C_Master_Transmit(&hi2c1, BMP280_ADDR, data, 2, HAL_MAX_DELAY) == HAL_OK) ? 0 : -1;
}

static int32_t compensate_T(int32_t adc_T)       // result in 0.01 degC
		{
	int32_t var1, var2;
	var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * ((int32_t)dig_T2)) >> 11;
	var2 = (((((adc_T >> 4) - (int32_t)dig_T1) * ((adc_T >> 4) - (int32_t)dig_T1)) >> 12)
			* (int32_t)dig_T3) >> 14;
	t_fine = var1 + var2;
	return (t_fine * 5 + 128) >> 8;
		}

static uint32_t compensate_P(int32_t adc_P)      // result in Pa, call after compensate_T
{
	int32_t var1, var2;
	uint32_t p;
	var1 = (t_fine >> 1) - 64000;
	var2 = (((var1 >> 2) * (var1 >> 2)) >> 11) * (int32_t)dig_P6;
	var2 = var2 + ((var1 * (int32_t)dig_P5) << 1);
	var2 = (var2 >> 2) + ((int32_t)dig_P4 << 16);
	var1 = (((dig_P3 * (((var1 >> 2) * (var1 >> 2)) >> 13)) >> 3)
			+ (((int32_t)dig_P2 * var1) >> 1)) >> 18;
	var1 = ((32768 + var1) * (int32_t)dig_P1) >> 15;
	if (var1 == 0) return 0;
	p = (((uint32_t)(((int32_t)1048576) - adc_P) - (var2 >> 12))) * 3125;
	if (p < 0x80000000) p = (p << 1) / (uint32_t)var1;
	else                p = (p / (uint32_t)var1) * 2;
	var1 = ((int32_t)dig_P9 * (int32_t)(((p >> 3) * (p >> 3)) >> 13)) >> 12;
	var2 = (((int32_t)(p >> 2)) * (int32_t)dig_P8) >> 13;
	p = (uint32_t)((int32_t)p + ((var1 + var2 + dig_P7) >> 4));
	return p;
}

int bmp280_init(void)
{
	uint8_t id, cfg, c[24];

	if (reg_write(BMP280_REG_CONFIG, BMP280_CONFIG_VALUE)) return -1;

	setvbuf(stdout, NULL, _IONBF, 0);
	printf("\r\n=== BMP280 test ===\r\n");

	// 1. Identification
	if (reg_read(BMP280_REG_ID, &id, 1)) { printf("BMP280: I2C error (ID)\r\n"); return -1; }
	printf("ID = 0x%02X (expected 0x%02X)\r\n", id, BMP280_ID_VALUE);
	if (id != BMP280_ID_VALUE) return -1;

	// 2. Configuration
	if (reg_write(BMP280_REG_CTRL, BMP280_CTRL_VALUE)) return -1;
	if (reg_read(BMP280_REG_CTRL, &cfg, 1)) return -1;
	printf("ctrl_meas = 0x%02X (expected 0x%02X)\r\n", cfg, BMP280_CTRL_VALUE);

	// 3. Calibration, read in one go (little endian)
	if (reg_read(BMP280_REG_CALIB, c, 24)) return -1;
	dig_T1 = (uint16_t)(c[1]  << 8 | c[0]);
	dig_T2 = (int16_t) (c[3]  << 8 | c[2]);
	dig_T3 = (int16_t) (c[5]  << 8 | c[4]);
	dig_P1 = (uint16_t)(c[7]  << 8 | c[6]);
	dig_P2 = (int16_t) (c[9]  << 8 | c[8]);
	dig_P3 = (int16_t) (c[11] << 8 | c[10]);
	dig_P4 = (int16_t) (c[13] << 8 | c[12]);
	dig_P5 = (int16_t) (c[15] << 8 | c[14]);
	dig_P6 = (int16_t) (c[17] << 8 | c[16]);
	dig_P7 = (int16_t) (c[19] << 8 | c[18]);
	dig_P8 = (int16_t) (c[21] << 8 | c[20]);
	dig_P9 = (int16_t) (c[23] << 8 | c[22]);

	initialized = 1;
	last_tick = HAL_GetTick();
	return 0;
}

void bmp280_process(void)
{
	uint8_t d[6];
	int32_t rawT, rawP, T;
	uint32_t P;

	if (!initialized) return;
	if (HAL_GetTick() - last_tick < PRINT_PERIOD_MS) return;   // non-blocking period
	last_tick = HAL_GetTick();

	if (reg_read(BMP280_REG_DATA, d, 6)) { printf("BMP280: read error\r\n"); return; }
	rawP = ((int32_t)d[0] << 12) | ((int32_t)d[1] << 4) | (d[2] >> 4);
	rawT = ((int32_t)d[3] << 12) | ((int32_t)d[4] << 4) | (d[5] >> 4);

	T = compensate_T(rawT);          // first: sets t_fine
	P = compensate_P(rawP);

	printf("raw T=%ld P=%ld | T=%ld.%02ld C  P=%lu.%02lu hPa\r\n",
			(long)rawT, (long)rawP,
			(long)(T / 100), (long)(T % 100),
			(unsigned long)(P / 100), (unsigned long)(P % 100));
}
