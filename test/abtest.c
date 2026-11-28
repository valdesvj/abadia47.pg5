/*
 * ABADIA47 PC tests. (C) 2026 Victor Valdes - MIT (LICENSE.MIT)
 *
 * 1. A made-up disk (no data of the game): checks that dsk_load finds every track, puts the blocks in VIGASOCO's
 *    places and reverses them, and that frase_decode follows the table format (words, joined words, signs).
 * 2. With the player's own abadia.dsk (make test DSK=...) or the AMSDOS files ABADIA0-8.BIN (make test BIN=dir): its CRC, the 0x38 phrases decoded (only their lengths
 *    are printed) and the manuscripts' end markers.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dsk.h"
#include "frases.h"

static int fails;
static void check_image(const unsigned char *img);
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); fails++; } } while (0)

static int mem_rd(void *ctx, uint32_t off, void *dst, uint32_t n) {
  uint8_t **m = ctx; if (off + n > DSK_FILE_SIZE) return 1; memcpy(dst, *m + off, n); return 0;
}
static int file_rd(void *ctx, uint32_t off, void *dst, uint32_t n) {
  FILE *f = ctx; return fseek(f, (long)off, SEEK_SET) || fread(dst, 1, n, f) != n;
}

/* a disk of 0x28 tracks, 15 sectors of 256 bytes; each data byte says where it is: track ^ (offset * 7) */
static uint8_t *fake_disk(void) {
  uint8_t *d = calloc(1, DSK_FILE_SIZE + 0x10000);
  memcpy(d, "EXTENDED CPC DSK File\r\nDisk-Info\r\n", 34);
  d[0x30] = 0x28; d[0x31] = 1;
  uint32_t off = 0x100;
  for (int t = 0; t < 0x28; t++) {
    d[0x34 + t] = 0x10;                                      /* 0x1000 bytes a track with its header */
    memcpy(d + off, "Track-Info\r\n", 12);
    d[off + 0x14] = 1; d[off + 0x15] = 15;
    for (int i = 0; i < 0x0f00; i++) d[off + 0x100 + i] = (uint8_t)(t ^ (i * 7));
    off += 0x1000;
  }
  return d;
}

static void test_fake(void) {
  uint8_t *d = fake_disk(), *img = malloc(DSK_IMAGE_SIZE), *work = malloc(DSK_WORK_SIZE);
  int e = dsk_load(mem_rd, &d, img, work);
  CHECK(e == DSK_OK, "dsk_load: %s", dsk_error(e));
  /* abadia2 (tracks 0x21-0x25) at 0x8000, reversed: its first byte is the last of the group's 0x4000 */
  int i = 0x3fff, t = 0x21 + i / 0x0f00, o = i % 0x0f00;
  CHECK(img[0x8000] == (uint8_t)(t ^ (o * 7)), "abadia2 reversed (%02x)", img[0x8000]);
  /* abadia1 at 0x4100: from byte 0xc000 of the first group, 0x3f00 bytes reversed */
  i = 0xc000 + 0x3eff; t = 0x01 + i / 0x0f00; o = i % 0x0f00;
  CHECK(img[0x4100] == (uint8_t)(t ^ (o * 7)), "abadia1 at 0x4100 (%02x)", img[0x4100]);
  /* the same disk as a standard DSK: one track size for all, 0x1000 */
  memcpy(d, "MV - CPCEMU Disk-File\r\nDisk-Info\r\n", 34);
  d[0x32] = 0x00; d[0x33] = 0x10;
  memset(img, 0, DSK_IMAGE_SIZE);
  e = dsk_load(mem_rd, &d, img, work);
  CHECK(e == DSK_OK && img[0x4100] == (uint8_t)(t ^ (o * 7)), "standard DSK: %s", dsk_error(e));
  memcpy(d, "NOT A DISK", 10);
  CHECK(dsk_load(mem_rd, &d, img, work) == DSK_EFORMAT, "a file that isn't a DSK is refused");

  /* the phrase format on made-up tables (not the game's words) */
  uint8_t *roms = calloc(1, 0x20000);
  const char *words[] = { "ALFA", "BRAVO", "CHARLIE" };
  int w = 0xb580;
  for (int k = 0; k < 3; k++) { int n = (int)strlen(words[k]); memcpy(roms + w, words[k], n); roms[w + n - 1] |= 0x80; w += n; }
  const uint8_t signs[] = { 0xc0, 0xbf, 0xbb, 0xbd, 0xbc };
  memcpy(roms + 0x38e2, signs, 5);
  const uint8_t tab[] = { 0x00, 0xff,                        /* phrase 0: ALFA */
                          0xfa, 0x01, 0xf9, 0x02, 0xfe, 0x00, 0xfd, 0xff };   /* phrase 1: @BRAVOCHARLIE, ALFA. in the game's codes */
  memcpy(roms + 0xbb00, tab, sizeof tab);
  char b[64];
  frase_decode(roms, 0, b, sizeof b); CHECK(!strcmp(b, "ALFA"), "phrase 0: '%s'", b);
  frase_decode(roms, 1, b, sizeof b); CHECK(!strcmp(b, "@BRAVOCHARLIE< ALFA="), "phrase 1: '%s'", b);
  free(d); free(img); free(work); free(roms);
}

static void test_real(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) { printf("FAIL: cannot open %s\n", path); fails++; return; }
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  uint8_t h[0x40] = {0};
  fseek(f, 0, SEEK_SET);
  if (fread(h, 1, sizeof h, f) != sizeof h) printf("short file\n");
  /* the header: its name, tracks, sides, the track size (standard) and the first track sizes (EXTENDED) */
  printf("%s: %ld bytes, header \"%.21s\", %d tracks, %d sides, track size %04X, sizes %02X %02X %02X\n", path, size,
         (char *)h, h[0x30], h[0x31], h[0x32] | h[0x33] << 8, h[0x34], h[0x35], h[0x36]);
  uint32_t crc = dsk_crc32(file_rd, f, (uint32_t)size);
  printf("CRC %08X %s\n", crc, crc == DSK_CRC32 ? "(the game's)" : "(other copy)");
  uint8_t *img = malloc(DSK_IMAGE_SIZE), *work = malloc(DSK_WORK_SIZE);
  int e = dsk_load(file_rd, f, img, work);
  CHECK(e == DSK_OK, "dsk_load: %s", dsk_error(e));
  if (!e) check_image(img);
  fclose(f); free(img); free(work);
}

/* the game's memory, checked the same way from a disk or from the AMSDOS files */
static void check_image(const uint8_t *img) {
  const uint8_t *roms = img + 0x4000;
  char b[256]; int total = 0;
  for (int n = 0; n < FRASES_N; n++) { int l = frase_decode(roms, n, b, sizeof b); CHECK(l > 0, "phrase %d empty", n); total += l; }
  printf("%d phrases, %d characters\n", FRASES_N, total);
  CHECK(memchr(manuscrito_inicio(roms), 0x1a, 0xd00) != NULL, "first manuscript has no end");
  CHECK(memchr(manuscrito_final(roms), 0x1a, 0xa00) != NULL, "last manuscript has no end");
}

static void test_bins(const char *dir) {
  uint8_t *img = calloc(1, DSK_IMAGE_SIZE);
  for (int i = 0; i < DSK_BINS; i++) {
    char p[512]; snprintf(p, sizeof p, "%s/%s", dir, dsk_bin_name(i));
    FILE *f = fopen(p, "rb");
    if (!f) { printf("FAIL: cannot open %s\n", p); fails++; continue; }
    int e = dsk_load_bin(file_rd, f, i, img);
    CHECK(e == DSK_OK, "%s: %s", dsk_bin_name(i), dsk_error(e));
    fclose(f);
  }
  printf("%s: the %d AMSDOS files\n", dir, DSK_BINS);
  check_image(img);
  free(img);
}

int main(int argc, char **argv) {
  test_fake();
  if (argc > 1 && argv[1][0]) test_real(argv[1]);
  if (argc > 2 && argv[2][0]) test_bins(argv[2]);
  if (argc < 2 || (!argv[1][0] && !(argc > 2 && argv[2][0])))
    printf("(no DSK= or BIN= given: the game's own data not tested)\n");
  printf(fails ? "%d FAILED\n" : "all passed\n", fails);
  return fails != 0;
}
