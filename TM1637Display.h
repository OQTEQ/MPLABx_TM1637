#ifndef TM1637DISPLAY_H
#define	TM1637DISPLAY_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/* ====================== USER CONFIGURATION ====================== */
// Change these to match your PIC pins
#define TM1637_CLK_TRIS     TRISBbits.TRISB0     // Example: RB0 as CLK
#define TM1637_CLK_LAT      LATBbits.LATB0

#define TM1637_DIO_TRIS     TRISBbits.TRISB1     // Example: RB1 as DIO
#define TM1637_DIO_LAT      LATBbits.LATB1
#define TM1637_DIO_PORT     PORTBbits.RB1

// Select display type: 4 or 6 digits
#define TM1637_DIGITS       6                    // Change to 4 for 4-digit module

#if (TM1637_DIGITS != 4 && TM1637_DIGITS != 6)
#error "TM1637_DIGITS must be 4 or 6"
#endif

/* ====================== SEGMENT DEFINES ====================== */
#define SEG_A  0b00000001
#define SEG_B  0b00000010
#define SEG_C  0b00000100
#define SEG_D  0b00001000
#define SEG_E  0b00010000
#define SEG_F  0b00100000
#define SEG_G  0b01000000
#define SEG_DP 0b10000000

/* Dot positions (bit 0 = leftmost digit) */
#define DOT_AFTER_1ST   0b000001
#define DOT_AFTER_2ND   0b000010
#define DOT_AFTER_3RD   0b000100
#define DOT_AFTER_4TH   0b001000
#define DOT_AFTER_5TH   0b010000
#define DOT_AFTER_6TH   0b100000

/* ====================== PUBLIC FUNCTIONS ====================== */
void TM1637_Init(void);
void TM1637_SetBrightness(uint8_t level);  // 0-7
void TM1637_DisplayOn(void);
void TM1637_DisplayOff(void);
void TM1637_Clear(void);

// Universal number display
void TM1637_ShowNumber(int num, bool leading_zeros);
void TM1637_ShowNumberDP(int num, uint8_t dot_mask, bool leading_zeros);

// Clock & date
void TM1637_ShowTime(uint8_t hours, uint8_t minutes, uint8_t seconds);
void TM1637_ShowDate(uint8_t day, uint8_t month, uint16_t year);

// Single control
void TM1637_ShowSingleDigit(uint8_t pos);
void TM1637_ShowSingleSegment(uint8_t pos, uint8_t segment);

// Raw access
void TM1637_SetRaw(const uint8_t data[6]);
uint8_t TM1637_EncodeDigit(uint8_t digit);

// Key input (if module has buttons)
uint8_t TM1637_ReadKeys(void);
uint8_t TM1637_GetPressedKey(void);
bool    TM1637_IsKeyPressed(uint8_t key_num);

#endif	/* TM1637DISPLAY_H */