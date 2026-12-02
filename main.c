
#include "ch32fun.h"
#include "clock.h"
#include "uart.h"
#include "i2c.h"
#include "adc.h"

#include <stdint.h>
#include <stdio.h>

#define AS5600_ADDRESS   0x36
#define AS5600_RAW_ANGLE 0x0C

#define BUTTON_PIN 1   // PA1


// Read the AS5600 raw angle using I2C
uint8_t AS5600_ReadRawAngle(uint16_t *angle)
{
    uint8_t data[2];

    if (!I2C1_ReadTwoBytes(AS5600_ADDRESS,
                           AS5600_RAW_ANGLE,
                           data))
    {
        return 0;
    }

    *angle = (((uint16_t)(data[0] & 0x0F)) << 8) | data[1];

    return 1;
}


// Configure PA1 as input with internal pull-up
void Button_Init(void)
{
    // Configure PA1 as input with pull-up/pull-down
    GPIOA->CFGLR &= ~(0xFU << 4);
    GPIOA->CFGLR |=  (0x8U << 4);

    // Select internal pull-up
    GPIOA->OUTDR |= (1U << BUTTON_PIN);
}


// Detect a new button press with debounce
uint8_t Button_PressedEvent(void)
{
    static uint8_t press_count = 0;
    static uint8_t release_count = 0;
    static uint8_t button_stable = 0;

    // Pressed = LOW
    uint8_t button_state =
        (GPIOA->INDR & (1U << BUTTON_PIN)) ? 0 : 1;

    if (button_state)
    {
        release_count = 0;

        if (press_count < 3)
            press_count++;

        if (press_count >= 3 && !button_stable)
        {
            button_stable = 1;
            return 1;
        }
    }
    else
    {
        press_count = 0;

        if (release_count < 3)
            release_count++;

        if (release_count >= 3)
            button_stable = 0;
    }

    return 0;
}


int main(void)
{
    Clock_Init();
    uart_init();
    I2C1_Init();
    ADC_Init();
    Button_Init();

    char message[120];

    uint16_t i2c_angle = 0;
    uint16_t adc_value = 0;

    // Sensor reading used as the calibrated zero position
    uint16_t zero_offset = 0;

    uint8_t sensor_valid = 0;

    print_string("\r\n");
    print_string("AS5600 Steering Angle Sensor\r\n");
    print_string("--------------------------------\r\n");
    print_string("Press button to calibrate zero\r\n");
    print_string("--------------------------------\r\n");

    while (1)
    {
        // Read AS5600
        if (AS5600_ReadRawAngle(&i2c_angle))
        {
            sensor_valid = 1;

            // Calculate angle relative to calibrated zero
            int32_t angle_counts =
                (int32_t)i2c_angle - (int32_t)zero_offset;

            // Handle 0-4095 wraparound
            if (angle_counts > 2048)
                angle_counts -= 4096;

            else if (angle_counts < -2048)
                angle_counts += 4096;

            // Convert to hundredths of a degree
            int32_t steering_cdeg =
                (angle_counts * 36000L) / 4096L;

            // Get absolute value for printing
            uint32_t magnitude =
                (steering_cdeg < 0)
                ? (uint32_t)(-steering_cdeg)
                : (uint32_t)steering_cdeg;

            sprintf(message,
                    "Raw: %u | Steering: %s%lu.%02lu deg\r\n",
                    i2c_angle,
                    (steering_cdeg < 0) ? "-" : "",
                    (unsigned long)(magnitude / 100),
                    (unsigned long)(magnitude % 100));

            print_string(message);
        }
        else
        {
            sensor_valid = 0;
            print_string("I2C read error!\r\n");
        }

        // Read ADC
        adc_value = ADC_Read();

        uint32_t voltage_mV =
            ((uint32_t)adc_value * 3300U) / 4095U;

        sprintf(message,
                "ADC Raw: %u | Voltage: %lu.%03lu V\r\n",
                adc_value,
                (unsigned long)(voltage_mV / 1000U),
                (unsigned long)(voltage_mV % 1000U));

        print_string(message);

        print_string("--------------------------------\r\n");

        // Check button every 10 ms
        for (uint8_t i = 0; i < 25; i++)
        {
            Delay_Ms(10);

            if (Button_PressedEvent())
            {
                if (sensor_valid)
                {
                    // Current sensor position becomes zero
                    zero_offset = i2c_angle;

                    print_string("\r\n");
                    print_string("*** STEERING ZERO CALIBRATED ***\r\n");
                    print_string("Steering angle = 0.00 deg\r\n");
                    print_string("\r\n");
                }
                else
                {
                    print_string("Cannot calibrate: sensor reading invalid!\r\n");
                }
            }
        }
    }
}


