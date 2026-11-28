/*
 * ABADIA47 - the game's data from the player's own abadia.dsk. (C) 2026 Victor Valdes - MIT (LICENSE.MIT)
 */
#ifndef DSK_H
#define DSK_H
#include <stdint.h>

#define DSK_FILE_SIZE  0x27400u           /* the game's disk image: 160,768 bytes */
#define DSK_CRC32      0xd37cf8e7u        /* its CRC-32, as VIGASOCO checks it */
#define DSK_IMAGE_SIZE 0x24000u           /* the game's memory, put together from the tracks */
#define DSK_WORK_SIZE  0xff00u            /* the buffer dsk_load needs for a group of tracks */

enum { DSK_OK, DSK_EREAD, DSK_EFORMAT, DSK_ETRACKS, DSK_EMEM, DSK_EBIN };

/* reads n bytes at offset off of the file into dst; 0 if all were read */
typedef int (*dsk_read_fn)(void *ctx, uint32_t off, void *dst, uint32_t n);

int dsk_load(dsk_read_fn rd, void *ctx, uint8_t *image, uint8_t *work);

/* The game as AMSDOS files (the unprotected release: ABADIA0.BIN ... ABADIA8.BIN, there is no ABADIA4): each a
   block of the game's memory with a 128-byte AMSDOS header, in order. */
#define DSK_BINS 8
const char *dsk_bin_name(int i);                          /* "ABADIA0.BIN" ... */
int dsk_load_bin(dsk_read_fn rd, void *ctx, int i, uint8_t *image);
uint32_t dsk_crc32(dsk_read_fn rd, void *ctx, uint32_t size);
const char *dsk_error(int e);

#endif
