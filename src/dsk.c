/*
 * ABADIA47 - the game's data from the player's own abadia.dsk (Amstrad CPC, EXTENDED or standard "MV - CPCEMU" DSK).
 * (C) 2026 Victor Valdes (valdes.vj@gmail.com) - MIT (LICENSE.MIT)
 *
 * The track layout and the order of the data blocks are those of VIGASOCO's Abadia driver by Manuel Abadia
 * (AbadiaDriver::filesLoaded): tracks 0x01-0x25, 0x0f00 bytes each, put together in the blocks abadia0..8 and each
 * block reversed. The DSK is read a track at a time from the file, so only the game's 0x24000 bytes are in the heap.
 */
#include <stdint.h>
#include <string.h>
#include "dsk.h"

#define TRACK_BYTES 0x0f00

/* the blocks: first track, last track, offset of the block's data, offset in the image, size */
typedef struct { uint8_t t0, t1; uint32_t from, to, size; } Block;
static const Block blocks[] = {
  { 0x01, 0x11, 0x0000, 0x00000, 0x4000 },        /* abadia0: the title picture */
  { 0x01, 0x11, 0x4000, 0x0c000, 0x4000 },        /* abadia3: graphics, words and phrases */
  { 0x01, 0x11, 0x8000, 0x20000, 0x4000 },        /* abadia8: screens, scoreboard, final manuscript */
  { 0x01, 0x11, 0xc000, 0x04100, 0x3f00 },        /* abadia1: the game's code and tables (from 0x0100) */
  { 0x12, 0x16, 0x0000, 0x1c000, 0x4000 },        /* abadia7: heights of the floors */
  { 0x17, 0x1b, 0x0000, 0x18000, 0x4000 },        /* abadia6 */
  { 0x1c, 0x21, 0x0000, 0x14000, 0x4000 },        /* abadia5 */
  { 0x21, 0x25, 0x0000, 0x08000, 0x4000 },        /* abadia2: code, the first manuscript */
};

const char *dsk_error(int e) {
  switch (e) {
    case DSK_OK:       return "ok";
    case DSK_EREAD:    return "cannot read the file";
    case DSK_EFORMAT:  return "not an Amstrad CPC DSK";
    case DSK_ETRACKS:  return "not the game's disk (tracks)";
    case DSK_EMEM:     return "no memory";
    case DSK_EBIN:     return "not the game's AMSDOS file";
    default:           return "?";
  }
}

/* where track t starts: an EXTENDED DSK has a size for each track (0x34-), a standard one ("MV - CPCEMU") one
   size for all of them (0x32-0x33) */
static uint32_t track_offset(const uint8_t *hdr, int t) {
  uint32_t off = 0x100;
  if (hdr[0] == 'E') { for (int i = 0; i < t; i++) off += (uint32_t)hdr[0x34 + i] * 256u; }
  else off += (uint32_t)t * (uint32_t)(hdr[0x32] | hdr[0x33] << 8);
  return off;
}

/* reads track t (its data: the first 0x0f00 bytes after the 0x100 track header) into dst */
static int read_track(dsk_read_fn rd, void *ctx, const uint8_t *hdr, int t, uint8_t *dst) {
  uint32_t off = track_offset(hdr, t);
  uint8_t th[0x18];
  if (rd(ctx, off, th, sizeof th)) return DSK_EREAD;
  if (memcmp(th, "Track-Info", 10)) return DSK_ETRACKS;
  uint32_t n = (uint32_t)th[0x14] * 256u * th[0x15];
  if (n > TRACK_BYTES) n = TRACK_BYTES;
  memset(dst, 0, TRACK_BYTES);
  return rd(ctx, off + 0x100, dst, n) ? DSK_EREAD : DSK_OK;
}

int dsk_load(dsk_read_fn rd, void *ctx, uint8_t *image, uint8_t *work) {
  uint8_t hdr[0x100];
  if (rd(ctx, 0, hdr, sizeof hdr)) return DSK_EREAD;
  if (memcmp(hdr, "EXTENDED CPC DSK File", 21) && memcmp(hdr, "MV - CPC", 8)) return DSK_EFORMAT;
  if (hdr[0x30] < 0x26 || hdr[0x31] != 1) return DSK_ETRACKS;

  memset(image, 0, DSK_IMAGE_SIZE);
  int group = -1;
  for (unsigned b = 0; b < sizeof blocks / sizeof blocks[0]; b++) {
    const Block *k = &blocks[b];
    /* the tracks of the group, one after the other in work (at most 0x11 tracks: 0xff00 bytes), read once a group */
    if (group != k->t0) for (int t = k->t0; t <= k->t1; t++) {
      int e = read_track(rd, ctx, hdr, t, work + (t - k->t0) * TRACK_BYTES);
      if (e) return e;
    }
    group = k->t0;
    const uint8_t *src = work + k->from;
    uint8_t *dst = image + k->to;
    for (uint32_t i = 0; i < k->size; i++) dst[k->size - i - 1] = src[i];   /* each block is stored backwards */
  }
  return DSK_OK;
}

uint32_t dsk_crc32(dsk_read_fn rd, void *ctx, uint32_t size) {
  uint8_t buf[512];
  uint32_t crc = 0xffffffffu;
  for (uint32_t p = 0; p < size; p += sizeof buf) {
    uint32_t n = size - p < sizeof buf ? size - p : sizeof buf;
    if (rd(ctx, p, buf, n)) return 0;
    for (uint32_t i = 0; i < n; i++) {
      crc ^= buf[i];
      for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
  }
  return ~crc;
}

/* ------------------------------------------------------------------ the game as AMSDOS files */
static const struct { const char *name; uint32_t to, size; } bins[DSK_BINS] = {
  { "ABADIA0.BIN", 0x00000, 0x4000 }, { "ABADIA1.BIN", 0x04100, 0x3f00 }, { "ABADIA2.BIN", 0x08000, 0x4000 },
  { "ABADIA3.BIN", 0x0c000, 0x4000 }, { "ABADIA5.BIN", 0x14000, 0x4000 }, { "ABADIA6.BIN", 0x18000, 0x4000 },
  { "ABADIA7.BIN", 0x1c000, 0x4000 }, { "ABADIA8.BIN", 0x20000, 0x4000 },
};

const char *dsk_bin_name(int i) { return bins[i].name; }

int dsk_load_bin(dsk_read_fn rd, void *ctx, int i, uint8_t *image) {
  uint8_t h[128];
  if (rd(ctx, 0, h, sizeof h)) return DSK_EREAD;
  unsigned sum = 0;
  for (int k = 0; k < 67; k++) sum += h[k];
  if ((sum & 0xffff) != (unsigned)(h[67] | h[68] << 8)) return DSK_EBIN;      /* the AMSDOS header's checksum */
  uint32_t len = (uint32_t)(h[64] | h[65] << 8 | h[66] << 16);
  if (h[18] != 2 || len != bins[i].size) return DSK_EBIN;                     /* a binary file of the block's size */
  return rd(ctx, 128, image + bins[i].to, len) ? DSK_EREAD : DSK_OK;
}
