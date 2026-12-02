/*
 * temp_system.h
 *
 * Created: 30-11-2026 09:58:52
 *  Author: babya
 */ 

/*
  Design and implement a system using a LM35 temperature sensor and a microcontroller to achieve the following: 
  Temperature Measurement: Read the analog output from the LM35 and convert it to a Celsius value. 
  Dual Output: Display the real-time temperature on a 16x2 LCD and simultaneously transmit the data to a PC Serial Monitor using UART. 
  Status Indicator: Blink an LED at 0.5-second intervals to indicate the machine is operational. 
  Software Constraint: You must implement a custom delay function (e.g., my_delay_ms) to manage the timing, rather than using the standard built-in delay library.
*/

#ifndef TEMP_SYSTEM_H_
#define TEMP_SYSTEM_H_

#define F_CPU 16000000UL 

#include <avr/io.h>
#include <stdint.h>

#define LM35_CHANNEL  0     // ADC Channel 0 -> PORTC Pin 0 or PC0
#define STATUS_LED    PB2   // Status LED -> blinks every 0.5s
#define LCD_DATA_PORT PORTD // LCD display (4-bit mode) the data lines (D4-D7) are connected to the upper 4 pins of PORTD
#define LCD_CTRL_PORT PORTB // Control pin's (RS, EN) port
#define RS_PIN        PB0   
#define EN_PIN        PB1   

#define BAUD 9600
#define MYUBRR ((F_CPU / (16UL * BAUD)) - 1) // Calculates the UBRR register value required by the AVR to generate 9600 baud (103)


void my_delay_ms(uint16_t ms);
void ADC_init(void);
void UART_init(unsigned int ubrr);
void UART_transmit(char data);
void UART_print(const char *str);
void LCD_init(void);
void LCD_command(uint8_t cmd);
void LCD_char(uint8_t data);
void LCD_string(const char *str);
void LCD_clear(void);
uint16_t read_adc(uint8_t channel);
uint16_t get_temp_celsius(void);
void display_temp_lcd(uint16_t temp);
void transmit_temp_uart(uint16_t temp);

#endif /* TEMP_SYSTEM_H */


