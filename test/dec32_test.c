#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "rs_ecc.h"

#define N_CHECK   4
#define N_SAMPLES 20000   // per category, reduced for long messages

static uint32_t rng_state = 0x2545F491u;

static uint32_t rnd(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

// Random int in [lo, hi)
static int pick(int lo, int hi)
{
    return lo + (int)(rnd() % (uint32_t)(hi - lo));
}

#define MAX_TEST_LEN (1 << 16)

static uint8_t  org[MAX_TEST_LEN], buf[MAX_TEST_LEN];
static uint8_t  org_check[N_CHECK * sizeof(uint32_t)], check[N_CHECK * sizeof(uint32_t)];
static int len, nw, n;  // bytes, data words, total words

// Number of real bytes in word p (a partial tail word is zero-padded).
static int word_bytes(int p)
{
    if (p >= nw) return 4;
    return len - 4 * p < 4 ? len - 4 * p : 4;
}

// Random nonzero error value that is representable at word p.
static uint32_t rnd_err(int p)
{
    int nb = word_bytes(p);
    uint32_t mask = nb == 4 ? 0xFFFFFFFFu : (1u << (8 * nb)) - 1;
    uint32_t v;
    do v = rnd() & mask; while (!v);
    return v;
}

// Flips word p (index into data words || check words) by v.
// Returns the number of nonzero bytes flipped.
static int inject(int p, uint32_t v)
{
    int nb = word_bytes(p), k = 0;
    uint8_t *dst = p >= nw ? &check[4 * (p - nw)] : &buf[4 * p];
    for (int b = 0; b < nb; ++b)
    {
        uint8_t x = (uint8_t)(v >> (8 * b));
        dst[b] ^= x;
        k += x != 0;
    }
    return k;
}

enum outcome { CORRECTED, DETECTED, MISCORRECTED };

static enum outcome trial(const int *pos, int k)
{
    memcpy(buf, org, (size_t)len);
    memcpy(check, org_check, sizeof check);
    int expect = 0;
    for (int i = 0; i < k; ++i) expect += inject(pos[i], rnd_err(pos[i]));

    rs_status ret = rs_ecc_dec32_decode(buf, len, check, NULL);
    if (memcmp(buf, org, (size_t)len) == 0 &&
        memcmp(check, org_check, sizeof check) == 0 && ret == expect)
        return CORRECTED;
    return ret < 0 ? DETECTED : MISCORRECTED;
}

typedef struct {
    const char *name;
    int required;  // 1: must be fully corrected, otherwise informational
    long total, corrected, detected, miscorrected;
} category_t;

static void add(category_t *c, enum outcome o)
{
    c->total++;
    if (o == CORRECTED) c->corrected++;
    else if (o == DETECTED) c->detected++;
    else c->miscorrected++;
}

enum { CAT_ZERO, CAT_SINGLE_PAYLOAD, CAT_SINGLE_PARITY, CAT_DOUBLE_PAYLOAD,
       CAT_DOUBLE_PARITY, CAT_MIXED, CAT_TRIPLE, CAT_COUNT };

// Returns the number of violated required guarantees.
static int run_length(int l)
{
    len = l;
    nw = (len + 3) / 4;
    n = nw + N_CHECK;
    for (int i = 0; i < len; ++i) org[i] = (uint8_t)rnd();
    rs_ecc_dec32_encode(org, len, org_check);

    category_t cat[CAT_COUNT] = {
        [CAT_ZERO]           = { "0 errors",              1, 0, 0, 0, 0 },
        [CAT_SINGLE_PAYLOAD] = { "1 err, payload",        1, 0, 0, 0, 0 },
        [CAT_SINGLE_PARITY]  = { "1 err, parity",         1, 0, 0, 0, 0 },
        [CAT_DOUBLE_PAYLOAD] = { "2 err, payload",        1, 0, 0, 0, 0 },
        [CAT_DOUBLE_PARITY]  = { "2 err, parity",         1, 0, 0, 0, 0 },
        [CAT_MIXED]          = { "2 err, payload+parity", 1, 0, 0, 0, 0 },
        [CAT_TRIPLE]         = { "3 err, random",         0, 0, 0, 0, 0 },
    };

    int pos[3];
    int samples = len > 2000 ? N_SAMPLES / 10 : N_SAMPLES;

    add(&cat[CAT_ZERO], trial(pos, 0));

    for (int s = 0; s < samples; ++s)
    {
        // Short messages cycle through every payload word.
        if (nw)
        {
            pos[0] = len <= 2000 ? s % nw : pick(0, nw);
            add(&cat[CAT_SINGLE_PAYLOAD], trial(pos, 1));
        }

        pos[0] = pick(nw, n);
        add(&cat[CAT_SINGLE_PARITY], trial(pos, 1));

        if (nw > 1)
        {
            pos[0] = pick(0, nw);
            do pos[1] = pick(0, nw); while (pos[1] == pos[0]);
            add(&cat[CAT_DOUBLE_PAYLOAD], trial(pos, 2));
        }

        pos[0] = pick(nw, n);
        do pos[1] = pick(nw, n); while (pos[1] == pos[0]);
        add(&cat[CAT_DOUBLE_PARITY], trial(pos, 2));

        if (nw)
        {
            pos[0] = pick(0, nw);
            pos[1] = pick(nw, n);
            add(&cat[CAT_MIXED], trial(pos, 2));
        }

        for (int i = 0; i < 3; ++i)
        {
            int dup;
            do {
                pos[i] = pick(0, n);
                dup = 0;
                for (int j = 0; j < i; ++j) dup |= pos[j] == pos[i];
            } while (dup);
        }
        add(&cat[CAT_TRIPLE], trial(pos, 3));
    }

    // Boundary pairs: last payload word with its neighbours on both sides.
    for (int s = 0; nw > 1 && s < 200; ++s)
    {
        pos[0] = nw - 1;
        pos[1] = s & 1 ? nw - 2 : nw;
        add(&cat[s & 1 ? CAT_DOUBLE_PAYLOAD : CAT_MIXED], trial(pos, 2));
    }

    int failures = 0;
    printf("len=%d (%d words)\n", len, nw);
    for (int i = 0; i < CAT_COUNT; ++i)
    {
        category_t *c = &cat[i];
        int ok = c->corrected == c->total;
        if (c->required && !ok) failures++;
        printf("  %-22s %6ld/%-6ld  detected %5ld  miscorrected %5ld  %s\n",
               c->name, c->corrected, c->total, c->detected, c->miscorrected,
               c->required ? (ok ? "PASS" : "FAIL")
                           : (ok ? "ok" : "not guaranteed"));
    }
    printf("\n");
    return failures;
}

int main(void)
{
    static const int lengths[] = {
        MAX_TEST_LEN, MAX_TEST_LEN - 1, MAX_TEST_LEN - 2, MAX_TEST_LEN - 3,
        1001, 1000, 7, 6, 5, 4, 3, 2, 1, 0
    };
    int failures = 0;

    for (size_t i = 0; i < sizeof lengths / sizeof lengths[0]; ++i)
        failures += run_length(lengths[i]);

    // Negative lengths must be rejected (RS_DEC32_MAX_LEN exceeds INT_MAX).
    memcpy(check, org_check, sizeof check);
    if (rs_ecc_dec32_decode(buf, -1, check, NULL) != RS_INVALID_INPUT)
        failures++;

    printf("%s\n", failures ? "RESULT: FAIL" : "RESULT: PASS");
    return failures ? 1 : 0;
}
