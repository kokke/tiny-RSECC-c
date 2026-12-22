/*

Monte Carlo test of decoder behavior beyond the correction radius.

For each code, payload length and error count w, inject w random nonzero symbol errors at distinct random
symbol positions (data and check) and classify the decoder outcome. Outputs a CSV consumed by scripts/rs_stats.py.
 
Usage:

  random_test [max_samples_per_row] [seed] [jobs] [byte_budget] [progress]   Without args it runs a quick self-check and outputs nothing.

byte_budget caps the bytes decoded per row (samples * codeword bytes), limiting samples for long payloads. 0 = no cap.

With jobs > 1 this process does 1/jobs of the work (samples, byte budget and min samples), so jobs processes with
distinct seeds can run in parallel and their CSVs be summed per row (see `make stats`).

progress = 1 prints percentage done (by bytes decoded) to stderr.

*/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "rs_ecc.h"

#define MAX_BUF       (131070 + 16)
#define BYTE_BUDGET   2000000000LL // default byte_budget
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

static long long row_samples(int nbytes, long long max_samples, long long budget, long long min_samples)
{
  long long samples = max_samples;
  if ((budget > 0) && ((samples * nbytes) > budget)) samples = budget / nbytes;
  if (samples < min_samples) samples = min_samples;
  return samples;
}

static int max_w(const code* cd, int n)
{
  return ((cd->t + 4) < n) ? (cd->t + 4) : n;
}

int main(int argc, char* argv[])
{
  long long max_samples = (argc > 1) ? atoll(argv[1])             : 2000;
  uint64_t seed         = (argc > 2) ? strtoull(argv[2], NULL, 0) : (uint64_t)time(0);
  long long jobs        = (argc > 3) ? atoll(argv[3])             : 1;
  long long budget      = ((argc > 4) ? atoll(argv[4]) : BYTE_BUDGET) / jobs;
  long long min_samples = (MIN_SAMPLES + jobs - 1) / jobs;
  int progress          = (argc > 5) && atoi(argv[5]);

  assert(jobs >= 1);
  rng_state = seed;
  max_samples = (max_samples + jobs - 1) / jobs;

  if (progress) fprintf(stderr, "Calculating error statistics\n");

  int csv = (argc > 1);
  if (csv) printf("code,sym_bits,check_syms,t,len_bytes,n_syms,w,samples,corrected,undetected,miscorrected,detected,seed\n");

  const size_t ncodes = sizeof(codes) / sizeof(codes[0]);
  size_t c;
  int li;

  // total bytes to decode, for progress
  long long total = 0, done = 0;
  int permille = -1;
  for (c = 0; c < ncodes; ++c)
  {
    for (li = 0; codes[c].lens[li] != 0; ++li)
    {
      int nbytes = codes[c].lens[li] + (codes[c].sym * codes[c].nchk);
      total += row_samples(nbytes, max_samples, budget, min_samples) * nbytes * max_w(&codes[c], nbytes / codes[c].sym);
    }
  }

  for (c = 0; c < ncodes; ++c)
  {
    const code* cd = &codes[c];
    for (li = 0; cd->lens[li] != 0; ++li)
    {
      int len = cd->lens[li];
      int nbytes = len + (cd->sym * cd->nchk);
      int n = nbytes / cd->sym;
      long long samples = row_samples(nbytes, max_samples, budget, min_samples);

      int w;
      for (w = 1; w <= max_w(cd, n); ++w)
      {
        long long cnt[4] = { 0 }; // corrected, undetected, miscorrected, detected
        long long s;
        for (s = 0; s < samples; ++s)
        {
          if ((s % 256) == 0)
          {
            int pm = (int)(((done + (s * nbytes)) * 1000) / total);
            if (progress && (pm != permille))
            {
              permille = pm;
              fprintf(stderr, "\x1b[2K\r%.01f%% done", pm / 10.0); // VT100 Escape sequence to clear line: ^[[2K
            }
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
        done += samples * nbytes;
        if (csv) printf("%s,%d,%d,%d,%d,%d,%d,%lld,%lld,%lld,%lld,%lld,%llu\n", cd->name, 8 * cd->sym, cd->nchk, cd->t, len, n, w, samples, cnt[0], cnt[1], cnt[2], cnt[3], (unsigned long long)seed);
        fflush(stdout);
      }
    }
  }

  if (progress) fprintf(stderr, "\x1b[2K\r100.0%% done\nWaiting for other processes to finish...\n");
  return 0;
}

