/*
 * bmp280.h
 *
 *  Created on: Dec 18, 2026
 *      Author: ese
 */

#ifndef BMP280_H_
#define BMP280_H_

int  bmp280_init(void);      // 0 = OK, -1 = error
void bmp280_process(void);   // call in the main loop, prints every 500 ms

#endif /* BMP280_H_ */
