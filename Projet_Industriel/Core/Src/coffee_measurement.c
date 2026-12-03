/*
 * coffee_measurement.c
 *
 *  Created on: Nov 5, 2026
 *      Author: User
 */


#include "coffee_measurement.h"

CoffeeMeasurement_t Coffee_GetMeasurement(void)
{
    static uint16_t weight_g = 350;

    CoffeeMeasurement_t data = {
        .weight_g = weight_g,
        .sensor_status = 0
    };

    if (weight_g >= 10)
    {
        weight_g -= 10;
    }

    return data;
}
