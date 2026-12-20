#ifndef __RS_ECC_H__
#define __RS_ECC_H__


#include <stdint.h>

#define RS_SEC8_MAX_LEN   255
#define RS_SEC16_MAX_LEN  131070
#define RS_DEC8_MAX_LEN   251
#define RS_DEC16_MAX_LEN  131062
#define RS_SEC32_MAX_LEN  17179869180LL
#define RS_DEC32_MAX_LEN  17179869164LL

// Variants can be disabled individually with -DRS_<VARIANT>_ENABLED=0.
#ifndef RS_SEC8_ENABLED
  #define RS_SEC8_ENABLED 1
#endif
#ifndef RS_SEC16_ENABLED
  #define RS_SEC16_ENABLED 1
#endif
#ifndef RS_SEC32_ENABLED
  #define RS_SEC32_ENABLED 1
#endif
#ifndef RS_DEC8_ENABLED
  #define RS_DEC8_ENABLED 1
#endif
#ifndef RS_DEC16_ENABLED
  #define RS_DEC16_ENABLED 1
#endif
#ifndef RS_DEC32_ENABLED
  #define RS_DEC32_ENABLED 1
#endif

// Field inverse for DEC8/DEC16: 1 = b^(2^m-2) (Fermat), 0 = step by alpha until b == 1 (slow for DEC16). DEC32 always uses Fermat
#ifndef RS_GF_INV_FERMAT
  #define RS_GF_INV_FERMAT 1
#endif



typedef enum
{
    RS_INVALID_INPUT = -2, // len outside the supported range
    RS_UNCORRECTABLE = -1,
    RS_OK            =  0,
    RS_FIXED_1       =  1, // number of bytes corrected
    RS_FIXED_2       =  2,
    RS_FIXED_3       =  3,
    RS_FIXED_4       =  4,
    RS_FIXED_5       =  5,
    RS_FIXED_6       =  6,
    RS_FIXED_7       =  7,
    RS_FIXED_8       =  8,
} rs_status;

// Byte offsets of the corrected bytes in data-input
typedef struct
{
    int pos[8];
} rs_fix;


#if RS_SEC8_ENABLED
// Single-error-correcting, 2 check bytes, max 255 bytes data
rs_status rs_ecc_sec8_encode(const uint8_t* data, int len, uint8_t check[2]);
rs_status rs_ecc_sec8_decode(uint8_t* data, int len, uint8_t check[2], rs_fix* fix);
#endif

#if RS_SEC16_ENABLED
// Single-error-correcting, 4 check bytes (2 check symbols), max 131070 bytes data
rs_status rs_ecc_sec16_encode(const uint8_t* data, int len, uint8_t check[4]);
rs_status rs_ecc_sec16_decode(uint8_t* data, int len, uint8_t check[4], rs_fix* fix);
#endif

#if RS_SEC32_ENABLED
// Single-error-correcting, 8 check bytes (2 check symbols), max 16gigabytes data
rs_status rs_ecc_sec32_encode(const uint8_t* data, int len, uint8_t check[8]);
rs_status rs_ecc_sec32_decode(uint8_t* data, int len, uint8_t check[8], rs_fix* fix);
#endif

#if RS_DEC8_ENABLED
// Double-error-correcting, 4 check bytes, max 251 bytes data
rs_status rs_ecc_dec8_encode(const uint8_t* data, int len, uint8_t check[4]);
rs_status rs_ecc_dec8_decode(uint8_t* data, int len, uint8_t check[4], rs_fix* fix);
#endif

#if RS_DEC16_ENABLED
// Double-error-correcting, 8 check bytes (4 check symbols), max 131062 bytes data
rs_status rs_ecc_dec16_encode(const uint8_t* data, int len, uint8_t check[8]);
rs_status rs_ecc_dec16_decode(uint8_t* data, int len, uint8_t check[8], rs_fix* fix);
#endif

#if RS_DEC32_ENABLED
// Double-error-correcting, 16 check bytes (4 check symbols), max 16gigabytes data
rs_status rs_ecc_dec32_encode(const uint8_t* data, int len, uint8_t check[16]);
rs_status rs_ecc_dec32_decode(uint8_t* data, int len, uint8_t check[16], rs_fix* fix);
#endif



#endif /* #ifndef __RS_ECC_H__ */

