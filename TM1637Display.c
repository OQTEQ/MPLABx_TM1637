#include "TM1637Display.h"
#include "mcc_generated_files/system/system.h"

static uint8_t g_brightness_cmd = 0x8F;  // Display ON + max brightness
static bool colon_state = true;

static const uint8_t digitPattern[] = {
    0b00111111, // 0
    0b00000110, // 1
    0b01011011, // 2
    0b01001111, // 3
    0b01100110, // 4
    0b01101101, // 5
    0b01111101, // 6
    0b00000111, // 7
    0b01111111, // 8
    0b01101111, // 9
    0b01110111, // A
    0b01111100, // b
    0b00111001, // C
    0b01011110, // d
    0b01111001, // E
    0b01110001  // F
};


static void tm_start(void) {
    TM1637_DIO_LAT = 1;
    TM1637_CLK_LAT = 1;
    __delay_us(2);
    TM1637_DIO_LAT = 0;
    __delay_us(2);
}

static void tm_stop(void) {
    TM1637_CLK_LAT = 0;
    __delay_us(2);
    TM1637_DIO_LAT = 0;
    __delay_us(2);
    TM1637_CLK_LAT = 1;
    __delay_us(2);
    TM1637_DIO_LAT = 1;
    __delay_us(2);
}

static void tm_write_byte(uint8_t byte) {
    for(uint8_t i = 0; i < 8; i++) {
        TM1637_CLK_LAT = 0;
        __delay_us(2);
        TM1637_DIO_LAT = (byte & 0x01);
        __delay_us(2);
        TM1637_CLK_LAT = 1;
        __delay_us(2);
        byte >>= 1;
    }
    // ACK
    TM1637_CLK_LAT = 0;
    TM1637_DIO_TRIS = 1;  // Input for ACK
    __delay_us(2);
    TM1637_CLK_LAT = 1;
    __delay_us(2);
    TM1637_CLK_LAT = 0;
    TM1637_DIO_TRIS = 0;  // Back to output
}

static uint8_t tm_read_byte(void) {
    uint8_t data = 0;
    TM1637_DIO_TRIS = 1;  // Set as input

    for(uint8_t i = 0; i < 8; i++) {
        TM1637_CLK_LAT = 0;
        __delay_us(2);
        if(TM1637_DIO_PORT) data |= (1 << i);
        TM1637_CLK_LAT = 1;
        __delay_us(2);
    }

    // Send ACK
    TM1637_DIO_TRIS = 0;
    TM1637_DIO_LAT = 0;
    __delay_us(2);
    TM1637_CLK_LAT = 0;
    __delay_us(2);
    TM1637_CLK_LAT = 1;
    __delay_us(2);
    TM1637_CLK_LAT = 0;

    return data;
}

void TM1637_Init(void) {
    TM1637_CLK_TRIS = 0;
    TM1637_DIO_TRIS = 0;
    TM1637_CLK_LAT = 1;
    TM1637_DIO_LAT = 1;
    TM1637_SetBrightness(7);
    TM1637_Clear();
}

void TM1637_SetBrightness(uint8_t b) {
    if(b > 7) b = 7;
    g_brightness_cmd = 0x88 | b;
    tm_start();
    tm_write_byte(g_brightness_cmd);
    tm_stop();
}

void TM1637_DisplayOn(void) {
    g_brightness_cmd |= 0x08;
    TM1637_SetBrightness(g_brightness_cmd & 0x07);
}

void TM1637_DisplayOff(void) {
    g_brightness_cmd &= ~0x08;
    TM1637_SetBrightness(g_brightness_cmd & 0x07);
}

void TM1637_Clear(void) {
    uint8_t blank[6] = {0};
    TM1637_SetRaw(blank);
}

void TM1637_SetRaw(const uint8_t data[6]) {
    tm_start();
    tm_write_byte(0x40);  // Auto increment
    tm_stop();

    tm_start();
    tm_write_byte(0xC0);
    for(int i = 0; i < TM1637_DIGITS; i++) {
        tm_write_byte(data[i]);
    }
    tm_stop();

    tm_start();
    tm_write_byte(g_brightness_cmd);
    tm_stop();
}

uint8_t TM1637_EncodeDigit(uint8_t d) {
    return (d < 16) ? digitPattern[d] : 0;
}

void TM1637_ShowNumber(int num, bool leading_zeros) {
    TM1637_ShowNumberDP(num, 0, leading_zeros);
}

void TM1637_ShowNumberDP(int num, uint8_t dot_mask, bool leading_zeros) {
    if(num < 0) num = 0;
    const int max_num = (TM1637_DIGITS == 6) ? 999999 : 9999;
    if(num > max_num) num = max_num;

    uint8_t digits[6] = {0};
    bool show = leading_zeros;

    for(int pos = TM1637_DIGITS - 1; pos >= 0; pos--) {
        uint8_t d = num % 10;
        digits[pos] = digitPattern[d];

        if(dot_mask & (1 << (TM1637_DIGITS - 1 - pos))) {
            digits[pos] |= SEG_DP;
        }

        if(num == 0 && !show && pos > 0) {
            digits[pos] = 0;
        } else {
            show = true;
        }
        num /= 10;
    }
    TM1637_SetRaw(digits);
}

void TM1637_ShowTime(uint8_t h, uint8_t m, uint8_t s) {
#if TM1637_DIGITS == 6
    uint8_t digits[6];
    digits[0] = (h >= 10) ? digitPattern[h/10] : 0x00;
    digits[1] = digitPattern[h%10];
    if(colon_state) digits[1] |= SEG_DP;  // Colon on digit 1
    digits[2] = digitPattern[m/10];
    digits[3] = digitPattern[m%10];
    digits[4] = digitPattern[s/10];
    digits[5] = digitPattern[s%10];
    TM1637_SetRaw(digits);
#else
    TM1637_ShowNumberDP((m*100 + s), DOT_AFTER_2ND, true);
#endif
}

void TM1637_ShowDate(uint8_t d, uint8_t m, uint16_t y) {
#if TM1637_DIGITS == 6
    uint8_t digits[6];
    digits[0] = digitPattern[d/10];
    digits[1] = digitPattern[d%10] | SEG_DP;
    digits[2] = digitPattern[m/10];
    digits[3] = digitPattern[m%10] | SEG_DP;
    digits[4] = digitPattern[(y%100)/10];
    digits[5] = digitPattern[y%10];
    TM1637_SetRaw(digits);
#endif
}

void TM1637_ShowSingleSegment(uint8_t pos, uint8_t seg) {
    if (pos >= TM1637_DIGITS) return;

    tm_start();
    tm_write_byte(0x44);           // Fixed address mode
    tm_stop();

    tm_start();
    tm_write_byte(0xC0 + pos);
    tm_write_byte(seg & 0x7F);
    tm_stop();

    tm_start();
    tm_write_byte(g_brightness_cmd);
    tm_stop();
}

void TM1637_ShowSingleDigit(uint8_t pos) {
    if (pos >= TM1637_DIGITS) return;

    tm_start();
    tm_write_byte(0x44);
    tm_stop();

    tm_start();
    tm_write_byte(0xC0 + pos);
    tm_write_byte(0b01111111);
    tm_stop();

    tm_start();
    tm_write_byte(g_brightness_cmd);
    tm_stop();
}

uint8_t TM1637_ReadKeys(void) {
    uint8_t key = 0xFF;
    tm_start();
    tm_write_byte(0x42);
    key = tm_read_byte();
    tm_stop();
    return key;
}

uint8_t TM1637_GetPressedKey(void) {
    uint8_t raw = TM1637_ReadKeys();
    if(raw == 0xFF) return 0;
    uint8_t row = (raw >> 3) & 0x03;
    uint8_t col = raw & 0x07;
    if(row < 1 || row > 2) return 0;
    return (row - 1) * 8 + col + 1;
}

bool TM1637_IsKeyPressed(uint8_t key_num) {
    return (TM1637_GetPressedKey() == key_num);
}
