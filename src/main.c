
#include "ch32fun.h"
#include "clock.h"
#include "uart.h"
#include "i2c.h"
#include "adc.h"

#include <stdint.h>
#include <stdio.h>

/* AS5600 I2C address and registers */
#define AS5600_ADDRESS     0x36
#define AS5600_RAW_ANGLE   0x0C

/* Read the AS5600's 12-bit raw angle using I2C */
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

int main(void)
{
    /* Initialize peripherals */
    Clock_Init();
    uart_init();
    I2C1_Init();
    ADC_Init();

    char message[120];

    uint16_t i2c_angle = 0;
    uint16_t adc_value = 0;

    int16_t previous_angle = 0;
    int16_t difference = 0;

    int32_t total_counts = 0;

    uint8_t first_reading = 1;

    print_string("\r\n");
    print_string("AS5600 Steering Angle Sensor\r\n");
    print_string("--------------------------------\r\n");

    while (1)
    {
        /* Read angle through I2C */
        if (AS5600_ReadRawAngle(&i2c_angle))
        {
            if (first_reading)
            {
                previous_angle = (int16_t)i2c_angle;
                total_counts = i2c_angle;
                first_reading = 0;
            }
            else
            {
                /* Calculate change in angle */
                difference = (int16_t)i2c_angle - previous_angle;

                /* Handle 0-4095 rollover */
                if (difference > 2048)
                {
                    difference -= 4096;
                }
                else if (difference < -2048)
                {
                    difference += 4096;
                }

                /* Accumulate movement across rotations */
                total_counts += difference;

                previous_angle = (int16_t)i2c_angle;
            }

            /* Convert current angle into centidegrees */
            uint32_t angle_cdeg =
                ((uint32_t)i2c_angle * 36000U) / 4096U;

            /* Convert accumulated angle into centidegrees */
            int32_t total_cdeg =
                (total_counts * 36000L) / 4096L;

            sprintf(message,
                    "I2C Raw: %u | Angle: %lu.%02lu deg | Multi-turn: %ld.%02ld deg\r\n",
                    i2c_angle,
                    (unsigned long)(angle_cdeg / 100U),
                    (unsigned long)(angle_cdeg % 100U),
                    (long)(total_cdeg / 100L),
                    (long)((total_cdeg < 0 ? -total_cdeg : total_cdeg) % 100L));

            print_string(message);
        }
        else
        {
            print_string("I2C read error!\r\n");
        }

        /* Read analog output through ADC */
        adc_value = ADC_Read();

        /* Convert ADC reading to millivolts */
        uint32_t voltage_mV =
            ((uint32_t)adc_value * 3300U) / 4095U;

        sprintf(message,
                "ADC Raw: %u | Voltage: %lu.%03lu V\r\n",
                adc_value,
                (unsigned long)(voltage_mV / 1000U),
                (unsigned long)(voltage_mV % 1000U));

        print_string(message);

        print_string("--------------------------------\r\n");

        Delay_Ms(250);
    }
}
