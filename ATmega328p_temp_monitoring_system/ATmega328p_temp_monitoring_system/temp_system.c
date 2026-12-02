/*
 * temp_system.c
 *
 * Created: 30-11-2026 09:59:13
 *  Author: babya
 */ 

#include "temp_system.h"

/* ------------------------------ Custom Delay Function using Timer1 (CTC Mode) ------------------------------------------- */

void my_delay_ms(uint16_t ms)
{
    // Prescaler = 64 (CS11 = 1, CS10 = 1) => 16,000,000 / 64 = 250,000 Hz -> 1 tick = 4 microsec (1/250,000).
    // For 1 ms we need 250 ticks (250 x 4 = 1000 microsec = 1 ms) So, OCR1A = 250 - 1 = 249
	
    TCCR1A = 0; // clearing the register for standard operation
    TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10); // WGM12 = 1 -> CTC mode
    OCR1A = 249; // 0 to 249 = 250 ticks

    for (uint16_t i = 0; i < ms; i++)
    {
        TIFR1 |= (1 << OCF1A); // writing 1 to an interrupt flag bit clears it to 0
        while (!(TIFR1 & (1 << OCF1A))); // the hardware automatically set the bit whenever Timer 1 reaches the value stored in OCR1A
    }

    TCCR1B = 0; // Stops Timer1 to save power
}

/* --------------------------------------- ADC Initialization for LM35 --------------------------------------------------------------- */

void ADC_init(void)
{
    ADMUX = (1 << REFS0); // Select AVCC = 5V, as voltage reference for conversions
    // ADEN -> Enable ADC, ADPS2:0 -> 128, AVR ADC requires a clock between 50kHz and 200kHz for max 10 bit accuracy(16 MHz / 128 = 125 kHz ADC clock)
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0); 
}

/* ----------------------------------- UART Initialization for PC Serial Monitor ------------------------------------------------------------- */

void UART_init(unsigned int ubrr)
{
    UBRR0H = (unsigned char)(ubrr >> 8); // Splits the 16 bit baud rate register value - UBRR (103 for 9600 baud) into high and low 8 bit registers.
    UBRR0L = (unsigned char)ubrr;  // casting a 16 unsigned int down to 8 bit unsigned char keeps only the lower 8 bits, unsigned char is the standard data type representing a  8 bit unsigned integer (holding values from 0 to 255) or uint8_t.
    UCSR0B = (1 << TXEN0); // Enables the serial transmitter pin (TXD/ PD1)
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); // // Set frame format: 8 data bits, 1 stop bit, no parity
}

void UART_transmit(char data)
{
    // Wait for empty transmit buffer
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = data; // automatically shifts the bits serially			
}

void UART_print(const char *str)
{
    while (*str)
    {
        UART_transmit(*str++); // after sending *str the pointer advances to *str + 1, sending one char at a time.
    }
}

/* ---------------------------------- Low Level LCD Driver Routines ------------------------------------------------------ */

static void LCD_send(uint8_t value, uint8_t mode)
{
    if (mode)
        LCD_CTRL_PORT |= (1 << RS_PIN);  // Data mode : the LCD treats the byte as an ASCII character to display.
    else
        LCD_CTRL_PORT &= ~(1 << RS_PIN); // Command mode

    // Output higher nibble
    LCD_DATA_PORT = (LCD_DATA_PORT & 0x0F) | (value & 0xF0); // (LCD_DATA_PORT & 0x0F) : preserves the current state of the lower pins without overwriting them, | (value  & 0xF0): Places the upper 4 bits of value onto pins PD4–PD7
    LCD_CTRL_PORT |= (1 << EN_PIN);
    my_delay_ms(1);
    LCD_CTRL_PORT &= ~(1 << EN_PIN);
    my_delay_ms(2);

    // Output lower nibble
    LCD_DATA_PORT = (LCD_DATA_PORT & 0x0F) | ((value << 4) & 0xF0); // ((value << 4) & 0xF0): Shifts the lower 4 bits left into the upper position (PD4–PD7)
    LCD_CTRL_PORT |= (1 << EN_PIN);
    my_delay_ms(1);
    LCD_CTRL_PORT &= ~(1 << EN_PIN);
    my_delay_ms(2);
}

void LCD_command(uint8_t cmd)
{
    LCD_send(cmd, 0);
}

void LCD_char(uint8_t data)
{
    LCD_send(data, 1);
}

void LCD_string(const char *str)
{
    while (*str)
    {
        LCD_char(*str++);
    }
}

void LCD_clear(void)
{
    LCD_command(0x01);
    my_delay_ms(2);
}

void LCD_init(void)
{
    DDRB |= (1 << RS_PIN) | (1 << EN_PIN); // 
    DDRD |= 0xF0; // PD4-PD7 as outputs

    my_delay_ms(20);
    LCD_command(0x33);
    LCD_command(0x32); // standard sequence to switch to 4 bit mode
    LCD_command(0x28); // 4 bit mode, 2 line, 5x7 format
    LCD_command(0x0C); // Display ON, Cursor OFF
    LCD_command(0x06); // sets the entry mode, so that the cursor automatically moves right after each character.
    LCD_clear();
}

/* ------------------------------------ Sensor Reading & Conversion ------------------------------------------------------ */
uint16_t read_adc(uint8_t channel)
{
    ADMUX = (1 << REFS0) | (channel & 0x07); // REFS0 is bit 6, if you pass large no.s like 9 (0b00001001) masking with 0x07 strips away the higher bits i.e, 0b00000001
    ADCSRA |= (1 << ADSC); // Start ADC conversion
    while (ADCSRA & (1 << ADSC)); // Wait for completion, the hardware automatically clears ADSC after completion.
    return ADC; // returns the combined 10 bit result (0 -1023)
}

uint16_t get_temp_celsius(void)
{
    uint16_t adc_val = read_adc(LM35_CHANNEL);
    /* 
     * With 5V Vref and 10-bit ADC (1023 steps):
     * Voltage in mV = (ADC x 5000mV)/1024
	 * Since LM35 outputs 10mV per degC, divide by 10 : Temp = (ADC x 500)/1024
     */
    uint16_t temp_c = (adc_val * 500UL) / 1024; // 500UL forces 32 bit unsigned long so that adc_val*500 does not overflow the 16 bit limit (65,535)
    return temp_c;
}

/* -------------------------------------------- Display & Transmission ---------------------------------------------------------------- */

void display_temp_lcd(uint16_t temp)
{
    char buffer[16];
    
    // This math works only for 2 digit temp between 0 and 99
    buffer[0] = (temp / 10) + '0'; // e.g., 27 / 10 = 2. Adding '0' (ASCII 48) converts the number 2 into the character '2' (ASCII 50).
    buffer[1] = (temp % 10) + '0'; // e.g., 27 % 10 = 7, converting it to '7'.
    buffer[2] = ' ';
    buffer[3] = 'C';
    buffer[4] = '\0'; // marks the end of the string 

    LCD_command(0x80); // Line 1, Column 0
    LCD_string("Temp: ");
    LCD_string(buffer);
}

void transmit_temp_uart(uint16_t temp)
{
    char buffer[16];
    
    buffer[0] = 'T';
    buffer[1] = 'e';
    buffer[2] = 'm';
    buffer[3] = 'p';
    buffer[4] = ':';
    buffer[5] = ' ';
    buffer[6] = (temp / 10) + '0';
    buffer[7] = (temp % 10) + '0';
    buffer[8] = ' ';
    buffer[9] = 'C';
    buffer[10] = '\r'; // // (Carriage Return) moves the serial terminal cursor back to the far left
    buffer[11] = '\n';
    buffer[12] = '\0';

    UART_print(buffer);
}
    

