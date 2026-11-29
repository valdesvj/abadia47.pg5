/*
 * ABADIA47 - the monks' phrases and the manuscripts, read from the game's own tables in the player's abadia.dsk.
 * (C) 2026 Victor Valdes (valdes.vj@gmail.com) - MIT (LICENSE.MIT)
 *
 * No text of the game is in this source. The formats are those of the Amstrad code (Manuel Abadia's disassembly,
 * 0x504a-0x505c and 0x3bd7-0x3c41):
 *   phrase table 0xbb00: entries ending in 0xff; a byte < 0xf9 is a word, with a space before it (not before the
 *                        first); 0xf9 n is word n joined to the last; 0xfa-0xfe a sign from the table at 0x38e2
 *   word table   0xb580: the letters of each word, the last one with bit 7 set (word 6 takes the Roman numeral
 *                        of the mirror room during the game)
 *   manuscripts  0x7300 (the first) and abadia8 0x2e58 (the last, copied to 0x8330 at the end): text, 0x0d new
 *                line, 0x0a new page, 0x1a end
 * The game's characters are upper-case ASCII, with '@' for the opening question mark and 'W' for N with tilde.
 */
#include "frases.h"

#define TABLA_FRASES   0xbb00
#define TABLA_PALABRAS 0xb580
#define TABLA_SIGNOS   0x38e2

int frase_decode(const uint8_t *roms, int n, char *buf, int len) {
  int p = TABLA_FRASES, out = 0, first = 1;
  for (int i = 0; i < n; i++) { while (roms[p] != 0xff) p++; p++; }
  while (roms[p] != 0xff && out < len - 1) {
    uint8_t b = roms[p++];
    if (b >= 0xfa) { buf[out++] = (char)(roms[TABLA_SIGNOS + b - 0xfa] & 0x7f); continue; }
    int space = !first;
    if (b == 0xf9) { space = 0; b = roms[p++]; }
    if (space && out < len - 1) buf[out++] = ' ';
    int w = TABLA_PALABRAS;
    for (int i = 0; i < b; i++) { while (!(roms[w] & 0x80)) w++; w++; }
    do { if (out < len - 1) buf[out++] = (char)(roms[w] & 0x7f); } while (!(roms[w++] & 0x80));
    first = 0;
  }
  buf[out] = 0;
  return out;
}

const uint8_t *manuscrito_inicio(const uint8_t *roms) { return roms + 0x7300; }
/* the final text is at 0x8330 once the game has copied ABADIA8's 0x6b28-0x803f to 0x8000 (0x38a7); before that,
   at ABADIA8 + 0x2b28 + 0x330 */
const uint8_t *manuscrito_final(const uint8_t *roms)  {
  return (roms[0x8000] == roms[0x1c000 + 0x2b28] && roms[0x8330] == roms[0x1c000 + 0x2b28 + 0x330] &&
          roms[0x8331] == roms[0x1c000 + 0x2b28 + 0x331]) ? roms + 0x8330 : roms + 0x1c000 + 0x2b28 + 0x330;
}
