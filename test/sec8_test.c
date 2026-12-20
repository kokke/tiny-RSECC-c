#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "rs_ecc.h"


#define PARSIZE      2
#define BUFSIZE      (RS_SEC8_MAX_LEN - PARSIZE)


static uint8_t buf[BUFSIZE + PARSIZE];
static uint8_t org[BUFSIZE + PARSIZE];


static uint32_t random_bit_index(void);
static uint32_t random_byte_index(uint32_t max);
static void randomly_flip_bits(int byte_idx, int nbits);


// book-keeping / stats
int bit_idx_min = 0xff;
int bit_idx_max = -1;
int nbits_min = 0xff;
int nbits_max = -1;
int byte_idx_min = 0xff;
int byte_idx_max = -1;



int main(void)
{
  // seed PRNG
  srand((uint32_t)time((time_t)0));

  int i, j;
  const int niter = 10000000;

  printf("Testing %d random permutations:\n", niter);

  for (i = 0; i < niter; ++i)
  {
    if (i % (niter / 1000) == 0) { printf("\x1b[2K\r%.01f%% done", 100.0 * ((double)i/(double)niter) ); fflush(stdout); } // VT100 Escape sequence to clear line: ^[[2K

    // randomize input data
    for (j = 0; j < BUFSIZE; ++j)
    {
      buf[j] = ((uint8_t) rand());
      org[j] = buf[j];
    }

    // encode check-bytes
    uint8_t c[PARSIZE];
    rs_ecc_sec8_encode(buf, sizeof(buf), c);

    // insert bit-flips
    randomly_flip_bits((int)random_byte_index(sizeof(buf)), (int)random_bit_index() + 1);

    // decode and recover original code
    rs_status res = rs_ecc_sec8_decode(buf, sizeof(buf), c, NULL);

    // this should happen without errors
    assert(res >= RS_OK);

    assert(memcmp(buf, org, BUFSIZE) == 0);
  }

  printf("\x1b[2K\r%.01f%% done\n", 100.0 * ((double)i/(double)niter) );
  printf("  bit indices were [%d:%d]\n", bit_idx_min, bit_idx_max);
  printf("  byte indices were [%d:%d]\n", byte_idx_min, byte_idx_max);
  printf("  nbits were [%d:%d]\n", nbits_min, nbits_max);
  printf("\n");

  return 0;
}


static uint32_t random_bit_index(void)
{
  return ((uint32_t) rand()) % 8;
}


static uint32_t random_byte_index(uint32_t max)
{
  return ((uint32_t) rand()) % max;
}


static void randomly_flip_bits(int byte_idx, int nbits)
{
  int nbits_flipped = 0;
  int bits[nbits];
  int i;
  
  // statistics/bookkeeping
  if (nbits < nbits_min) nbits_min = nbits;
  if (nbits > nbits_max) nbits_max = nbits;
  if (byte_idx < byte_idx_min) byte_idx_min = byte_idx;
  if (byte_idx > byte_idx_max) byte_idx_max = byte_idx;


  // set all bit indices to -1
  for (i = 0; i < nbits; ++i)
  {
    bits[i] = -1;
  }
  
  // keep going until we've selected 'nbits' indices where we can flip the bits
  while (nbits_flipped != nbits)
  {
    int candidate_bit = (int)random_bit_index();
    int j;
    for (j = 0; j < nbits; ++j)
    {
      if (bits[candidate_bit] == -1)
      {
        bits[candidate_bit] = candidate_bit;
        nbits_flipped += 1;
        break;
      }
    }
  }

  // now we should have bits populated with bit indices to flip
  
  for (i = 0; i < nbits; ++i)
  {
    assert(bits[i] != -1);
    assert(bits[i] >= 0);
    assert(bits[i] <= 7);
    if (bits[i] < bit_idx_min) bit_idx_min = bits[i];
    if (bits[i] > bit_idx_max) bit_idx_max = bits[i];
  }

  for (i = 0; i < nbits; ++i)
  {
    buf[byte_idx] ^= (1U << bits[i]); // flip bit at idx 0-7
  }
}


