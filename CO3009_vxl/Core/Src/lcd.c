#include "main.h"
#include "lcd.h"
#include "global.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LCD_ADDRESS     (0x21 << 1)

#define LCD_RS          0x01
#define LCD_RW          0x02
#define LCD_EN          0x04
#define LCD_BACKLIGHT   0x08

static void lcd_write_byte(uint8_t data)
{
    HAL_I2C_Master_Transmit(&hi2c1,
                            LCD_ADDRESS,
                            &data,
                            1,
                            10);
}

static void lcd_write_nibble(uint8_t nibble, uint8_t rs)
{
    uint8_t data = (nibble << 4) | LCD_BACKLIGHT;

    if (rs)
    {
        data |= LCD_RS;
    }

    lcd_write_byte(data);              // EN low
    lcd_write_byte(data | LCD_EN);     // EN high
    lcd_write_byte(data);              // EN low again
}

static void lcd_send_byte(uint8_t value, uint8_t rs)
{
    lcd_write_nibble(value >> 4, rs);
    lcd_write_nibble(value & 0x0F, rs);
}

/* Cache previous full 16-character lines to reduce I2C transfers. */
static char lcd_previous[2][17] = {{0}};
static uint8_t lcd_valid[2] = {0, 0};

void lcd_clear(void)
{
    lcd_send_byte(0x01, 0);
    HAL_Delay(2);
    lcd_valid[0] = 0U;
    lcd_valid[1] = 0U;
}

static void lcd_set_cursor(uint8_t row, uint8_t column)
{
    uint8_t address;

    if (row == 0)
        address = 0x00 + column;
    else
        address = 0x40 + column;

    lcd_send_byte(0x80 | address, 0);
}


static void lcd_write_line(uint8_t row, const char *text)
{
    if (row >= 2U || text == NULL) return;
    char line[17];
    uint8_t i = 0U;
    for (; i < 16U && text[i] != '\0'; ++i) line[i] = text[i];
    for (; i < 16U; ++i) line[i] = ' ';
    line[16] = '\0';

    if (lcd_valid[row] && memcmp(line, lcd_previous[row], 16U) == 0)
        return;

    lcd_set_cursor(row, 0U);
    for (i = 0U; i < 16U; ++i) lcd_send_byte((uint8_t)line[i], 1U);
    memcpy(lcd_previous[row], line, 17U);
    lcd_valid[row] = 1U;
}

static void lcd_write_environment(void)
{
    char line[17];

    int temp = (int)(dht20_temp * 10);
    int humi = (int)(dht20_humi * 10);

    snprintf(line, sizeof(line),
             "T:%d.%dC H:%d.%d%%",
             temp / 10,
             abs(temp % 10),
             humi / 10,
             abs(humi % 10));

    lcd_write_line(1, line);
}

void lcd_update_task(void)
{
    char line[17];

    switch (status)
    {
        case AUTO_RED1_GREEN2:
            snprintf(line, sizeof(line),
                     "AUTO R:%02d G:%02d",
                     count_road1,
                     count_road2);
            lcd_write_line(0, line);
            lcd_write_environment();
            break;

        case AUTO_RED1_AMBER2:
            snprintf(line, sizeof(line),
                     "AUTO R:%02d A:%02d",
                     count_road1,
                     count_road2);
            lcd_write_line(0, line);
            lcd_write_environment();
            break;

        case AUTO_GREEN1_RED2:
            snprintf(line, sizeof(line),
                     "AUTO G:%02d R:%02d",
                     count_road1,
                     count_road2);
            lcd_write_line(0, line);
            lcd_write_environment();
            break;

        case AUTO_AMBER1_RED2:
            snprintf(line, sizeof(line),
                     "AUTO A:%02d R:%02d",
                     count_road1,
                     count_road2);
            lcd_write_line(0, line);
            lcd_write_environment();
            break;

        case MAN_RED1_GREEN2:
            lcd_write_line(0, "MAN R G");
            lcd_write_environment();
            break;

        case MAN_RED1_AMBER2:
            lcd_write_line(0, "MAN R A");
            lcd_write_environment();
            break;

        case MAN_GREEN1_RED2:
            lcd_write_line(0, "MAN G R");
            lcd_write_environment();
            break;

        case MAN_AMBER1_RED2:
            lcd_write_line(0, "MAN A R");
            lcd_write_environment();
            break;

        case TUNE_RED:
            snprintf(line, sizeof(line), "TUNE RED: %02ds", temp_red);
            lcd_write_line(0, line);
            snprintf(line, sizeof(line), "R:%02d G:%02d A:%02d",
                     temp_red, temp_green, temp_amber);
            lcd_write_line(1, line);
            break;

        case TUNE_GREEN:
            snprintf(line, sizeof(line), "TUNE GREEN: %02ds", temp_green);
            lcd_write_line(0, line);
            snprintf(line, sizeof(line), "R:%02d G:%02d A:%02d",
                     temp_red, temp_green, temp_amber);
            lcd_write_line(1, line);
            break;

        case TUNE_AMBER:
            snprintf(line, sizeof(line), "TUNE AMBER: %02ds", temp_amber);
            lcd_write_line(0, line);
            snprintf(line, sizeof(line), "R:%02d G:%02d A:%02d",
                     temp_red, temp_green, temp_amber);
            lcd_write_line(1, line);
            break;

        default:
            break;
    }
}

void lcd_init(void)
{
    HAL_Delay(50);

    lcd_write_nibble(0x03, 0);
    HAL_Delay(5);

    lcd_write_nibble(0x03, 0);
    HAL_Delay(1);

    lcd_write_nibble(0x03, 0);
    HAL_Delay(1);

    lcd_write_nibble(0x02, 0);
    HAL_Delay(1);

    lcd_send_byte(0x28, 0);  // 4-bit, 2-line, 5x8 font
    lcd_send_byte(0x08, 0);  // Display off
    lcd_clear();
    lcd_send_byte(0x06, 0);  // Cursor moves right
    lcd_send_byte(0x0C, 0);  // Display on, cursor off
}
