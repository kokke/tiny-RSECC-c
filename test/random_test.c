/*

Monte Carlo test of decoder behavior beyond the correction radius.

For each code, payload length and error count w, inject w random nonzero symbol errors at distinct random
symbol positions (data and check) and classify the decoder outcome. Outputs a CSV consumed by scripts/rs_stats.py.
 
Usage:

  random_test [max_samples_per_row] [seed]       Without args it runs a quick self-check and outputs nothing.

*/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "rs_ecc.h"

#define MAX_BUF       (131070 + 16)
#define BYTE_BUDGET   2000000000LL // max bytes decoded per row, caps samples for long payloads
#define MIN_SAMPLES   1000

typedef rs_status (*enc_fn)(const uint8_t*, int, uint8_t*);
typedef rs_status (*dec_fn)(uint8_t*, int, uint8_t*, rs_fix*);

typedef struct
{
  const char* name;
  enc_fn enc;
  dec_fn dec;
  int sym;      // bytes per symbol
  int nchk;     // check symbols
  int t;        // correction radius
  int lens[6];  // payload lengths in bytes (multiples of sym), 0-terminated
} code;

static const code codes[] =
{
  // NAME    ENCODE-FUNCTION      DECODE-FUNCTION      SYM    NCHK  T    PAYLOAD LENGTHS
  { "sec8",  rs_ecc_sec8_encode,  rs_ecc_sec8_decode,  1,     2,    1,   { 4,  16,   64,    255    } },
  { "sec16", rs_ecc_sec16_encode, rs_ecc_sec16_decode, 2,     2,    1,   { 16, 1024, 16384, 131070 } },
  { "sec32", rs_ecc_sec32_encode, rs_ecc_sec32_decode, 4,     2,    1,   { 16, 1024, 65536         } },
  { "dec8",  rs_ecc_dec8_encode,  rs_ecc_dec8_decode,  1,     4,    2,   { 4,  16,   64,    251    } },
  { "dec16", rs_ecc_dec16_encode, rs_ecc_dec16_decode, 2,     4,    2,   { 16, 1024, 16384, 131062 } },
  { "dec32", rs_ecc_dec32_encode, rs_ecc_dec32_decode, 4,     4,    2,   { 16, 1024, 65536         } },
};

static uint8_t org[MAX_BUF];
static uint8_t buf[MAX_BUF];

static uint64_t rng_state;

static uint64_t rng(void) // splitmix64
{
  uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31);
}

static void inject(int sym, int n, int w)
{
  int pos[16];
  int i, j, k;
  for (i = 0; i < w; ++i)
  {
    do
    {
      pos[i] = (int)(rng() % (uint64_t)n);
      for (j = 0; (j < i) && (pos[j] != pos[i]); ++j) {}
    } while (j < i);

    uint64_t e;
    do { e = rng() & (sym == 4 ? 0xFFFFFFFFULL : sym == 2 ? 0xFFFFULL : 0xFFULL); } while (e == 0);
    for (k = 0; k < sym; ++k)
    {
      buf[(pos[i] * sym) + k] ^= (uint8_t)(e >> (8 * k));
    }
  }
}

int main(int argc, char* argv[])
{
  long long max_samples = (argc > 1) ? atoll(argv[1]) : 2000;
  rng_state = (argc > 2) ? strtoull(argv[2], NULL, 0) : (uint64_t)time(0);

  int csv = argc > 1;
  if (csv) printf("code,sym_bits,check_syms,t,len_bytes,n_syms,w,samples,corrected,undetected,miscorrected,detected\n");

  size_t c;
  for (c = 0; c < sizeof(codes) / sizeof(codes[0]); ++c)
  {
    const code* cd = &codes[c];
    int li;
    for (li = 0; cd->lens[li] != 0; ++li)
    {
      int len = cd->lens[li];
      int nbytes = len + (cd->sym * cd->nchk);
      int n = nbytes / cd->sym;
      long long samples = max_samples;
      if ((samples * nbytes) > BYTE_BUDGET) samples = BYTE_BUDGET / nbytes;
      if (samples < MIN_SAMPLES) samples = MIN_SAMPLES;

      int w;
      for (w = 1; (w <= cd->t + 4) && (w <= n); ++w)
      {
        long long cnt[4] = { 0 }; // corrected, undetected, miscorrected, detected
        long long s;
        for (s = 0; s < samples; ++s)
        {
          if ((s % 256) == 0)
          {
            int i;
            for (i = 0; i < len; ++i) org[i] = (uint8_t)rng();
            assert(RS_OK == cd->enc(org, len, &org[len]));
          }
          memcpy(buf, org, (size_t)nbytes);
          inject(cd->sym, n, w);
          rs_status st = cd->dec(buf, len, &buf[len], NULL);
          assert(st != RS_INVALID_INPUT);
          if (memcmp(buf, org, (size_t)nbytes) == 0) { assert(st > RS_OK); cnt[0]++; }
          else if (st == RS_OK)                      { cnt[1]++; }
          else if (st > RS_OK)                       { cnt[2]++; }
          else                                       { cnt[3]++; }
        }
        // within the correction radius everything must be corrected, beyond it nothing can be
        assert((w <= cd->t) ? (cnt[0] == samples) : (cnt[0] == 0));
        if (csv) printf("%s,%d,%d,%d,%d,%d,%d,%lld,%lld,%lld,%lld,%lld\n", cd->name, 8 * cd->sym, cd->nchk, cd->t, len, n, w, samples, cnt[0], cnt[1], cnt[2], cnt[3]);
        fflush(stdout);
      }
    }
  }

  return 0;
}
