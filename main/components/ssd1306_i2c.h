#ifndef GAME_IN_HEAP_SSD1306_I2C_H
#define GAME_IN_HEAP_SSD1306_I2C_H

#include <stddef.h>
#include <stdint.h>
#include <driver/i2c_types.h>

/* Control byte for i2c
Co : bit 8 : Continuation Bit
 * 1 = no-continuation (only one byte to follow)
 * 0 = the controller should expect a stream of bytes.
D/C# : bit 7 : Data/Command Select bit
 * 1 = the next byte or byte stream will be Data.
 * 0 = a Command byte or byte stream will be coming up next.
 Bits 6-0 will be all zeros.
Usage:
0x80 : Single Command byte
0x00 : Command Stream
0xC0 : Single Data byte
0x40 : Data Stream
*/
#define OLED_CONTROL_BYTE_CMD_SINGLE    0x80
#define OLED_CONTROL_BYTE_CMD_STREAM    0x00
#define OLED_CONTROL_BYTE_DATA_SINGLE   0xC0
#define OLED_CONTROL_BYTE_DATA_STREAM   0x40

// Fundamental commands (pg.28)
#define OLED_CMD_SET_CONTRAST           0x81    // follow with 0x7F
#define OLED_CMD_DISPLAY_RAM            0xA4
#define OLED_CMD_DISPLAY_ALLON          0xA5
#define OLED_CMD_DISPLAY_NORMAL         0xA6
#define OLED_CMD_DISPLAY_INVERTED       0xA7
#define OLED_CMD_DISPLAY_OFF            0xAE
#define OLED_CMD_DISPLAY_ON             0xAF

// Addressing Command Table (pg.30)
#define OLED_CMD_SET_MEMORY_ADDR_MODE   0x20
#define OLED_CMD_SET_HORI_ADDR_MODE     0x00    // Horizontal Addressing Mode
#define OLED_CMD_SET_VERT_ADDR_MODE     0x01    // Vertical Addressing Mode
#define OLED_CMD_SET_PAGE_ADDR_MODE     0x02    // Page Addressing Mode
#define OLED_CMD_SET_COLUMN_RANGE       0x21    // can be used only in HORZ/VERT mode - follow with 0x00 and 0x7F = COL127
#define OLED_CMD_SET_PAGE_RANGE         0x22    // can be used only in HORZ/VERT mode - follow with 0x00 and 0x07 = PAGE7

// Hardware Config (pg.31)
#define OLED_CMD_SET_DISPLAY_START_LINE 0x40
#define OLED_CMD_SET_SEGMENT_REMAP_0    0xA0
#define OLED_CMD_SET_SEGMENT_REMAP_1    0xA1
#define OLED_CMD_SET_MUX_RATIO          0xA8    // follow with 0x3F = 64 MUX
#define OLED_CMD_SET_COM_SCAN_MODE      0xC8
#define OLED_CMD_SET_DISPLAY_OFFSET     0xD3    // follow with 0x00
#define OLED_CMD_SET_COM_PIN_MAP        0xDA    // follow with 0x12
#define OLED_CMD_NOP                    0xE3    // NOP

// Timing and Driving Scheme (pg.32)
#define OLED_CMD_SET_DISPLAY_CLK_DIV    0xD5    // follow with 0x80
#define OLED_CMD_SET_PRECHARGE          0xD9    // follow with 0xF1
#define OLED_CMD_SET_VCOMH_DESELCT      0xDB    // follow with 0x30

// Charge Pump (pg.62)
#define OLED_CMD_SET_CHARGE_PUMP        0x8D    // follow with 0x14

// Scrolling Command
#define OLED_CMD_HORIZONTAL_RIGHT       0x26
#define OLED_CMD_HORIZONTAL_LEFT        0x27
#define OLED_CMD_CONTINUOUS_SCROLL      0x29
#define OLED_CMD_DEACTIVE_SCROLL        0x2E
#define OLED_CMD_ACTIVE_SCROLL          0x2F
#define OLED_CMD_VERTICAL               0xA3

#define I2C_ADDRESS 0x3C
#define SSD1306_MAX_PAGES 8

#define OLED_DRAW_UPPER_RIGHT 0x01
#define OLED_DRAW_UPPER_LEFT  0x02
#define OLED_DRAW_LOWER_LEFT  0x04
#define OLED_DRAW_LOWER_RIGHT 0x08
#define OLED_DRAW_ALL (OLED_DRAW_UPPER_RIGHT|OLED_DRAW_UPPER_LEFT|OLED_DRAW_LOWER_RIGHT|OLED_DRAW_LOWER_LEFT)

#define SSD1306_FONT_WIDTH		5
#define SSD1306_FONT_SPACING	1
#define SSD1306_CHAR_WIDTH		(SSD1306_FONT_WIDTH + SSD1306_FONT_SPACING)
#define SSD1306_PAGE_HEIGHT		8

typedef struct {
    bool _valid;          // whether the page buffer has been modified
    int _segLen;          // width in bytes (usually 128)
    uint8_t _segs[128];   // page buffer (one byte per column)
} PAGE_t;

// -----------------------------------------------------------------------------
// Device structure
// -----------------------------------------------------------------------------
typedef struct {
    int _address;                  // I2C address
    int _width;                    // 128
    int _height;                   // 32 or 64
    int _pages;                    // height/8
    int _dc;                       // unused (kept for compatibility)
    bool _scEnable;                // unused (scroll state)
    int _scStart;                  // unused
    int _scEnd;                    // unused
    int _scDirection;              // unused
    PAGE_t _page[SSD1306_MAX_PAGES];
    bool _flip;                    // unused (flip support can be added)

    i2c_port_t _i2c_num;
    i2c_master_bus_handle_t _i2c_bus_handle; // unused (kept for compatibility)
    i2c_master_dev_handle_t _i2c_dev_handle; // unused (kept for compatibility)
} SSD1306_t;

// -----------------------------------------------------------------------------
// Initialization / config
// -----------------------------------------------------------------------------
void ssd1306_init(SSD1306_t *dev, int width, int height);
int ssd1306_get_width(SSD1306_t *dev);
int ssd1306_get_height(SSD1306_t *dev);
int ssd1306_get_pages(SSD1306_t *dev);

// I2C setup
void i2c_master_init(SSD1306_t *dev, int16_t sda, int16_t scl, int16_t reset);
void i2c_device_add(SSD1306_t *dev, i2c_port_t i2c_num, int16_t reset, uint16_t i2c_address);

// -----------------------------------------------------------------------------
// Buffer management
// -----------------------------------------------------------------------------
void ssd1306_set_buffer(SSD1306_t *dev, const uint8_t *buffer);
void ssd1306_get_buffer(SSD1306_t *dev, uint8_t *buffer);
void ssd1306_set_page(SSD1306_t *dev, int page, const uint8_t *buffer);
void ssd1306_get_page(SSD1306_t *dev, int page, uint8_t *buffer);

// -----------------------------------------------------------------------------
// Display update
// -----------------------------------------------------------------------------
void ssd1306_show_buffer(SSD1306_t *dev);
int ssd1306_get_fps();

// -----------------------------------------------------------------------------
// Screen primitives
// -----------------------------------------------------------------------------
void ssd1306_clear_screen(SSD1306_t *dev, bool invert);
void ssd1306_contrast(SSD1306_t *dev, int contrast);

// Pixel/graphics primitives (internal but exposed for 2048 UI)
void ssd1306_draw_rect(SSD1306_t *dev, int x, int y, int w, int h, bool fill);

// -----------------------------------------------------------------------------
// Text rendering
// -----------------------------------------------------------------------------
void ssd1306_display_text(SSD1306_t *dev, int page, int seg, const char *text, int text_len, bool invert);
void ssd1306_display_text_box(SSD1306_t *dev, int page, int seg, const char *text, int text_len, bool invert, int padding);
void ssd1306_display_text_box1(SSD1306_t *dev, int page, int seg, const char *text, int box_width, int text_len, bool invert);
void ssd1306_display_text_box2(SSD1306_t *dev, int page, int x, const char *text, int width, int len, bool invert, int padding);

// -----------------------------------------------------------------------------
// Image / graphics helpers
// -----------------------------------------------------------------------------
void ssd1306_display_image(SSD1306_t *dev, int page, int seg, const uint8_t *image, int width);

// -----------------------------------------------------------------------------
// Debug / stubs
// -----------------------------------------------------------------------------
void ssd1306_dump(SSD1306_t dev);
void ssd1306_dump_page(SSD1306_t *dev, int page, int seg);

static const uint8_t font5x7[][5] = {
	{0x00,0x00,0x00,0x00,0x00}, // space
	{0x00,0x00,0x5F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00}, {0x14,0x7F,0x14,0x7F,0x14},
	{0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62}, {0x36,0x49,0x55,0x22,0x50},
	{0x00,0x05,0x03,0x00,0x00}, {0x00,0x1C,0x22,0x41,0x00}, {0x00,0x41,0x22,0x1C,0x00},
	{0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08}, {0x00,0x50,0x30,0x00,0x00},
	{0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00}, {0x20,0x10,0x08,0x04,0x02},
	{0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00}, {0x42,0x61,0x51,0x49,0x46},
	{0x21,0x41,0x45,0x4B,0x31}, {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39},
	{0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03}, {0x36,0x49,0x49,0x49,0x36},
	{0x06,0x49,0x49,0x29,0x1E},
	// ... remaining glyphs omitted for brevity
};

#endif //GAME_IN_HEAP_SSD1306_I2C_H