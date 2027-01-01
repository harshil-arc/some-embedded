#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

#define SDA_PIN 21
#define SCL_PIN 22
#define OLED_ADDRESS 0x3C

#define OLED_WIDTH 128
#define OLED_HEIGHT 64
#define OLED_PAGES (OLED_HEIGHT / 8)

// 1024-byte framebuffer (128 columns * 8 pages)
static uint8_t framebuffer[OLED_WIDTH * OLED_PAGES];

void set_pixel(int x, int y, bool on) {
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) {
        return;
    }
    int page = y / 8;
    int bit = y % 8;
    int index = page * OLED_WIDTH + x;

    if (on) {
        framebuffer[index] |= (1 << bit);
    } else {
        framebuffer[index] &= ~(1 << bit);
    }
}

void draw_rect(int x, int y, int w, int h, bool on) {
    // Top and bottom horizontal lines
    for (int i = x; i < x + w; i++) {
        set_pixel(i, y, on);
        set_pixel(i, y + h - 1, on);
    }
    // Left and right vertical lines
    for (int j = y; j < y + h; j++) {
        set_pixel(x, j, on);
        set_pixel(x + w - 1, j, on);
    }
}

void oled_update(i2c_master_dev_handle_t dev_handle) {
    // Set column address range (0 to 127) and page address range (0 to 7)
    uint8_t addr_cmds[] = {
        0x00,
        0x21, 0x00, 0x7F, // Column 0 to 127
        0x22, 0x00, 0x07  // Page 0 to 7
    };
    ESP_ERROR_CHECK(i2c_master_transmit(dev_handle, addr_cmds, sizeof(addr_cmds), -1));

    // Prefix pixel data with 0x40 (data control byte)
    uint8_t tx_buf[1 + sizeof(framebuffer)];
    tx_buf[0] = 0x40;
    memcpy(&tx_buf[1], framebuffer, sizeof(framebuffer));

    ESP_ERROR_CHECK(i2c_master_transmit(dev_handle, tx_buf, sizeof(tx_buf), -1));
}

void app_main(void) {
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = SCL_PIN,
        .sda_io_num = SDA_PIN,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus_handle;
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_mst_config, &bus_handle));

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = OLED_ADDRESS,
        .scl_speed_hz = 100000,
    };
    i2c_master_dev_handle_t dev_handle;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_handle, &dev_cfg, &dev_handle));

    uint8_t oled_init_commands[] = {
        0x00,       // Command control byte
        0xAE,       // Display OFF
        0xD5, 0x80, // Display clock
        0xA8, 0x3F, // Multiplex ratio: 64
        0xD3, 0x00, // Display offset
        0x40,       // Start line
        0x8D, 0x14, // Enable charge pump
        0x20, 0x00, // Horizontal addressing mode
        0xA1,       // Segment remap
        0xC8,       // COM scan direction
        0xDA, 0x12, // COM pin configuration
        0x81, 0x7F, // Contrast
        0xD9, 0xF1, // Pre-charge period
        0xDB, 0x40, // VCOMH level
        0xA4,       // Display follows RAM
        0xA6,       // Normal display
        0xAF        // Display ON
    };
    ESP_ERROR_CHECK(i2c_master_transmit(dev_handle, oled_init_commands, sizeof(oled_init_commands), -1));

    // 1. Clear the framebuffer (removes random snow)
    memset(framebuffer, 0x00, sizeof(framebuffer));

    // 2. Draw a rectangle at (x=20, y=15) with width=60, height=30
    draw_rect(20, 15, 60, 30, true);

    // 3. Push the framebuffer to the OLED
    oled_update(dev_handle);
}
