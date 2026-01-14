#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_check.h"
#include "driver/i2s_std.h"
#include "sdkconfig.h"

#include "BTT.h"

#define STD_BCLK_IO1        26
#define STD_WS_IO1          25
#define STD_DIN_IO1         33

#define BTT_SAMPLE_RATE     44100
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

static void i2s_simplex_setup(void) {
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, NULL, &rx_handle));
    
    i2s_std_config_t std_rx_cfg = {
    // .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),
    .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(BTT_SAMPLE_RATE),
    .slot_cfg = I2S_STD_MSB_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),
    .gpio_cfg = {
        .mclk = I2S_GPIO_UNUSED,
        .bclk = STD_BCLK_IO1,
        .ws = STD_WS_IO1,
        .dout = I2S_GPIO_UNUSED,
        .din = STD_DIN_IO1,
        .invert_flags = {
            .mclk_inv = false,
            .bclk_inv = false,
            .ws_inv = false,
            },
        },
    };

    std_rx_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_RIGHT;
    
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(rx_handle, &std_rx_cfg));
}

void app_main(void){
    i2s_simplex_setup();

    xTaskCreate(i2s_read_task, "i2s_read_task", 4096, NULL, 5, NULL);
}
