#include <controller-driver.h>
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "ssd1306_i2c.h"
#include "game_logic.h"

#define tag "SSD1306"

#define I2C_SDA_PIN     0
#define I2C_SCL_PIN     1
#define I2C_RESET_GPIO  -1
#define OLED_WIDTH      128
#define OLED_HEIGHT     64

#define VRX_Controller ADC_CHANNEL_4
#define VRY_Controller ADC_CHANNEL_3
#define SW GPIO_NUM_2

void app_main(void)
{
    SSD1306_t dev;
    i2c_master_init(&dev, I2C_SDA_PIN, I2C_SCL_PIN, I2C_RESET_GPIO);
    ssd1306_init(&dev, OLED_WIDTH, OLED_HEIGHT);
    ssd1306_clear_screen(&dev, false);
    vTaskDelay(pdMS_TO_TICKS(500));
    ssd1306_contrast(&dev, true);
    vTaskDelay(pdMS_TO_TICKS(500));

    int x_coordination = 0, y_coordination = 0, sw_val = 0;
    controller_config_t config = {
        .adc_channel_vrx_t = VRX_Controller,
        .adc_channel_vry_t = VRY_Controller,
        .pin_sw_t = SW
    };
    ESP_ERROR_CHECK(controller_init(&config));

    /*uint8_t page[128];
    memset(page, 0xAA, sizeof(page));

    ssd1306_set_page(&dev, 0, page);
    ssd1306_show_buffer(&dev);*/

    ESP_LOGI(tag, "INTERFACE is i2c");
    ESP_LOGI(tag, "CONFIG_SDA_GPIO=%d",I2C_SDA_PIN);
    ESP_LOGI(tag, "CONFIG_SCL_GPIO=%d",I2C_SCL_PIN);
    ESP_LOGI(tag, "CONFIG_RESET_GPIO=%d",I2C_RESET_GPIO);

    game_init(&dev);
    game_restart();
    game_render();
    vTaskDelay(pdMS_TO_TICKS(200));

    while(1) {
        controller_get_x_and_y(&x_coordination, &y_coordination, &sw_val);

        if (y_coordination < 1500) game_update(SCROLL_LEFT); // вліво
        else if (y_coordination > 3000) game_update(SCROLL_RIGHT); // вправо
        else if (x_coordination < 1500) game_update(SCROLL_UP); // верх
        else if (x_coordination > 3000) game_update(SCROLL_DOWN); // вниз

        //if (sw_val == 1) lcd_menu_handle_click(); // вибір
        vTaskDelay(pdMS_TO_TICKS(150));
    }
}
