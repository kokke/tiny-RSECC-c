#include "rs_ecc.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>


static void test_sec8(void);
static void test_sec16(void);
static void test_sec32(void);
static void test_dec8(void);
static void test_dec16(void);
static void test_dec32(void);

typedef rs_status (*encode_func)(const uint8_t*, int, uint8_t*);
typedef rs_status (*decode_func)(uint8_t*, int, uint8_t*, rs_fix*);

static void test_generic(encode_func rs_encode, decode_func rs_decode, int symbol_width, int is_dec);


int main(void)
{
  test_sec8();
  test_sec16();
  test_sec32();

  test_dec8();
  test_dec16();
  test_dec32();

  return 0;
}



static void test_generic(encode_func rs_encode, decode_func rs_decode, int symbol_width, int is_dec)
{
  int ncheckbytes = (is_dec ? 4 : 2) * symbol_width;
  uint8_t msg[] = "hi mom! what's for dinner?";
  uint8_t check_data[ncheckbytes];
  int msglen = (int) sizeof(msg);
  uint8_t buf[msglen + ncheckbytes];
  rs_fix f;

  memcpy(buf, msg, msglen);

  assert(rs_encode(msg, msglen, check_data) >= RS_OK);

  // corrupt one or two bytes in the message
  int corrupt_idx;
  for (corrupt_idx = 0; corrupt_idx < msglen; ++corrupt_idx)
  {
    buf[corrupt_idx] ^= 0xFF;

    // check that we can correct it and recover the error position
    assert(rs_decode(buf, msglen, check_data, &f) == RS_FIXED_1);
    assert(f.pos[0] == corrupt_idx);
    assert(memcmp(msg, buf, msglen) == 0);
  }
}

static void test_sec8(void)
{
  test_generic(rs_ecc_sec8_encode, rs_ecc_sec8_decode, 1, 0);
}

static void test_sec16(void)
{
  test_generic(rs_ecc_sec16_encode, rs_ecc_sec16_decode, 2, 0);
}

static void test_sec32(void)
{
  test_generic(rs_ecc_sec32_encode, rs_ecc_sec32_decode, 4, 0);
}

static void test_dec8(void)
{
  test_generic(rs_ecc_dec8_encode, rs_ecc_dec8_decode, 1, 1);
}

static void test_dec16(void)
{
  test_generic(rs_ecc_dec16_encode, rs_ecc_dec16_decode, 2, 1);
}

static void test_dec32(void)
{
  test_generic(rs_ecc_dec32_encode, rs_ecc_dec32_decode, 4, 1);
}

