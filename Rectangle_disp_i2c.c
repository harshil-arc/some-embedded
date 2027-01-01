#include <stdio.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

#define SDA_PIN 21
#define SCL_PIN 22
#define OLED_ADDRESS 0x3C

void app_main(void)
{
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = SCL_PIN,
        .sda_io_num = SDA_PIN,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    i2c_master_bus_handle_t bus_handle;

    ESP_ERROR_CHECK(
        i2c_new_master_bus(&i2c_mst_config, &bus_handle)
    );

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = OLED_ADDRESS,
        .scl_speed_hz = 100000,
    };

    i2c_master_dev_handle_t dev_handle;

    ESP_ERROR_CHECK(
        i2c_master_bus_add_device(
            bus_handle, &dev_cfg, &dev_handle
        )
    );
	uint8_t command[] = {0x40, 0xFF};
	uint8_t oled_init_commands[] = {
	    0x00,       // Command control byte

	    0xAE,       // Display OFF
	    0xD5, 0x80, // Display clock
	    0xA8, 0x3F, // Multiplex ratio: 64
	    0xD3, 0x00, // Display offset
	    0x40,        // Start line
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

	ESP_ERROR_CHECK(
	    i2c_master_transmit(
	        dev_handle,
	        oled_init_commands,
	        sizeof(oled_init_commands),
	        -1
	    )
	);
	ESP_ERROR_CHECK(
	    i2c_master_transmit(
	        dev_handle,
	        command,
	        sizeof(command),
	        -1
	    )
	);
}
