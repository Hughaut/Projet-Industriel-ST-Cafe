/*
 * coffee_measurement.h
 *
 *  Created on: Nov 5, 2026
 *      Author: User
 */

#ifndef APPLICATION_USER_CORE_COFFEE_MEASUREMENT_H_
#define APPLICATION_USER_CORE_COFFEE_MEASUREMENT_H_

#include <stdint.h>

typedef struct
{
    uint16_t weight_g;
    uint8_t sensor_status;
} CoffeeMeasurement_t;

CoffeeMeasurement_t Coffee_GetMeasurement(void);

#endif /* APPLICATION_USER_CORE_COFFEE_MEASUREMENT_H_ */

#ifdef __cplusplus
extern "C" {
#endif

CoffeeMeasurement_t Coffee_GetMeasurement(void);

#ifdef __cplusplus
}
#endif
