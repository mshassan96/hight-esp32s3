/* HIGHT block cipher: 64-bit block, 128-bit key, 32 rounds. */
#ifndef HIGHT_H
#define HIGHT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Byte order: arrays are written exactly as the specification prints them,
 * most significant byte first.
 *   key[0]   = K15 ... key[15]  = K0
 *   block[0] = P7  ... block[7] = P0   (same for ciphertext C7..C0)
 */
void hight_set_key(const uint8_t key[16]);
void hight_encrypt(const uint8_t in[8], uint8_t out[8]);
void hight_decrypt(const uint8_t in[8], uint8_t out[8]);

#ifdef __cplusplus
}
#endif

#endif /* HIGHT_H */
