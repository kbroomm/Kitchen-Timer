#include "font5x7.h"

// 5 columns x 7 rows, LSB is top row
static const uint8_t glyph_space[5] = {0x00, 0x00, 0x00, 0x00, 0x00};
static const uint8_t glyph_colon[5] = {0x00, 0x36, 0x36, 0x00, 0x00};

static const uint8_t glyph_0[5] = {0x3E, 0x51, 0x49, 0x45, 0x3E};
static const uint8_t glyph_1[5] = {0x00, 0x42, 0x7F, 0x40, 0x00};
static const uint8_t glyph_2[5] = {0x62, 0x51, 0x49, 0x49, 0x46};
static const uint8_t glyph_3[5] = {0x22, 0x41, 0x49, 0x49, 0x36};
static const uint8_t glyph_4[5] = {0x18, 0x14, 0x12, 0x7F, 0x10};
static const uint8_t glyph_5[5] = {0x2F, 0x49, 0x49, 0x49, 0x31};
static const uint8_t glyph_6[5] = {0x3E, 0x49, 0x49, 0x49, 0x32};
static const uint8_t glyph_7[5] = {0x01, 0x71, 0x09, 0x05, 0x03};
static const uint8_t glyph_8[5] = {0x36, 0x49, 0x49, 0x49, 0x36};
static const uint8_t glyph_9[5] = {0x26, 0x49, 0x49, 0x49, 0x3E};

static const uint8_t glyph_A[5] = {0x7E, 0x11, 0x11, 0x11, 0x7E};
static const uint8_t glyph_E[5] = {0x7F, 0x49, 0x49, 0x49, 0x41};
static const uint8_t glyph_I[5] = {0x00, 0x41, 0x7F, 0x41, 0x00};
static const uint8_t glyph_M[5] = {0x7F, 0x02, 0x0C, 0x02, 0x7F};
static const uint8_t glyph_R[5] = {0x7F, 0x09, 0x19, 0x29, 0x46};
static const uint8_t glyph_T[5] = {0x01, 0x01, 0x7F, 0x01, 0x01};

static const uint8_t glyph_play[5] =  {0x7F, 0x7F, 0x00, 0x7F, 0x7F};
static const uint8_t glyph_pause[5] = {0x7F, 0x7F, 0x3E, 0x1C, 0x08};

const uint8_t *font5x7_get(char c) {
  switch (c) {
    case '0': return glyph_0;
    case '1': return glyph_1;
    case '2': return glyph_2;
    case '3': return glyph_3;
    case '4': return glyph_4;
    case '5': return glyph_5;
    case '6': return glyph_6;
    case '7': return glyph_7;
    case '8': return glyph_8;
    case '9': return glyph_9;
    case ':': return glyph_colon;
    case 'A': return glyph_A;
    case 'E': return glyph_E;
    case 'I': return glyph_I;
    case 'M': return glyph_M;
    case 'R': return glyph_R;
    case 'T': return glyph_T;
    case ' ': return glyph_space;
    case '|': return glyph_play;
    case '>': return glyph_pause;
    default: return glyph_space;
  }
}
