![CI](https://github.com/kokke/tiny-RSECC-c/actions/workflows/c-cpp.yml/badge.svg)

# tiny-RSECC-c

## A small Reed-Solomon ECC implementation in C

### Description

Small and portable [Reed-Solomon](https://en.wikipedia.org/wiki/Reed%E2%80%93Solomon_error_correction)-type [Forward Error Correction (FEC)](https://simple.wikipedia.org/wiki/Forward_error_correction), also known as [Error Correcting Codes (ECC)](https://en.wikipedia.org/wiki/Error_correction_code).

This library contains two kinds of codes: Single-Error-Correcting/SEC and Double-Error-Correcting/DEC.

The SEC-kind is a Doubly-extended RS / Hamming (xorshift basis) code. The DEC-kind is a traditional RS-code.

Both kinds are available in 8/16/32 bit-symbol-width. All are [Maximum Distance Separable/MDS codes](https://en.wikipedia.org/wiki/Singleton_bound#MDS_codes), meaning they have optimal error correction for their size and achieve the theoretical maximum error-detection: ability to correct up to `(n-k)/2` errors (k=length of msg, n=length of msg + check-symbols).

### Design goals

The main design goal of this library is to be small, correct, self contained and use few resources while retaining acceptable performance and feature completeness. Clarity of the code is also highly valued. 

### Notable features and omissions

- Small code and binary size: ~1000SLoC, 226bytes object code for SEC8 and <1kb for DEC32 when compiled for ARM Thumb.
- No internal memory allocation. All memory gets passed by the caller, and error-correction happens in-place.
- Randomized testing and verification against the theoretical behaviour (see [STATISTICS.md](STATISTICS.md))
- Python model-implementations (see the `scripts/`-folder)

| Function        | Field / Polynomial     | [n,k,d] (symbols)         | Parity    | Max payload        | Corrects
|-----------------|------------------------|---------------------------|-----------|--------------------|----------------------------------------
| `rs_ecc_sec8`   | GF(2^8) / 0x11D        | [257,255,3]               | 2 bytes   | 255 bytes          | 1 byte
| `rs_ecc_sec16`  | GF(2^16) / 0x1100B     | [65537,65535,3]           | 4 bytes   | 131070 bytes       | 1 aligned 16-bit word (up to 2 bytes)
| `rs_ecc_sec32`  | GF(2^32) / 0x100400007 | [4294967297,4294967295,3] | 8 bytes   | ~16GB (see note)   | 1 aligned 32-bit word (up to 4 bytes)
| `rs_ecc_dec8`   | GF(2^8) / 0x11D        | [255,251,5]               | 4 bytes   | 251 bytes          | 2 bytes
| `rs_ecc_dec16`  | GF(2^16) / 0x1100B     | [65535,65531,5]           | 8 bytes   | 131062 bytes       | 2 aligned 16-bit words (up to 4 bytes)
| `rs_ecc_dec32`  | GF(2^32) / 0x100400007 | [4294967295,4294967291,5] | 16 bytes  | ~16GB (see note)   | 2 aligned 32-bit words (up to 8 bytes)

Note: Encoding and decoding are both [O(n)](https://en.wikipedia.org/wiki/Time_complexity#Linear_time) in payload length, so large blocks are slow. Each block corrects a fixed number of symbols regardless of its length, so splitting large payloads into smaller blocks gives more robust protection.

There are six different varieties:

- 8-bit symbols, 2 bytes of parity, can correct a single byte error in payloads up to 255 bytes
- 16-bit symbols, 4 bytes of parity, can correct (up to) two bytes of error in payloads up to 131070 bytes
- 32-bit symbols, 8 bytes of parity, can correct (up to) four bytes of error in payloads up to 16 gigabytes
- 8-bit symbols, 4 bytes of parity, can correct two byte errors in payloads up to 251 bytes
- 16-bit symbols, 8 bytes of parity, can correct (up to) four byte errors in payloads up to 131062 bytes
- 32-bit symbols, 16 bytes of parity, can correct (up to) eight byte errors in payloads up to 16 gigabytes

### API

The API is very simple and looks like this (I am using C99 <stdint.h>-style annotated types):

```c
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


// Single-error-correcting, 2 check bytes, max 255 bytes data
rs_status rs_ecc_sec8_encode(const uint8_t *data, int len, uint8_t check[2]);
rs_status rs_ecc_sec8_decode(uint8_t *data, int len, uint8_t check[2], rs_fix *fix);

// Single-error-correcting, 4 check bytes (2 check symbols), max 131070 bytes data
rs_status rs_ecc_sec16_encode(const uint8_t *data, int len, uint8_t check[4]);
rs_status rs_ecc_sec16_decode(uint8_t *data, int len, uint8_t check[4], rs_fix *fix);

// Single-error-correcting, 8 check bytes (2 check symbols), max 16GB data
rs_status rs_ecc_sec32_encode(const uint8_t *data, int len, uint8_t check[8]);
rs_status rs_ecc_sec32_decode(uint8_t *data, int len, uint8_t check[8], rs_fix *fix);

// Double-error-correcting, 4 check bytes, max 251 bytes data
rs_status rs_ecc_dec8_encode(const uint8_t *data, int len, uint8_t check[4]);
rs_status rs_ecc_dec8_decode(uint8_t *data, int len, uint8_t check[4], rs_fix *fix);

// Double-error-correcting, 8 check bytes (4 check symbols), max 131062 bytes data
rs_status rs_ecc_dec16_encode(const uint8_t *data, int len, uint8_t check[8]);
rs_status rs_ecc_dec16_decode(uint8_t *data, int len, uint8_t check[8], rs_fix *fix);

// Double-error-correcting, 16 check bytes (4 check symbols), max 16GB data
rs_status rs_ecc_dec32_encode(const uint8_t *data, int len, uint8_t check[16]);
rs_status rs_ecc_dec32_decode(uint8_t *data, int len, uint8_t check[16], rs_fix *fix);

```

## Build and test

Makefile targets:

```
$ make help
all                            Build everything
test                           Run tests
stats                          Calculate statistics
clean                          Clean up build artifacts etc.
```

`make stats` (needs python3, takes a few minutes) runs a Monte Carlo test of the decoders beyond their correction radius and compares miscorrection / detection rates with exact theory for MDS codes, see [STATISTICS.md](STATISTICS.md). `SAMPLES=N` sets the max samples per row (default 10000000).

Variants can be enabled or removed individually with `RS_SEC8_ENABLED`, `RS_SEC16_ENABLED`, `RS_SEC32_ENABLED`, `RS_DEC8_ENABLED`, `RS_DEC16_ENABLED` and `RS_DEC32_ENABLED` (default 1), e.g. `gcc -DRS_DEC16_ENABLED=0 -c src/rs_ecc.c`.

`RS_GF_INV_FERMAT` (default 1) selects the field inverse used by DEC8/DEC16: `b^(2^m-2)` (Fermat) or loop stepping `b` by alpha until it reaches 1 (`-DRS_GF_INV_FERMAT=0`, ~10x slower for DEC16). DEC32 always uses Fermat.

