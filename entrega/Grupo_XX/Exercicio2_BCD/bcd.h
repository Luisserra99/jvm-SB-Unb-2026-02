#ifndef BCD_H
#define BCD_H

#include <stdint.h>

enum { BCD_OK = 0, BCD_INVALID = 1, BCD_OVERFLOW = 2 };

/* Operandos e resultado: 16 algarismos BCD compactados (1 por nibble);
   o nibble menos significativo (bits 0-3) guarda as unidades. */
int bcd_add(uint64_t a, uint64_t b, uint64_t *result);
int bcd_sub(uint64_t a, uint64_t b, uint64_t *result, int *negative);

#endif
