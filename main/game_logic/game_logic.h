
#ifndef GAME_IN_HEAP_GAME_LOGIC_H
#define GAME_IN_HEAP_GAME_LOGIC_H

#include <esp_err.h>
#include <ssd1306_i2c.h>

typedef enum {
    SCROLL_RIGHT = 1,
    SCROLL_LEFT = 2,
    SCROLL_DOWN = 3,
    SCROLL_UP = 4,
} game_move_type_t;

typedef struct {
    uint16_t value;
} block_t;

esp_err_t game_init(SSD1306_t* oled);
esp_err_t game_deinit(void);

esp_err_t game_restart(void);
esp_err_t game_update(game_move_type_t info);
esp_err_t game_render(void);

#endif //GAME_IN_HEAP_GAME_LOGIC_H