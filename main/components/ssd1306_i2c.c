//
// Created by autoh on 21.01.2026.
//

#include "ssd1306_i2c.h"

#include <string.h>
#include <driver/i2c.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <esp_err.h>
#include <esp_timer.h>
#include <stdlib.h>
#include <stdbool.h>

#define SSD1306_I2C_PORT I2C_NUM_0

static SemaphoreHandle_t ssd1306_mutex = NULL;
static int fps = 0;
static int frame_count = 0;
static int64_t last_fps_time = 0;


static esp_err_t i2c_write_bytes(i2c_port_t i2c_num, uint8_t addr, const uint8_t *data, size_t len)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    if (!cmd) return ESP_ERR_NO_MEM;

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
    if (len) {
        i2c_master_write(cmd, data, len, true);
    }
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(i2c_num, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    return ret;
}

static esp_err_t ssd1306_write_command(SSD1306_t *dev, uint8_t cmd)
{
    uint8_t buf[2] = {OLED_CONTROL_BYTE_CMD_SINGLE, cmd};
    return i2c_write_bytes(dev->_i2c_num, (uint8_t)dev->_address, buf, sizeof(buf));
}

static esp_err_t ssd1306_write_command_stream(SSD1306_t *dev, const uint8_t *cmds, size_t len)
{
    if (!len) return ESP_OK;
    uint8_t *buf = malloc(len + 1);
    if (!buf) return ESP_ERR_NO_MEM;

    buf[0] = OLED_CONTROL_BYTE_CMD_STREAM;
    memcpy(buf + 1, cmds, len);

    esp_err_t r = i2c_write_bytes(dev->_i2c_num, (uint8_t)dev->_address, buf, len + 1);
    free(buf);
    return r;
}

static esp_err_t ssd1306_write_data_stream(SSD1306_t *dev, const uint8_t *data, size_t len)
{
    if (!len) return ESP_OK;
    uint8_t *buf = malloc(len + 1);
    if (!buf) return ESP_ERR_NO_MEM;

    buf[0] = OLED_CONTROL_BYTE_DATA_STREAM;
    memcpy(buf + 1, data, len);

    esp_err_t r = i2c_write_bytes(dev->_i2c_num, (uint8_t)dev->_address, buf, len + 1);
    free(buf);
    return r;
}

// -----------------------------------------------------------------------------
// Initialization / configuration
// -----------------------------------------------------------------------------
void ssd1306_init(SSD1306_t *dev, int width, int height)
{
    if (!dev) return;
    if (!ssd1306_mutex) ssd1306_mutex = xSemaphoreCreateMutex();

    dev->_width = width;
    dev->_height = height;
    dev->_pages = height / 8;
    dev->_address = I2C_ADDRESS;
    dev->_flip = false;

    // clear page buffers
    for (int p = 0; p <     SSD1306_MAX_PAGES; ++p) {
        dev->_page[p]._valid = false;
        dev->_page[p]._segLen = dev->_width;
        memset(dev->_page[p]._segs, 0, sizeof(dev->_page[p]._segs));
    }

    // common init sequence for SSD1306
    uint8_t init_seq[] = {
        OLED_CMD_DISPLAY_OFF,
        OLED_CMD_SET_DISPLAY_CLK_DIV, 0x80,
        OLED_CMD_SET_MUX_RATIO, (uint8_t)(dev->_height - 1),
        OLED_CMD_SET_DISPLAY_OFFSET, 0x00,
        OLED_CMD_SET_DISPLAY_START_LINE | 0x00,
        OLED_CMD_SET_SEGMENT_REMAP_1,
        OLED_CMD_SET_COM_SCAN_MODE,
        OLED_CMD_SET_COM_PIN_MAP, (dev->_height == 32) ? 0x02 : 0x12,
        OLED_CMD_SET_CONTRAST, 0x7F,
        OLED_CMD_SET_PRECHARGE, 0xF1,
        OLED_CMD_SET_VCOMH_DESELCT, 0x30,
        OLED_CMD_DISPLAY_NORMAL,
        OLED_CMD_SET_CHARGE_PUMP, 0x14,
        OLED_CMD_DISPLAY_ON
    };

    xSemaphoreTake(ssd1306_mutex, portMAX_DELAY);
    ssd1306_write_command_stream(dev, init_seq, sizeof(init_seq));
    xSemaphoreGive(ssd1306_mutex);
}

int ssd1306_get_width(SSD1306_t *dev)  { return dev ? dev->_width : 0; }
int ssd1306_get_height(SSD1306_t *dev) { return dev ? dev->_height : 0; }
int ssd1306_get_pages(SSD1306_t *dev)  { return dev ? dev->_pages : 0; }

// -----------------------------------------------------------------------------
// I2C setup helpers
// -----------------------------------------------------------------------------
void i2c_master_init(SSD1306_t *dev, int16_t sda, int16_t scl, int16_t reset)
{
    if (!dev) return;

    i2c_port_t i2c_num = SSD1306_I2C_PORT;
    dev->_i2c_num = i2c_num;

    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = (gpio_num_t)sda,
        .scl_io_num = (gpio_num_t)scl,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master = {.clk_speed = 400000}
    };

    i2c_param_config(i2c_num, &conf);
    i2c_driver_install(i2c_num, conf.mode, 0, 0, 0);

    (void)reset; // reset handling is left to the caller
}

void i2c_device_add(SSD1306_t *dev, i2c_port_t i2c_num, int16_t reset, uint16_t i2c_address)
{
    if (!dev) return;
    dev->_i2c_num = i2c_num;
    dev->_address = (int)i2c_address;
    (void)reset;
}

// -----------------------------------------------------------------------------
// Buffer management
// -----------------------------------------------------------------------------
void ssd1306_set_buffer(SSD1306_t *dev, const uint8_t *buffer)
{
    if (!dev || !buffer) return;
    size_t bytes = dev->_pages * dev->_width;

    for (int p = 0; p < dev->_pages; ++p) {
        memcpy(dev->_page[p]._segs, buffer + p * dev->_width, dev->_width);
        dev->_page[p]._valid = true;
    }
}

void ssd1306_get_buffer(SSD1306_t *dev, uint8_t *buffer)
{
    if (!dev || !buffer) return;
    for (int p = 0; p < dev->_pages; ++p) {
        memcpy(buffer + p * dev->_width, dev->_page[p]._segs, dev->_width);
    }
}

void ssd1306_set_page(SSD1306_t *dev, int page, const uint8_t *buffer)
{
    if (!dev || !buffer) return;
    if (page < 0 || page >= dev->_pages) return;

    memcpy(dev->_page[page]._segs, buffer, dev->_width);
    dev->_page[page]._valid = true;
}

void ssd1306_get_page(SSD1306_t *dev, int page, uint8_t *buffer)
{
    if (!dev || !buffer) return;
    if (page < 0 || page >= dev->_pages) return;

    memcpy(buffer, dev->_page[page]._segs, dev->_width);
}

// -----------------------------------------------------------------------------
// Display update
// -----------------------------------------------------------------------------
static esp_err_t ssd1306_set_page_address_cmds(SSD1306_t *dev, int page)
{
    uint8_t cmds[3] = {
        (uint8_t)(0xB0 | (page & 0x0F)),
        0x00,
        0x10
    };
    return ssd1306_write_command_stream(dev, cmds, sizeof(cmds));
}

void ssd1306_show_buffer(SSD1306_t *dev)
{
    if (!dev) return;

    int64_t now = esp_timer_get_time();
    frame_count++;

    if (now - last_fps_time >= 1000000) {
        fps = frame_count;
        frame_count = 0;
        last_fps_time = now;
    }

    xSemaphoreTake(ssd1306_mutex, portMAX_DELAY);

    for (int p = 0; p < dev->_pages; ++p) {
        if (ssd1306_set_page_address_cmds(dev, p) != ESP_OK) continue;
        ssd1306_write_data_stream(dev, dev->_page[p]._segs, dev->_width);
    }

    xSemaphoreGive(ssd1306_mutex);
}

int ssd1306_get_fps() {
    return fps;
}

// -----------------------------------------------------------------------------
// Screen primitives (pixel/rect)
// -----------------------------------------------------------------------------
static inline void ssd1306_set_pixel_raw(SSD1306_t *dev, int x, int y, uint8_t color)
{
    if (!dev) return;
    if (x < 0 || x >= dev->_width || y < 0 || y >= dev->_height) return;

    int page = y >> 3;
    int bit = y & 0x07;
    uint8_t mask = 1U << bit;

    if (color)
        dev->_page[page]._segs[x] |= mask;
    else
        dev->_page[page]._segs[x] &= ~mask;

    dev->_page[page]._valid = true;
}

static inline void ssd1306_fill_rect_raw(SSD1306_t *dev, int x, int y, int w, int h, uint8_t color)
{
    if (!dev) return;
    if (w <= 0 || h <= 0) return;

    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w - 1;
    int y1 = y + h - 1;

    if (x1 >= dev->_width) x1 = dev->_width - 1;
    if (y1 >= dev->_height) y1 = dev->_height - 1;

    for (int yy = y0; yy <= y1; ++yy) {
        for (int xx = x0; xx <= x1; ++xx) {
            ssd1306_set_pixel_raw(dev, xx, yy, color);
        }
    }
}

void ssd1306_clear_screen(SSD1306_t *dev, bool invert)
{
    if (!dev) return;
    uint8_t fill = invert ? 0xFF : 0x00;

    for (int p = 0; p < dev->_pages; ++p) {
        memset(dev->_page[p]._segs, fill, dev->_width);
        dev->_page[p]._valid = true;
    }

    ssd1306_show_buffer(dev);
}

void ssd1306_contrast(SSD1306_t *dev, int contrast)
{
    if (!dev) return;
    uint8_t cmds[2] = {OLED_CMD_SET_CONTRAST, (uint8_t)contrast};

    xSemaphoreTake(ssd1306_mutex, portMAX_DELAY);
    ssd1306_write_command_stream(dev, cmds, 2);
    xSemaphoreGive(ssd1306_mutex);
}

// -----------------------------------------------------------------------------
// Text rendering
// -----------------------------------------------------------------------------
static inline const uint8_t* ssd1306_get_glyph(char c)
{
    if (c < 0x20 || c > 0x7E) c = ' ';
    return font5x7[c - 0x20];
}

static inline void ssd1306_calc_text_box(
    int page,
    int seg,
    int text_len,
    int padding,
    int *x,
    int *y,
    int *w,
    int *h
) {
    *x = seg - padding;
    *y = page * SSD1306_PAGE_HEIGHT - padding;
    *w = text_len * SSD1306_CHAR_WIDTH + padding * 2;
    *h = SSD1306_PAGE_HEIGHT + padding * 2;
}

// Render text at given page (row of 8 pixels) and column 0.
// Note: this does not wrap to next page.
void ssd1306_display_text(SSD1306_t *dev, int page, int seg, const char *text, int text_len, bool invert)
{
    if (!dev || !text) return;
    if (page < 0 || page >= dev->_pages) return;
    if (seg < 0 || seg >= dev->_width) return;

    int col = seg;
    for (int i = 0; i < text_len && text[i]; ++i) {
        const uint8_t *glyph = ssd1306_get_glyph(text[i]);

        if (col + 6 > dev->_width) break;

        for (int x = 0; x < 5; ++x) {
            uint8_t v = glyph[x];
            dev->_page[page]._segs[col++] = invert ? ~v : v;
        }
        dev->_page[page]._segs[col++] = invert ? 0xFF : 0x00; // spacing
    }

    dev->_page[page]._valid = true;
}

void ssd1306_display_text_box(
    SSD1306_t *dev,
    int page,
    int seg,
    const char *text,
    int text_len,
    bool invert,
    int padding
) {
    if (!dev || !text) return;
    if (page < 0 || page >= dev->_pages) return;
    if (seg < 0 || seg >= dev->_width) return;

    int max_chars = (dev->_width - seg) / SSD1306_CHAR_WIDTH;
    if (text_len > max_chars) text_len = max_chars;

    // 1) Clear text area
    uint8_t bg = invert ? 0xFF : 0x00;
    for (int x = seg; x < seg + text_len * SSD1306_CHAR_WIDTH; ++x) {
        dev->_page[page]._segs[x] = bg;
    }

    // 2) Draw text
    ssd1306_display_text(dev, page, seg, text, text_len, invert);

    // 3) Calculate and draw box
    int x, y, w, h;
    ssd1306_calc_text_box(page, seg, text_len, padding, &x, &y, &w, &h);
    ssd1306_draw_rect(dev, x, y, w, h, invert);

    dev->_page[page]._valid = true;
}

// Render text inside a box (page + column range).
// - seg: starting column (x)
// - box_width: width in pixels
// - text_len: max chars to render
// - invert: invert pixels inside box
// - delay: optional delay after update
void ssd1306_display_text_box1(SSD1306_t *dev, int page, int seg, const char *text, int box_width, int text_len, bool invert)
{
    if (!dev || !text) return;
    if (page < 0 || page >= dev->_pages) return;
    if (seg < 0) seg = 0;
    if (box_width <= 0) return;
    if (seg >= dev->_width) return;

    int height = 8;
    int padding = 2;
    int w = box_width;
    if (seg + w > dev->_width) w = dev->_width - seg;

    // Clear box area first
    uint8_t bg = invert ? 0xFF : 0x00;
    for (int x = seg; x < seg + w; ++x) {
        dev->_page[page]._segs[x] = bg;
    }

    // Render clipped text
    int max_chars = w / 6; // 5px glyph + 1px spacing
    if (text_len > max_chars) text_len = max_chars;

    int col = seg;
    for (int i = 0; i < text_len && text[i]; ++i) {
        const uint8_t *glyph = ssd1306_get_glyph(text[i]);
        if (col + 6 > seg + w) break;

        for (int x = 0; x < 5; ++x) {
            uint8_t v = glyph[x];
            dev->_page[page]._segs[col++] = invert ? ~v : v;
        }
        dev->_page[page]._segs[col++] = invert ? 0xFF : 0x00;
    }

    ssd1306_draw_rect(dev, seg - padding, (page * 8) - 2, ((text_len+1) * 5) + padding*2, height + 4, invert);

    dev->_page[page]._valid = true;
}

// For future use: scrolling or marquee text inside a box.
void ssd1306_display_text_box2(SSD1306_t *dev, int page, int x, const char *text, int width, int len, bool invert, int padding)
{
    int height = 8;
    ssd1306_draw_rect(dev, x - padding, page * 8, width + padding * 2, height, false);

    ssd1306_display_text(dev, page, x, text, len, invert);
}

// -----------------------------------------------------------------------------
// Image / graphics helpers
// -----------------------------------------------------------------------------
void ssd1306_display_image(SSD1306_t *dev, int page, int seg, const uint8_t *image, int width)
{
    if (!dev || !image) return;
    if (page < 0 || page >= dev->_pages) return;
    if (seg < 0) seg = 0;

    int copy_len = width;
    if (seg + copy_len > dev->_width) copy_len = dev->_width - seg;

    memcpy(dev->_page[page]._segs + seg, image, copy_len);
    dev->_page[page]._valid = true;

    // Push that page to display
    xSemaphoreTake(ssd1306_mutex, portMAX_DELAY);
    if (ssd1306_set_page_address_cmds(dev, page) == ESP_OK) {
        ssd1306_write_data_stream(dev, dev->_page[page]._segs, dev->_width);
    }
    xSemaphoreGive(ssd1306_mutex);
}

// -----------------------------------------------------------------------------
// 2048-specific helpers (optional)
// -----------------------------------------------------------------------------
// Draw a filled rectangle in pixel coordinates.
void ssd1306_draw_rect(SSD1306_t *dev, int x, int y, int w, int h, bool fill)
{
    if (!dev) return;
    if (fill) {
        ssd1306_fill_rect_raw(dev, x, y, w, h, 1);
    } else {
        // outline
        for (int i = 0; i < w; ++i) {
            ssd1306_set_pixel_raw(dev, x + i, y, 1);
            ssd1306_set_pixel_raw(dev, x + i, y + h - 1, 1);
        }
        for (int i = 0; i < h; ++i) {
            ssd1306_set_pixel_raw(dev, x, y + i, 1);
            ssd1306_set_pixel_raw(dev, x + w - 1, y + i, 1);
        }
    }
}

// -----------------------------------------------------------------------------
// Debug / stubs
// -----------------------------------------------------------------------------
void ssd1306_dump(SSD1306_t dev) { (void)dev; }
void ssd1306_dump_page(SSD1306_t *dev, int page, int seg) { (void)dev; (void)page; (void)seg; }

// End of file