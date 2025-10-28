#include <msp430.h>
#include <stdint.h>

#include "font.h"

const char string[] = "{3885565}";

#define CHAR_WIDTH 7

#define DELAY(count)                       \
    for (uint16_t i = 0; i < count; i++) { \
    }

#define DELAY_SHC() ; /* DELAY(1) */
#define DELAY_STC() ; /* DELAY(1) */
#define DELAY_COL() ; /* DELAY(10) */

volatile uint8_t matrix_frame1[8] = {};
volatile uint8_t matrix_frame2[8] = {};

volatile uint8_t* matrix_frame_edit = matrix_frame1;
volatile uint8_t* matrix_frame_show = matrix_frame2;

void matrix_init() {
    // P1.0 to P1.3 outputs
    P1DIR |= 0b1111;
    // P2 all outputs
    P2DIR |= 0xFF;

    P1SEL &= ~0b1111;
    P1SEL2 &= ~0b1111;
    P2SEL = 0;
    P2SEL2 = 0;

    P1OUT = 0x00;
    P2OUT = 0xFF;
}

volatile int16_t string_offset = -8;

void string_next() {
    int16_t char_index = string_offset / CHAR_WIDTH;
    if (char_index >= 0 && char_index < sizeof(string) - 1) {
        matrix_draw_char(string[char_index], -(string_offset % CHAR_WIDTH));
    }
    if (char_index + 1 >= 0 && char_index + 1 < sizeof(string) - 1) {
        matrix_draw_char(string[char_index + 1], CHAR_WIDTH - (string_offset % CHAR_WIDTH));
    }
    matrix_buffer_swap();
    if (++string_offset > (int16_t)(sizeof(string) - 1) * CHAR_WIDTH) {
        string_offset = -8;
    }
}

volatile uint8_t matrix_col_bit = 0;
volatile uint16_t matrix_counter = 0;

__interrupt_vec(TIMER0_A0_VECTOR) void matrix_next_col() {
    if (++matrix_counter > 200) {
        string_next();
        matrix_counter = 0;
    }
    if ((matrix_col_bit <<= 1) == 0) {
        matrix_col_bit = 1;
    }
    for (uint8_t row_index = 0; row_index < 8; row_index++) {
        P1OUT &= ~(1 << 0);  // reset data pin
        if (matrix_frame_show[row_index] & matrix_col_bit) {
            P1OUT |= (1 << 0);
        }
        DELAY_SHC();
        P1OUT |= (1 << 3);  // pulse P1.3
        DELAY_SHC();
        P1OUT &= ~(1 << 3);
    }
    P1OUT |= (1 << 1);
    DELAY_STC();
    P1OUT |= (1 << 2);  // pulse P1.2
    DELAY_STC();
    P1OUT &= ~(1 << 2);
    P2OUT = ~matrix_col_bit;
    P1OUT &= ~(1 << 1);
    DELAY_COL();
}

void matrix_buffer_swap() {
    uint8_t* temp = matrix_frame_show;
    matrix_frame_show = matrix_frame_edit;
    matrix_frame_edit = temp;
    for (uint8_t i = 0; i < 8; i++) {
        matrix_frame_edit[i] = 0;
    }
}

void matrix_draw_char_index(uint16_t index, int8_t offset) {
    if (offset < 0) {
        for (uint8_t i = 0; i < 8; i++) {
            matrix_frame_edit[i] |= (font[index * 8 + i] << (uint8_t)(-offset));
        }
    } else {
        for (uint8_t i = 0; i < 8; i++) {
            matrix_frame_edit[i] |= (font[index * 8 + i] >> (uint8_t)offset);
        }
    }
}

void matrix_draw_char(char c, int8_t offset) {
    for (uint16_t i = 0; font_charmap[i] != '\0'; i++) {
        if (font_charmap[i] == c) {
            matrix_draw_char_index(i, offset);
            break;
        }
    }
}

int main() {
    WDTCTL = WDTPW | WDTHOLD;

    matrix_init();

    TACTL |= (1 << 2);
    TACCTL0 |= (1 << 4);
    TACCR0 = 0x0100;
    TACTL |= (1 << 9) | (1 << 4);
    _EINT();

    while (1) {
    }

    return 0;
}
