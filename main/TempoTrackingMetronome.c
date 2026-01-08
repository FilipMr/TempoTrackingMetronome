#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_check.h"
#include "driver/i2s_std.h"
#include "sdkconfig.h"

#define STD_BCLK_IO1        26
#define STD_WS_IO1          25
#define STD_DIN_IO1         33

#define BUFF_SIZE           2048

static i2s_chan_handle_t rx_handle;

static void i2s_read_task(void *args) {
    uint8_t *r_buf = (uint8_t *)calloc(1, BUFF_SIZE);
    assert(r_buf);
    size_t r_bytes = 0;

    ESP_ERROR_CHECK(i2s_channel_enable(rx_handle));

    while (1) {
        if (i2s_channel_read(rx_handle, r_buf, BUFF_SIZE, &r_bytes, 1000) == ESP_OK) {
            printf("Read Task: i2s read %d bytes\n-----------------------------------\n", r_bytes);
            printf("[0] %x [1] %x [2] %x [3] %x\n[4] %x [5] %x [6] %x [7] %x\n\n",
                   r_buf[0], r_buf[1], r_buf[2], r_buf[3], r_buf[4], r_buf[5], r_buf[6], r_buf[7]);
        } else {
            printf("Read Task: i2s read failed\n");
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
    free(r_buf);
    vTaskDelete(NULL);
}

void app_main(void)
{

}
