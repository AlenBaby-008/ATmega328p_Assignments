/*
 * ATmega328p_temp_monitoring_system.c
 *
 * Created: 30-11-2026 09:57:45
 * Author : babya
 */ 


#include "temp_system.h"

int main(void)
{
    ADC_init();
    UART_init(MYUBRR);
    LCD_init();

    DDRB |= (1 << STATUS_LED);

    LCD_command(0x80); // Line 1
    LCD_string("LM35 Temp System"); // 16 characters can only be displayed in line 1
    LCD_command(0xC0); // Line 2
    LCD_string("Initialized...");

    my_delay_ms(1500);
    LCD_clear();
	
    while (1)
    {
        uint16_t current_temp = get_temp_celsius(); // Read current temperature from LM35 sensor
		
        display_temp_lcd(current_temp); // Output 1: Update 16x2 LCD display

        transmit_temp_uart(current_temp); // Output 2: Transmit temperature over UART to PC Serial Monitor
		
        PORTB ^= (1 << STATUS_LED); // Blinking LED at 1Hz  because 1 complete blink cycle (ON + OFF) takes 1 second. f = 1 / 1sec = 1Hz
        my_delay_ms(500);

        PORTB ^= (1 << STATUS_LED);
        my_delay_ms(500);
    }

    return 0;
}


