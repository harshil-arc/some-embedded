#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_err.h"

#define LED_PIN GPIO_NUM_2

void app_main(void)
{
    gpio_config_t io_config = {
        .pin_bit_mask = (1ULL << LED_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    ESP_ERROR_CHECK(gpio_config(&io_config));

    char command[20];
    int index = 0;

    printf("Type ON or OFF and press Enter:\n");

    while (1) {
        int c = getchar();

        if (c == EOF) {
            vTaskDelay(pdMS_TO_TICKS(20)); // Wait when no key is pressed
            continue;
        }

        // Check if Enter key was pressed
        if (c == '\n' || c == '\r') {
            if (index > 0) {
                command[index] = '\0'; // End the string

                if (strcmp(command, "O") == 0) {
                    gpio_set_level(LED_PIN, 1);
                    printf("\nLED turned ON\n");
                } else if (strcmp(command, "F") == 0) {
                    gpio_set_level(LED_PIN, 0);
                    printf("\nLED turned OFF\n");
                } else {
                    printf("\nInvalid command: %s\n", command);
                }
                index = 0; // Reset buffer for next command
            }
        } else if (index < sizeof(command) - 1) {
            command[index++] = toupper((unsigned char)c); // Convert to uppercase and store
            putchar(c); // Echo the typed character back to your screen
            fflush(stdout);
        }
    }
}
