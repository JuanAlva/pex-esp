#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/i2c.h"

// #define I2C_SLAVE_ADDR 0x68
#define SENSOR1_ADDR 0x5A
#define SENSOR2_ADDR 0x5B
#define REG_TEMP_OBJ 0x07
#define REG_TEMP_AMB 0x06

#define TIMEOUT_MS 1000
#define DELAY_MS 1000

static const char *TAG = "i2c";

static esp_err_t set_i2c(void)
{
    i2c_config_t i2c_config = {};

    i2c_config.mode = I2C_MODE_MASTER;
    i2c_config.sda_io_num = 21;
    i2c_config.scl_io_num = 22;
    i2c_config.sda_pullup_en = true;
    i2c_config.scl_pullup_en = true;
    i2c_config.master.clk_speed = 400000; // importante verificar velocidad max en ds de componente
    i2c_config.clk_flags = 0;

    ESP_ERROR_CHECK(i2c_param_config(I2C_NUM_0, &i2c_config));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, ESP_INTR_FLAG_LEVEL1));

    return ESP_OK;
}

uint16_t read_mlx90614(uint8_t addr, uint8_t reg)
{
    uint8_t data[3];
    i2c_master_write_read_device(I2C_NUM_0,
                                 addr,
                                 &reg,
                                 1,
                                 data,
                                 3,
                                 pdMS_TO_TICKS(TIMEOUT_MS));

    // combina los dos primeros bytes en un valor de 16 bits
    uint16_t raw = (data[1] << 8) | data[0];
    return raw;
}

void app_main(void)
{

    ESP_ERROR_CHECK(set_i2c());

    while (1)
    {
        uint16_t raw1 = read_mlx90614(SENSOR1_ADDR, REG_TEMP_OBJ);
        uint16_t raw2 = read_mlx90614(SENSOR2_ADDR, REG_TEMP_OBJ);

        float temp1 = (raw1 * 0.02) - 273.15; // conversion segun datasheet
        float temp2 = (raw2 * 0.02) - 273.15;

        //ESP_LOG_BUFFER_HEX(TAG, rx_data, 12);
        ESP_LOGI("MLX", "Sensor1: %.2f ^C | Sensor2: %.2f ^C", temp1, temp2);

        vTaskDelay(pdMS_TO_TICKS(DELAY_MS));
    }
}