#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "rs_ecc.h"

#define MAX_LEN   255
#define N_CHECK   4
#define N_SAMPLES 20000

static uint32_t rng_state = 0x2545F491u;

static uint32_t rnd(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static uint8_t rnd_nz(void)
{
    uint8_t v;
    do v = (uint8_t)rnd(); while (v == 0);
    return v;
}

enum outcome { CORRECTED, DETECTED, MISCORRECTED };

typedef struct {
    long total, corrected, detected, miscorrected;
} tally_t;

static void tally_add(tally_t *t, enum outcome o)
{
    t->total++;
    if (o == CORRECTED) t->corrected++;
    else if (o == DETECTED) t->detected++;
    else t->miscorrected++;
}

// Flips bytes at pos[] (index into data || check) by val[], decodes,
// and classifies the result against the original data and check bytes.
static enum outcome trial(const uint8_t *data, int len, const uint8_t *check,
                          const int *pos, const uint8_t *val, int n)
{
    uint8_t d[MAX_LEN], c[N_CHECK];
    memcpy(d, data, (size_t)len);
    memcpy(c, check, N_CHECK);

    for (int i = 0; i < n; ++i) {
        if (pos[i] < len) d[pos[i]] ^= val[i];
        else              c[pos[i] - len] ^= val[i];
    }

    rs_status ret = rs_ecc_dec8_decode(d, len, c, NULL);
    if (memcmp(d, data, (size_t)len) == 0 && memcmp(c, check, N_CHECK) == 0)
        return CORRECTED;
    return ret < 0 ? DETECTED : MISCORRECTED;
}

typedef struct {
    const char *name;
    int required;  // 1: must be fully corrected, otherwise informational
    tally_t tally;
} category_t;

enum { CAT_ZERO, CAT_SINGLE_PAYLOAD, CAT_SINGLE_PARITY, CAT_DOUBLE_PAYLOAD,
       CAT_DOUBLE_PARITY, CAT_MIXED, CAT_TRIPLE, CAT_COUNT };

// Returns the number of violated required guarantees.
static int run_length(int len)
{
    uint8_t data[MAX_LEN], check[N_CHECK];
    for (int i = 0; i < len; ++i) data[i] = (uint8_t)rnd();
    rs_ecc_dec8_encode(data, len, check);

    category_t cat[CAT_COUNT] = {
        [CAT_ZERO]           = { "0 errors",              1, {0} },
        [CAT_SINGLE_PAYLOAD] = { "1 err, payload",        1, {0} },
        [CAT_SINGLE_PARITY]  = { "1 err, parity",         1, {0} },
        [CAT_DOUBLE_PAYLOAD] = { "2 err, payload",        1, {0} },
        [CAT_DOUBLE_PARITY]  = { "2 err, parity",         1, {0} },
        [CAT_MIXED]          = { "2 err, payload+parity", 1, {0} },
        [CAT_TRIPLE]         = { "3 err, random",         0, {0} },
    };

    int pos[3] = { 0 };
    uint8_t val[3] = { 0 };

    // Zero errors: must return 0 and leave everything untouched.
    tally_add(&cat[CAT_ZERO].tally, trial(data, len, check, pos, val, 0));

    // Single error in every payload and parity byte, every nonzero value.
    for (int p = 0; p < len; ++p) {
        pos[0] = p;
        for (int v = 1; v < 256; ++v) {
            val[0] = (uint8_t)v;
            tally_add(&cat[CAT_SINGLE_PAYLOAD].tally,
                      trial(data, len, check, pos, val, 1));
        }
    }
    for (int p = len; p < len + N_CHECK; ++p) {
        pos[0] = p;
        for (int v = 1; v < 256; ++v) {
            val[0] = (uint8_t)v;
            tally_add(&cat[CAT_SINGLE_PARITY].tally,
                      trial(data, len, check, pos, val, 1));
        }
    }

    // Two payload errors: every position pair, 3 random value pairs each.
    for (int p = 0; p < len; ++p) {
        for (int q = p + 1; q < len; ++q) {
            pos[0] = p;
            pos[1] = q;
            for (int k = 0; k < 3; ++k) {
                val[0] = rnd_nz();
                val[1] = rnd_nz();
                tally_add(&cat[CAT_DOUBLE_PAYLOAD].tally,
                          trial(data, len, check, pos, val, 2));
            }
        }
    }

    // Two parity errors: every parity pair, every value pair.
    for (int p = len; p < len + N_CHECK; ++p) {
        for (int q = p + 1; q < len + N_CHECK; ++q) {
            pos[0] = p;
            pos[1] = q;
            for (int v1 = 1; v1 < 256; ++v1) {
                for (int v2 = 1; v2 < 256; ++v2) {
                    val[0] = (uint8_t)v1;
                    val[1] = (uint8_t)v2;
                    tally_add(&cat[CAT_DOUBLE_PARITY].tally,
                              trial(data, len, check, pos, val, 2));
                }
            }
        }
    }

    // One payload error plus one parity error: every pair, 16 value pairs.
    for (int p = 0; p < len; ++p) {
        for (int q = len; q < len + N_CHECK; ++q) {
            pos[0] = p;
            pos[1] = q;
            for (int k = 0; k < 16; ++k) {
                val[0] = rnd_nz();
                val[1] = rnd_nz();
                tally_add(&cat[CAT_MIXED].tally,
                          trial(data, len, check, pos, val, 2));
            }
        }
    }

    // Three random errors anywhere (sampled, informational only).
    for (int s = 0; s < N_SAMPLES; ++s) {
        for (int i = 0; i < 3; ++i) {
            int dup;
            do {
                pos[i] = (int)(rnd() % (uint32_t)(len + N_CHECK));
                dup = 0;
                for (int j = 0; j < i; ++j) dup |= pos[j] == pos[i];
            } while (dup);
            val[i] = rnd_nz();
        }
        tally_add(&cat[CAT_TRIPLE].tally, trial(data, len, check, pos, val, 3));
    }

    int failures = 0;
    printf("len=%d\n", len);
    for (int i = 0; i < CAT_COUNT; ++i) {
        tally_t *t = &cat[i].tally;
        int ok = t->corrected == t->total;
        if (cat[i].required && !ok) failures++;
        printf("  %-22s %7ld/%-7ld  detected %6ld  miscorrected %6ld  %s\n",
               cat[i].name, t->corrected, t->total, t->detected,
               t->miscorrected,
               cat[i].required ? (ok ? "PASS" : "FAIL")
                               : (ok ? "ok" : "not guaranteed"));
    }
    printf("\n");
    return failures;
}

int main(void)
{
    static const int lengths[] = { RS_DEC8_MAX_LEN, 250, 86, 85, 84, 50, 4, 0 };
    int failures = 0;

    for (size_t i = 0; i < sizeof lengths / sizeof lengths[0]; ++i)
        failures += run_length(lengths[i]);

    printf("%s\n", failures ? "RESULT: FAIL" : "RESULT: PASS");
    return failures ? 1 : 0;
}
