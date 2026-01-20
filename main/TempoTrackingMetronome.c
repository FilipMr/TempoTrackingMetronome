#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <assert.h>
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
#define BYTES_PER_SAMPLE    sizeof(int32_t)
#define SAMPLES_PER_READ    (BUFF_SIZE / BYTES_PER_SAMPLE)
#define MIC_SAMPLE_BITS     24
#define MIC_SAMPLE_LEFT_JUSTIFIED 1
#define MIC_SAMPLE_SIGN_SHIFT (32 - MIC_SAMPLE_BITS)
#define MIC_SAMPLE_SCALE    (1.0f / (float)(1U << (MIC_SAMPLE_BITS - 1)))
#define BTT_YIELD_EVERY_N_READS 16

static i2s_chan_handle_t rx_handle;

static inline int32_t mic_sample_to_s32(int32_t raw) {
#if MIC_SAMPLE_LEFT_JUSTIFIED
    return raw >> MIC_SAMPLE_SIGN_SHIFT;
#else
    return (raw << MIC_SAMPLE_SIGN_SHIFT) >> MIC_SAMPLE_SIGN_SHIFT;
#endif
}

static void i2s_read_task(void *args) {
    BTT *btt = (BTT *)args;
    int32_t *r_buf = (int32_t *)calloc(1, BUFF_SIZE);
    dft_sample_t *samples = (dft_sample_t *)calloc(SAMPLES_PER_READ, sizeof(dft_sample_t));
    assert(r_buf);
    assert(samples);
    size_t r_bytes = 0;
    uint32_t read_count = 0;

    ESP_ERROR_CHECK(i2s_channel_enable(rx_handle));

    while (1) {
        if (i2s_channel_read(rx_handle, r_buf, BUFF_SIZE, &r_bytes, portMAX_DELAY) == ESP_OK) {
            size_t sample_count = r_bytes / BYTES_PER_SAMPLE;
            for (size_t i = 0; i < sample_count; ++i) {
                samples[i] = (dft_sample_t)mic_sample_to_s32(r_buf[i]) * MIC_SAMPLE_SCALE;
            }
            btt_process(btt, samples, (int)sample_count);
            printf("%0.2f\n", btt_get_tempo_bpm(btt));
            if ((++read_count % BTT_YIELD_EVERY_N_READS) == 0) {
                vTaskDelay(pdMS_TO_TICKS(1));
            }
        }
    }
    free(r_buf);
    free(samples);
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

    BTT *btt = btt_new_default();
    assert(btt);

    xTaskCreate(i2s_read_task, "i2s_read_task", 4096, btt, 5, NULL);
}
