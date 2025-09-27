#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

// I2C LCD Config
#define LCD_ADDR 0x27     // I2C address of LCD (PCF8574)
#define LCD_BACKLIGHT 0x08

// Function Prototypes
void I2C_Init();
void I2C_Start();
void I2C_Stop();
void I2C_Write(uint8_t data);

void LCD_Init();
void LCD_Command(uint8_t cmd);
void LCD_Char(char data);
void LCD_Print(const char *str);
void LCD_SetCursor(uint8_t row, uint8_t col);
static void LCD_Send(uint8_t data, uint8_t mode);
static void LCD_Pulse(uint8_t data);

// ===================== I2C FUNCTIONS =====================
void I2C_Init() {
	TWSR = 0x00;          // Prescaler = 1
	TWBR = 72;            // ~100kHz @ 16MHz
	TWCR = (1 << TWEN);   // Enable TWI
}

void I2C_Start() {
	TWCR = (1 << TWSTA) | (1 << TWEN) | (1 << TWINT);
	while (!(TWCR & (1 << TWINT)));
}

void I2C_Stop() {
	TWCR = (1 << TWSTO) | (1 << TWEN) | (1 << TWINT);
	while (TWCR & (1 << TWSTO));
}

void I2C_Write(uint8_t data) {
	TWDR = data;
	TWCR = (1 << TWEN) | (1 << TWINT);
	while (!(TWCR & (1 << TWINT)));
}

// ===================== LCD LOW LEVEL =====================
static void LCD_Pulse(uint8_t data) {
	I2C_Start();
	I2C_Write(LCD_ADDR << 1);
	I2C_Write(data | LCD_BACKLIGHT | 0x04); // EN=1
	_delay_us(1);
	I2C_Write((data | LCD_BACKLIGHT) & ~0x04); // EN=0
	I2C_Stop();
	_delay_us(50);
}

static void LCD_Send(uint8_t data, uint8_t mode) {
	uint8_t high = data & 0xF0;
	uint8_t low  = (data << 4) & 0xF0;

	I2C_Start();
	I2C_Write(LCD_ADDR << 1);
	I2C_Write(high | mode | LCD_BACKLIGHT);
	I2C_Stop();
	LCD_Pulse(high | mode);

	I2C_Start();
	I2C_Write(LCD_ADDR << 1);
	I2C_Write(low | mode | LCD_BACKLIGHT);
	I2C_Stop();
	LCD_Pulse(low | mode);
}

// ===================== LCD FUNCTIONS =====================
void LCD_Command(uint8_t cmd) {
	LCD_Send(cmd, 0x00); // RS=0
}

void LCD_Char(char data) {
	LCD_Send(data, 0x01); // RS=1
}

void LCD_Print(const char *str) {
	while (*str) {
		LCD_Char(*str++);
	}
}

void LCD_SetCursor(uint8_t row, uint8_t col) {
	uint8_t row_offsets[] = {0x00, 0x40, 0x14, 0x54};
	LCD_Command(0x80 | (col + row_offsets[row]));
}

void LCD_Init() {
	_delay_ms(50);

	// Init sequence (4-bit mode)
	LCD_Command(0x33);
	LCD_Command(0x32);
	LCD_Command(0x28); // 4-bit, 2 lines, 5x8 dots
	LCD_Command(0x0C); // Display ON, Cursor OFF
	LCD_Command(0x06); // Entry mode
	LCD_Command(0x01); // Clear display
	_delay_ms(2);
}

// ===================== MAIN =====================
int main(void) {
	I2C_Init();
	LCD_Init();

	while (1) {
		LCD_Command(0x01); // Clear screen
		LCD_SetCursor(0, 0);
		LCD_Print("HELLO WORLD!!!");
		LCD_SetCursor(1, 0);
		LCD_Print("I AM IOE");
		_delay_ms(2000);
	}
	return 0;
}
