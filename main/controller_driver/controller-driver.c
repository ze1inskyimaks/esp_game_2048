//
// Created by autoh on 14.10.2025.
//

#include "controller-driver.h"

#include <esp_log.h>
#include <driver/gpio.h>
#include <esp_adc/adc_oneshot.h>

static const char * TAG = "controller_driver";

static controller_config_t controller_config = {0};

static adc_oneshot_unit_handle_t adc1_handle;

esp_err_t controller_init(controller_config_t *config) {
    if (config == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    controller_config = *config;

    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    adc_oneshot_chan_cfg_t chan_config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, config->adc_channel_vrx_t, &chan_config));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, config->adc_channel_vry_t, &chan_config));

    gpio_config_t sw_config = {
        .pin_bit_mask = 1ULL << config->pin_sw_t,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };

    ESP_ERROR_CHECK(gpio_config(&sw_config));

    return ESP_OK;
}

esp_err_t controller_get_x_and_y(int *x_coordination,int *y_coordination, int *sw_val) {
    adc_oneshot_read(adc1_handle, controller_config.adc_channel_vrx_t, x_coordination);
    adc_oneshot_read(adc1_handle, controller_config.adc_channel_vry_t, y_coordination);

    *sw_val = !gpio_get_level(controller_config.pin_sw_t);

    //ESP_LOGI(TAG, "x: %d, y: %d, sw: %d", *x_coordination, *y_coordination, *sw_val);
    return ESP_OK;
}