/*
 * HIGHT reference implementation, following draft-kisa-hight-00.
 * Written for clarity: F0 and F1 are computed, not looked up in tables.
 */
#include "hight.h"

static uint8_t wk[8];   /* whitening keys */
static uint8_t sk[128]; /* subkeys, 4 per round */

static inline uint8_t rol8(uint8_t x, unsigned n)
{
    return (uint8_t)((x << n) | (x >> (8 - n)));
}

__attribute__((always_inline)) static inline uint8_t f0(uint8_t x)
{
    return rol8(x, 1) ^ rol8(x, 2) ^ rol8(x, 7);
}

__attribute__((always_inline)) static inline uint8_t f1(uint8_t x)
{
    return rol8(x, 3) ^ rol8(x, 4) ^ rol8(x, 6);
}

void hight_set_key(const uint8_t key[16])
{
    uint8_t k[16];
    uint8_t d = 0x5A; /* delta_0 = s6..s0 = 1011010 */
    int i, j;

    for (i = 0; i < 16; i++)
        k[i] = key[15 - i];

    for (i = 0; i < 4; i++) {
        wk[i] = k[i + 12];
        wk[i + 4] = k[i];
    }

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 16; j++) {
            int base = j & 8; /* 0 for the first eight, 8 for the second */
            sk[16 * i + j] = (uint8_t)(k[base + ((j - i) & 7)] + d);
            /* 7-bit LFSR: s(n+6) = s(n+2) ^ s(n-1) */
            d = (uint8_t)((d >> 1) | (((d ^ (d >> 3)) & 1) << 6));
        }
    }
}

void hight_encrypt(const uint8_t in[8], uint8_t out[8])
{
    uint8_t x0, x1, x2, x3, x4, x5, x6, x7;
    int i;

    /* initial transformation */
    x0 = (uint8_t)(in[7] + wk[0]);
    x1 = in[6];
    x2 = in[5] ^ wk[1];
    x3 = in[4];
    x4 = (uint8_t)(in[3] + wk[2]);
    x5 = in[2];
    x6 = in[1] ^ wk[3];
    x7 = in[0];

    /* rounds 0..30, each followed by a byte rotation */
    for (i = 0; i < 31; i++) {
        uint8_t t0 = x7 ^ (uint8_t)(f0(x6) + sk[4 * i + 3]);
        uint8_t t2 = (uint8_t)(x1 + (f1(x0) ^ sk[4 * i]));
        uint8_t t4 = x3 ^ (uint8_t)(f0(x2) + sk[4 * i + 1]);
        uint8_t t6 = (uint8_t)(x5 + (f1(x4) ^ sk[4 * i + 2]));

        x7 = x6;
        x5 = x4;
        x3 = x2;
        x1 = x0;
        x0 = t0;
        x2 = t2;
        x4 = t4;
        x6 = t6;
    }

    /* round 31, no rotation */
    x1 = (uint8_t)(x1 + (f1(x0) ^ sk[124]));
    x3 ^= (uint8_t)(f0(x2) + sk[125]);
    x5 = (uint8_t)(x5 + (f1(x4) ^ sk[126]));
    x7 ^= (uint8_t)(f0(x6) + sk[127]);

    /* final transformation */
    out[7] = (uint8_t)(x0 + wk[4]);
    out[6] = x1;
    out[5] = x2 ^ wk[5];
    out[4] = x3;
    out[3] = (uint8_t)(x4 + wk[6]);
    out[2] = x5;
    out[1] = x6 ^ wk[7];
    out[0] = x7;
}

void hight_decrypt(const uint8_t in[8], uint8_t out[8])
{
    uint8_t x0, x1, x2, x3, x4, x5, x6, x7;
    int i;

    /* undo final transformation */
    x0 = (uint8_t)(in[7] - wk[4]);
    x1 = in[6];
    x2 = in[5] ^ wk[5];
    x3 = in[4];
    x4 = (uint8_t)(in[3] - wk[6]);
    x5 = in[2];
    x6 = in[1] ^ wk[7];
    x7 = in[0];

    /* undo round 31 */
    x1 = (uint8_t)(x1 - (f1(x0) ^ sk[124]));
    x3 ^= (uint8_t)(f0(x2) + sk[125]);
    x5 = (uint8_t)(x5 - (f1(x4) ^ sk[126]));
    x7 ^= (uint8_t)(f0(x6) + sk[127]);

    /* undo rounds 30..0 */
    for (i = 30; i >= 0; i--) {
        uint8_t p0 = x1;
        uint8_t p2 = x3;
        uint8_t p4 = x5;
        uint8_t p6 = x7;
        uint8_t p7 = x0 ^ (uint8_t)(f0(p6) + sk[4 * i + 3]);
        uint8_t p1 = (uint8_t)(x2 - (f1(p0) ^ sk[4 * i]));
        uint8_t p3 = x4 ^ (uint8_t)(f0(p2) + sk[4 * i + 1]);
        uint8_t p5 = (uint8_t)(x6 - (f1(p4) ^ sk[4 * i + 2]));

        x0 = p0;
        x1 = p1;
        x2 = p2;
        x3 = p3;
        x4 = p4;
        x5 = p5;
        x6 = p6;
        x7 = p7;
    }

    /* undo initial transformation */
    out[7] = (uint8_t)(x0 - wk[0]);
    out[6] = x1;
    out[5] = x2 ^ wk[1];
    out[4] = x3;
    out[3] = (uint8_t)(x4 - wk[2]);
    out[2] = x5;
    out[1] = x6 ^ wk[3];
    out[0] = x7;
}
