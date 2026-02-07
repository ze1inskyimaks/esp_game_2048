//
// Created by autoh on 22.01.2026.
//

#include "game_logic.h"

#include "esp_random.h"
#include <ssd1306_i2c.h>
#include <stdint.h>
#include <string.h>

#define GRID_SIZE 4

static block_t grid[GRID_SIZE][GRID_SIZE];
static int16_t score = -1;
static SSD1306_t* dev;
static int fps;

//void game_scenario();
static void game_rand_cell();

esp_err_t game_init(SSD1306_t* oled) {
    dev = oled;
    return game_restart();
}

esp_err_t game_deinit(void) {
    for (int x = 0; x < GRID_SIZE; x++) {
        for (int y = 0; y < GRID_SIZE; y++) {
            grid[x][y].value = 0;
        }
    }
    score = -1;
    return ESP_OK;
}

esp_err_t game_restart(void){
    for (int x = 0; x < GRID_SIZE; x++) {
        for (int y = 0; y < GRID_SIZE; y++) {
            grid[x][y].value = 0;
        }
    }
    score = 0;

    game_rand_cell();

    return ESP_OK;
}

esp_err_t game_update(game_move_type_t info) {
    switch (info) {
        case SCROLL_UP:
            for (int y = 0; y < GRID_SIZE; y++) {

                int tmp[GRID_SIZE] = {0};
                int idx = 0;

                for (int x = 0; x < GRID_SIZE; x++) {
                    if (grid[x][y].value != 0) {
                        tmp[idx++] = grid[x][y].value;
                    }
                }

                for (int i = 0; i < GRID_SIZE - 1; i++) {
                    if (tmp[i] != 0 && tmp[i] == tmp[i + 1]) {
                        tmp[i] *= 2;
                        score += tmp[i];
                        tmp[i + 1] = 0;
                    }
                }

                int result[GRID_SIZE] = {0};
                idx = 0;
                for (int i = 0; i < GRID_SIZE; i++) {
                    if (tmp[i] != 0) {
                        result[idx++] = tmp[i];
                    }
                }

                for (int x = 0; x < GRID_SIZE; x++) {
                    grid[x][y].value = result[x];
                }
            }
            break;
        case SCROLL_DOWN:
            for (int y = 0; y < GRID_SIZE; y++) {

                int tmp[GRID_SIZE] = {0};
                int idx = GRID_SIZE - 1;

                for (int x = GRID_SIZE - 1; x >= 0; x--) {
                    if (grid[x][y].value != 0) {
                        tmp[idx--] = grid[x][y].value;
                    }
                }

                for (int i = GRID_SIZE - 1; i > 0; i--) {
                    if (tmp[i] != 0 && tmp[i] == tmp[i - 1]) {
                        tmp[i] *= 2;
                        score += tmp[i];
                        tmp[i - 1] = 0;
                    }
                }

                int result[GRID_SIZE] = {0};
                idx = GRID_SIZE - 1;
                for (int i = GRID_SIZE - 1; i >= 0; i--) {
                    if (tmp[i] != 0) {
                        result[idx--] = tmp[i];
                    }
                }

                for (int x = 0; x < GRID_SIZE; x++) {
                    grid[x][y].value = result[x];
                }
            }
            break;
        case SCROLL_LEFT:
            for (int x = 0; x < GRID_SIZE; x++) {

                int tmp[GRID_SIZE] = {0};
                int idx = 0;

                for (int y = 0; y < GRID_SIZE; y++) {
                    if (grid[x][y].value != 0) {
                        tmp[idx++] = grid[x][y].value;
                    }
                }

                for (int i = 0; i < GRID_SIZE - 1; i++) {
                    if (tmp[i] != 0 && tmp[i] == tmp[i + 1]) {
                        tmp[i] *= 2;
                        score += tmp[i];
                        tmp[i + 1] = 0;
                    }
                }

                int result[GRID_SIZE] = {0};
                idx = 0;
                for (int i = 0; i < GRID_SIZE; i++) {
                    if (tmp[i] != 0) {
                        result[idx++] = tmp[i];
                    }
                }

                for (int y = 0; y < GRID_SIZE; y++) {
                    grid[x][y].value = result[y];
                }
            }
            break;
        case SCROLL_RIGHT:
            for (int x = 0; x < GRID_SIZE; x++) {

                int tmp[GRID_SIZE] = {0};
                int idx = GRID_SIZE - 1;

                for (int y = GRID_SIZE - 1; y >= 0; y--) {
                    if (grid[x][y].value != 0) {
                        tmp[idx--] = grid[x][y].value;
                    }
                }

                for (int i = GRID_SIZE - 1; i > 0; i--) {
                    if (tmp[i] != 0 && tmp[i] == tmp[i - 1]) {
                        tmp[i] *= 2;
                        score += tmp[i];
                        tmp[i - 1] = 0;
                    }
                }

                int result[GRID_SIZE] = {0};
                idx = GRID_SIZE - 1;
                for (int i = GRID_SIZE - 1; i >= 0; i--) {
                    if (tmp[i] != 0) {
                        result[idx--] = tmp[i];
                    }
                }

                for (int y = 0; y < GRID_SIZE; y++) {
                    grid[x][y].value = result[y];
                }
            }
            break;
        default:
            return ESP_FAIL;
    }

    game_rand_cell();

    return game_render();
}

esp_err_t game_render(void) {
    fps = ssd1306_get_fps();
    char buf_fps[16];
    int len_fps = snprintf(buf_fps, sizeof(buf_fps), "%d", fps);
    ssd1306_display_text(dev, 0, 110, buf_fps, len_fps, false);
    for (int x = 0; x < GRID_SIZE; x++) {
        for (int y = 0; y < GRID_SIZE; y++) {
            char buf[16];
            int value = 0;
            if (grid[x][y].value != 0)
                value = grid[x][y].value;
            int len = snprintf(buf, sizeof(buf), "%d", value);
            ssd1306_display_text_box(dev, x*2+1, 124/4*y+4, buf, len, false, 2);
        }
    }

    ssd1306_show_buffer(dev);
    return ESP_OK;
}

static void rand_cell(int* x_t, int* y_t) {
    bool key = false;
    while (!key) {
        int x = esp_random() % GRID_SIZE;
        int y = esp_random() % GRID_SIZE;
        if (grid[x][y].value == 0) {
            key = true;
            *x_t = x;
            *y_t = y;
        }
    }
}

static void game_rand_cell() {
    int x, y;
    rand_cell(&x, &y);
    grid[x][y].value = 2;
}

/*void game_scenario() {
    grid[1][1].value = 2;
    grid[2][1].value = 2;
    grid[3][1].value = 2;
}*/