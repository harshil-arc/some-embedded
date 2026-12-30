#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "esp_err.h"
#include "esp_log.h"

#define BAUDRATE        115200
#define TX_PIN          17
#define RX_PIN          16
#define PORT_NUM        UART_NUM_2
#define CONSOLE_PORT    UART_NUM_0
#define BUF_SIZE        1024

static const char *TAG = "uart_user_input";

void app_main(void)
{
    // 1. Install driver for UART_NUM_2 (TX/RX pins 17 & 16)
    ESP_ERROR_CHECK(uart_driver_install(PORT_NUM, BUF_SIZE * 2, 0, 0, NULL, 0));

    uart_config_t uart_config = {
        .baud_rate  = BAUDRATE,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_param_config(PORT_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(PORT_NUM, TX_PIN, RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    // 2. Install driver for UART_NUM_0 (USB Serial Monitor) to read keyboard input
    ESP_ERROR_CHECK(uart_driver_install(CONSOLE_PORT, BUF_SIZE * 2, 0, 0, NULL, 0));

    uint8_t input_buf[BUF_SIZE];
    uint8_t rx_data[BUF_SIZE];
    int idx = 0;

    printf("\nType a message and press Enter to transmit over UART2:\n> ");
    fflush(stdout);

    while (1) {
        uint8_t ch;
        // Read 1 character at a time from the PC Serial Monitor (wait 20 ms)
        int read_len = uart_read_bytes(CONSOLE_PORT, &ch, 1, pdMS_TO_TICKS(20));

        if (read_len > 0) {
            // Echo typed character back so you can see what you're typing
            uart_write_bytes(CONSOLE_PORT, (const char *)&ch, 1);

            // Check if Enter (\r or \n) was pressed
            if (ch == '\r' || ch == '\n') {
                if (idx > 0) {
                    input_buf[idx] = '\0'; // Null-terminate user message
                    printf("\n");

                    // 3. Transmit user's message out on UART2 TX (GPIO 17)
                    uart_write_bytes(PORT_NUM, (const char *)input_buf, idx);
                    ESP_ERROR_CHECK(uart_wait_tx_done(PORT_NUM, pdMS_TO_TICKS(100)));
                    ESP_LOGI(TAG, "Sent on TX (GPIO %d): %s", TX_PIN, (char *)input_buf);

                    // 4. Receive message on UART2 RX (GPIO 16)
                    int rx_len = uart_read_bytes(PORT_NUM, rx_data, BUF_SIZE - 1, pdMS_TO_TICKS(100));
                    if (rx_len > 0) {
                        rx_data[rx_len] = '\0';
                        ESP_LOGI(TAG, "Received on RX (GPIO %d) (%d bytes): %s", RX_PIN, rx_len, (char *)rx_data);
                    } else {
                        ESP_LOGW(TAG, "No data received. Check jumper wire between GPIO %d and GPIO %d.", TX_PIN, RX_PIN);
                    }

                    idx = 0; // Reset buffer for next message
                    printf("\n> ");
                    fflush(stdout);
                }
            } else if (ch == '\b' || ch == 127) {
                // Handle Backspace key
                if (idx > 0) {
                    idx--;
                }
            } else if (idx < BUF_SIZE - 1) {
                // Store normal character into buffer
                input_buf[idx++] = ch;
            }
        }
    }
}
