#include "main.h"
#include "dht20.h"
#include "global.h"
#include <stdint.h>

#define DHT20_ADDRESS        (0x38U << 1)
#define DHT20_CONVERSION_MS  80U
#define DHT20_SAMPLE_MS      1000U
#define DHT20_I2C_TIMEOUT   10U

typedef enum { DHT_IDLE, DHT_WAIT, DHT_READ } DhtState;
static DhtState state = DHT_IDLE;
static uint32_t started_ms;
static uint32_t last_sample_ms;
static uint8_t have_sample;

/* CRC-8 for DHT20: polynomial 0x31, initial value 0xFF. */
static uint8_t dht20_crc8(const uint8_t *data, uint32_t size)
{
    uint8_t crc = 0xFFU;
    for (uint32_t i = 0; i < size; ++i)
    {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; ++bit)
            crc = (crc & 0x80U) ? (uint8_t)((crc << 1) ^ 0x31U)
                                : (uint8_t)(crc << 1);
    }
    return crc;
}

void dht20_init(void)
{
    dht20_temp = 0.0f;
    dht20_humi = 0.0f;
    state = DHT_IDLE;
    started_ms = HAL_GetTick();
    last_sample_ms = started_ms;
    have_sample = 0U;
}

/* Call this task every 100 ms (10 scheduler ticks) to permit >=80ms wait. */
void dht20_read_task(void)
{
    uint32_t now = HAL_GetTick();
    switch (state)
    {
        case DHT_IDLE:
        {
            if (have_sample && (uint32_t)(now - last_sample_ms) < DHT20_SAMPLE_MS)
                break;
            uint8_t command[3] = {0xAC, 0x33, 0x00};
            if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDRESS,
                                       command, sizeof(command), DHT20_I2C_TIMEOUT) == HAL_OK)
            {
                started_ms = now;
                last_sample_ms = now;
                have_sample = 1U;
                state = DHT_WAIT;
            }
            break;
        }
        case DHT_WAIT:
            if ((uint32_t)(now - started_ms) >= DHT20_CONVERSION_MS)
                state = DHT_READ;
            break;
        case DHT_READ:
        {
            uint8_t data[7];
            if (HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDRESS,
                                       data, sizeof(data), DHT20_I2C_TIMEOUT) == HAL_OK &&
                (data[0] & 0x80U) == 0U &&
                dht20_crc8(data, 6U) == data[6])
            {
                uint32_t hum = ((uint32_t)data[1] << 12) |
                               ((uint32_t)data[2] << 4) | (data[3] >> 4);
                uint32_t tmp = ((uint32_t)(data[3] & 0x0FU) << 16) |
                               ((uint32_t)data[4] << 8) | data[5];
                dht20_humi = (float)hum * (100.0f / 1048576.0f);
                dht20_temp = (float)tmp * (200.0f / 1048576.0f) - 50.0f;
            }
            /* On communication/CRC error, retain last valid values. */
            state = DHT_IDLE;
            break;
        }
    }
}
