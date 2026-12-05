/* Test the pinned upstream codec with an authored fixture.
 * [TESTED: 2026-12-06 · Win32 and Chromium · testcases/reports/2026-12-06_port_codec.md] */
#include <stdio.h>
#include <string.h>

#include "zlib.h"

int main(void) {
  const unsigned char expected[] = "KRINIK-PORT-PROBE-V1";
  const uLong expected_size = sizeof(expected) - 1;
  unsigned char compressed[128];
  unsigned char decoded[sizeof(expected) - 1];
  uLongf compressed_size = sizeof(compressed);
  uLongf decoded_size = sizeof(decoded);

  if (compress(compressed, &compressed_size, expected, expected_size) != Z_OK ||
      uncompress(decoded, &decoded_size, compressed, compressed_size) != Z_OK ||
      decoded_size != expected_size || memcmp(decoded, expected, expected_size) != 0) {
    fputs("codec round trip failed\n", stderr);
    return 1;
  }

  printf("upstream zlib %s: bytes=%lu crc32=%08lx\n", zlibVersion(),
         (unsigned long)decoded_size, (unsigned long)crc32(0, decoded, (uInt)decoded_size));
  return 0;
}
