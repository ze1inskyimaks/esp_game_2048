//
// Created by autoh on 14.10.2025.
//

#ifndef CLOCK_MECHANISM_CONTROLLER_DRIVER_H
#define CLOCK_MECHANISM_CONTROLLER_DRIVER_H

#include <esp_err.h>

#include <soc/gpio_num.h>
#include "hal/adc_types.h"

typedef struct {
    adc_channel_t adc_channel_vrx_t;
    adc_channel_t adc_channel_vry_t;
    gpio_num_t pin_sw_t;
} controller_config_t;

esp_err_t controller_init(controller_config_t *config);

esp_err_t controller_get_x_and_y(int *x_coordination,int *y_coordination, int *sw_val); //we get position of axe from -1 to 1 in x and y coordination

#endif //CLOCK_MECHANISM_CONTROLLER_DRIVER_H