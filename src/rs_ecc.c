#include "rs_ecc.h"


#if RS_SEC16_ENABLED || RS_DEC16_ENABLED

/* Helpers for loading/storing to/from U16 */
static uint16_t ld16(const uint8_t* p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static void st16(uint8_t* p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8U);
}

#endif


#if RS_SEC32_ENABLED || RS_DEC32_ENABLED

/* Helpers for loading/storing to/from U32 */
static uint32_t ld32(const uint8_t* p)
{
    return (uint32_t)p[0]
        | ((uint32_t)p[1] << 8)
        | ((uint32_t)p[2] << 16)
        | ((uint32_t)p[3] << 24);
}

static void st32(uint8_t* p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8U);
    p[2] = (uint8_t)(v >> 16U);
    p[3] = (uint8_t)(v >> 24U);
}

#endif


#if RS_SEC8_ENABLED

/* Doubly-extended Reed-Solomon / Hamming code (257,255) over GF(2^8) */

static uint8_t sec8_lfsr(uint8_t x)
{
    return (x >> 1U) ^ (-(x & 1U) & 0x8E);
}

static void sec8_compute(const uint8_t* data, int data_len, uint8_t* out_c0, uint8_t* out_c1)
{
    uint8_t c0 = 0; // parity: m_0 ^ m_1 ^ ... ^ m_n-1
    uint8_t c1 = 0; // lfsr: f^n(m_0) ^ f^n-1(m_1) ^ ... ^ f^1(m_n-1)
    int i;
    for (i = 0; i < data_len; ++i)
    {
        c0 ^= data[i];
        c1 = sec8_lfsr(c1 ^ data[i]);
    }
    *out_c0 = c0;
    *out_c1 = c1;
}

rs_status rs_ecc_sec8_encode(const uint8_t* data, int len, uint8_t check[2])
{
    if ((len < 0) || (len > RS_SEC8_MAX_LEN)) return RS_INVALID_INPUT;
    sec8_compute(data, len, &check[0], &check[1]);
    return RS_OK;
}

rs_status rs_ecc_sec8_decode(uint8_t* data, int len, uint8_t check[2], rs_fix* fix)
{
    if ((len < 0) || (len > RS_SEC8_MAX_LEN)) return RS_INVALID_INPUT;
    uint8_t s0, s1;
    sec8_compute(data, len, &s0, &s1);
    s0 ^= check[0];
    s1 ^= check[1];
    if (s0 && s1)
    {
        // An error e at index i gives s0 = e, s1 = lfsr^(n-i)(e)
        uint8_t t = s0;
        int i;
        for (i = len - 1; i >= 0; --i)
        {
            t = sec8_lfsr(t);
            if (t == s1)
            {
                data[i] ^= s0;
                if (fix) fix->pos[0] = i;
                return RS_FIXED_1;
            }
        }
        return RS_UNCORRECTABLE;
    }
    else if (s0 || s1)
    {
        // Data errors always gives s0 != 0 and s1 != 0 (lfsr maps nonzero to nonzero), 
        // so only one nonzero syndrome means a bad check byte
        check[0] ^= s0;
        check[1] ^= s1;
        if (fix) fix->pos[0] = len + (s1 != 0);
        return RS_FIXED_1;
    }
    return RS_OK;
}

#endif


#if RS_SEC16_ENABLED

/* Doubly-extended RS / Hamming (xorshift basis) (131074,131070) over GF(2^16), polynomial 0x1100B, multiply by a^-1 as the sec16 lfsr */

static uint16_t sec16_lfsr(uint16_t x)
{
    return (x >> 1U) ^ (-(x & 1U) & 0x8805); // 0x8805 = 0x1100B >> 1
}

// XOR the nb low bytes of e into codeword bytes p.. (data || check)
static int sec16_fix_word(uint8_t* data, int len, uint8_t* check, int p, int nb, uint16_t e, rs_fix* fix)
{
    int n = 0;
    int k;
    for (k = 0; k < nb; ++k)
    {
        uint8_t v = (uint8_t)(e >> (8 * k));
        if (!v) continue;
        uint8_t* b = ((p + k) < len) ? &data[p + k] : &check[p + k - len];
        *b ^= v;
        fix->pos[n++] = p + k;
    }
    return n;
}

static void sec16_compute(const uint8_t* data, int data_len, uint16_t* out_c0, uint16_t* out_c1)
{
    // m_i: 16-bit little-endian words (odd tail zero-padded), n = (len+1)/2
    uint16_t c0 = 0; // parity: m_0 ^ m_1 ^ ... ^ m_n-1
    uint16_t c1 = 0; // lfsr: f^n(m_0) ^ f^n-1(m_1) ^ ... ^ f^1(m_n-1)
    int i;
    for (i = 0; i < (data_len & ~1); i += 2)
    {
        c0 ^= (uint16_t)data[i] | ((uint16_t)data[i+1] << 8);
        c1 = sec16_lfsr(c1 ^ ((uint16_t)data[i] | ((uint16_t)data[i+1] << 8)) );
    }
    // handle odd data_len
    if ((data_len & 1) != 0)
    {
      c0 ^= ((uint16_t)data[data_len - 1] << 0);
      c1 = sec16_lfsr(c1 ^ ((uint16_t)data[data_len - 1] << 0));
    }
    *out_c0 = c0;
    *out_c1 = c1;
}

rs_status rs_ecc_sec16_encode(const uint8_t* data, int len, uint8_t check[4])
{
    if ((len < 0) || (len > RS_SEC16_MAX_LEN)) return RS_INVALID_INPUT;
    uint16_t c0, c1;
    sec16_compute(data, len, &c0, &c1);
    st16(&check[0], c0);
    st16(&check[2], c1);
    return RS_OK;
}

rs_status rs_ecc_sec16_decode(uint8_t* data, int len, uint8_t check[4], rs_fix* fix)
{
    if ((len < 0) || (len > RS_SEC16_MAX_LEN)) return RS_INVALID_INPUT;
    uint16_t s0, s1;
    sec16_compute(data, len, &s0, &s1);
    s0 ^= ld16(&check[0]);
    s1 ^= ld16(&check[2]);

    rs_fix tmp = {0};
    int n = 0;
    if (s0 && s1)
    {
        // An error e at word i gives s0 = e, s1 = lfsr^(n-i)(e)
        uint16_t t = s0;
        int i;
        for (i = ((len + 1) / 2) - 1; i >= 0; --i)
        {
            t = sec16_lfsr(t);
            if (t != s1) continue;

            // The zero-padded high byte of an odd tail can never be in error
            int p = i * 2;
            int nb = ((p + 1) < len) ? 2 : 1;
            if ((nb == 1) && (s0 & 0xFF00)) return RS_UNCORRECTABLE;
            n = sec16_fix_word(data, len, check, p, nb, s0, &tmp);
            break;
        }
        if (i < 0) return RS_UNCORRECTABLE; // multi-word error
    }
    else if (s0 || s1)
    {
        // A data error always gives s0 != 0 and s1 != 0 (lfsr is invertible, so maps nonzero to nonzero),
        // so only one nonzero syndrome means a bad check word
        int j = (s1 != 0);
        n = sec16_fix_word(data, len, check, len + (2 * j), 2, j ? s1 : s0, &tmp);
    }
    if (n == 0) return RS_OK;
    if (fix) *fix = tmp;
    return (rs_status)n;
}

#endif


#if RS_SEC32_ENABLED

/* Doubly-extended Reed-Solomon / Hamming code
   (2^32 + 1, 2^32 - 1) over GF(2^32).
   Primitive polynomial: 0x100400007.
   The LFSR performs multiplication by a^-1. */

static uint32_t sec32_lfsr(uint32_t x)
{
    return (x >> 1U) ^ (-(x & 1U) & 0x80200003);
}

static void sec32_compute(const uint8_t* data, int data_len, uint32_t* out_c0, uint32_t* out_c1)
{
    // m_i: 32-bit little-endian words (zero-padded final symbol).
    // n = (data_len + 3) / 4.

    uint32_t c0 = 0;
    uint32_t c1 = 0;

    int i;
    for (i = 0; (i + 3) < data_len; i += 4)
    {
        uint32_t m = ld32(&data[i]);
        c0 ^= m;
        c1 = sec32_lfsr(c1 ^ m);
    }

    // Handle remaining 1-3 bytes.
    if (i < data_len)
    {
        uint32_t m = 0;
        for (int j = 0; (i + j) < data_len; ++j)
            m |= (uint32_t)data[i + j] << (8 * j);

        c0 ^= m;
        c1 = sec32_lfsr(c1 ^ m);
    }

    *out_c0 = c0;
    *out_c1 = c1;
}

rs_status rs_ecc_sec32_encode(const uint8_t* data, int len, uint8_t check[8])
{
    if ((len < 0) || (len > RS_SEC32_MAX_LEN))
        return RS_INVALID_INPUT;

    uint32_t c0, c1;
    sec32_compute(data, len, &c0, &c1);

    st32(&check[0], c0);
    st32(&check[4], c1);

    return RS_OK;
}

rs_status rs_ecc_sec32_decode(uint8_t* data, int len, uint8_t check[8], rs_fix* fix)
{
    if ((len < 0) || (len > RS_SEC32_MAX_LEN))
        return RS_INVALID_INPUT;

    uint32_t s0, s1;
    sec32_compute(data, len, &s0, &s1);

    s0 ^= ld32(&check[0]);
    s1 ^= ld32(&check[4]);

    rs_fix tmp = {0};
    int n = 0;

    if (s0 && s1)
    {
        // An error e at word i gives:
        // s0 = e, s1 = lfsr^(nw-i)(e).

        uint32_t t = s0;
        int nw = (len + 3) / 4;
        int i;
        for (i = nw - 1; i >= 0; --i)
        {
            t = sec32_lfsr(t);
            if (t != s1) continue;

            int p = i * 4;
            int nb = len - p;
            if (nb > 4) nb = 4;

            // The zero-padded bytes cannot be erroneous.
            if (nb < 4 && (s0 >> (8 * nb)))
                return RS_UNCORRECTABLE;

            int j;
            for (j = 0; j < nb; ++j)
            {
                uint8_t v = (uint8_t)(s0 >> (8 * j));
                if (!v) continue;

                data[p + j] ^= v;
                tmp.pos[n++] = p + j;
            }

            break;
        }

        if (i < 0)
            return RS_UNCORRECTABLE;
    }
    else if (s0 || s1)
    {
        // A data error always produces two nonzero syndromes
        // So a single nonzero syndrome indicates a bad check symbol

        int j = (s1 != 0);
        uint32_t e = j ? s1 : s0;

        int k;
        for (k = 0; k < 4; ++k)
        {
            uint8_t v = (uint8_t)(e >> (8 * k));
            if (!v) continue;

            check[(4 * j) + k] ^= v;
            tmp.pos[n++] = len + (4 * j) + k;
        }
    }

    if (n == 0)
        return RS_OK;

    if (fix) *fix = tmp;
    return (rs_status)n;
}

#endif


#if RS_DEC8_ENABLED

/* Reed-Solomon (255,251) over GF(2^8), polynomial 0x11D, roots 1, a, a^2, a^3 */

/* Codeword is data[0..len-1] followed by check[0..3], n = len + 4.
   Position q has locator X_q = a^(n-1-q), so S[b] = sum of byte_q * X_q^b. */

static uint8_t gf8_mul_a(uint8_t x)
{
    return (x << 1U) ^ (-(x >> 7U) & 0x1D);
}

static uint8_t gf8_mul(uint8_t a, uint8_t b)
{
    uint8_t p = 0;
    while (b != 0)
    {
        p ^= -(b & 1U) & a;
        b >>= 1U;
        a = gf8_mul_a(a);
    }
    return p;
}

#if !RS_GF_INV_FERMAT
// a / b for b != 0: scale both by alpha until b == 1
static uint8_t gf8_div(uint8_t a, uint8_t b)
{
    while (b != 1) 
    {
        a = gf8_mul_a(a);
        b = gf8_mul_a(b);
    }
    return a;
}
#else
// a / b for b != 0: a * b^(2^8-2), where b^(2^8-2) = b^2 * b^4 * ... * b^(2^7)
static uint8_t gf8_div(uint8_t a, uint8_t b)
{
    int k;
    for (k = 1; k < 8; ++k)
    {
        b = gf8_mul(b, b);
        a = gf8_mul(a, b);
    }
    return a;
}
#endif

static void dec8_compute(const uint8_t* data, int len, uint8_t check[4])
{
    // g(x) = (x + 1)(x + a)(x + a^2)(x + a^3) = x^4 + 15x^3 + 54x^2 + 120x + 64
    // 15 = 1+a+a^2+a^3, 54 = a+a^2+a^4+a^5, 120 = a^3+a^4+a^5+a^6, 64 = a^6
    uint8_t c0 = 0, c1 = 0, c2 = 0, c3 = 0;
    int i;
    for (i = 0; i < len; ++i)
    {
        uint8_t f  = data[i] ^ c0;
        uint8_t f1 = gf8_mul_a(f),  f2 = gf8_mul_a(f1), f3 = gf8_mul_a(f2);
        uint8_t f4 = gf8_mul_a(f3), f5 = gf8_mul_a(f4), f6 = gf8_mul_a(f5);
        c0 = c1 ^ f  ^ f1 ^ f2 ^ f3;
        c1 = c2 ^ f1 ^ f2 ^ f4 ^ f5;
        c2 = c3 ^ f3 ^ f4 ^ f5 ^ f6;
        c3 = f6;
    }
    check[0] = c0;
    check[1] = c1;
    check[2] = c2;
    check[3] = c3;
}

rs_status rs_ecc_dec8_encode(const uint8_t* data, int len, uint8_t check[4])
{
    if ((len < 0) || (len > RS_DEC8_MAX_LEN)) return RS_INVALID_INPUT;
    dec8_compute(data, len, check);
    return RS_OK;
}

rs_status rs_ecc_dec8_decode(uint8_t* data, int len, uint8_t check[4], rs_fix* fix)
{
    if ((len < 0) || (len > RS_DEC8_MAX_LEN)) return RS_INVALID_INPUT;

    // Syndromes of the codeword equal those of its remainder mod g(x)
    int n = len + 4;
    uint8_t r[4], S[4] = { 0 };
    dec8_compute(data, len, r);
#if 0
    for (int q = 0; q < 4; ++q)
    {
        for (int b = 0; b < 4; ++b)
        {
            for (int k = 0; k < b; ++k) S[b] = gf8_mul_a(S[b]);
            S[b] ^= r[q] ^ check[q];
        }
    }
#else
    for (int q = 0; q < 4; ++q)
    {
        uint8_t v = r[q] ^ check[q];

        S[0] ^= v;
        S[1] = gf8_mul_a(S[1]) ^ v;
        S[2] = gf8_mul_a(gf8_mul_a(S[2])) ^ v;
        S[3] = gf8_mul_a(gf8_mul_a(gf8_mul_a(S[3]))) ^ v;
    }
#endif
    if (!(S[0] | S[1] | S[2] | S[3])) return RS_OK;

    // Two errors: locators are the roots of x^2 + s1*x + s2, where S2 = s1*S1 + s2*S0 and S3 = s1*S2 + s2*S1
    // Solving by Cramer's rule with determinant A gives A*x^2 + B*x + C. A == 0 iff at most one error
    uint8_t A = gf8_mul(S[1], S[1]) ^ gf8_mul(S[0], S[2]);
    uint8_t B = gf8_mul(S[1], S[2]) ^ gf8_mul(S[0], S[3]);
    uint8_t C = gf8_mul(S[1], S[3]) ^ gf8_mul(S[2], S[2]);
    if (A == 0)
    {
        // Single error: A, B, C all vanish, locator is S0*x + S1
        if ((B != 0) || (C != 0) || (S[0] == 0)) return RS_UNCORRECTABLE;
        B = S[0];
        C = S[1];
    }

    // Chien search: x = a^i at position n-1-i, terms stepped by a^2 and a
    // A locator of degree 'want' has at most 'want' roots -> stop once found
    int want = A ? 2 : 1, roots = 0;
    int at[2];
    uint8_t X[2], x = 1, Ax = A, Bx = B;
    int q;
    for (q = n - 1; (q >= 0) && (roots < want); --q)
    {
        if ((Ax ^ Bx ^ C) == 0)
        {
            at[roots] = q;
            X[roots++] = x;
        }
        x = gf8_mul_a(x);
        Ax = gf8_mul_a(gf8_mul_a(Ax));
        Bx = gf8_mul_a(Bx);
    }
    if (roots != want) return RS_UNCORRECTABLE;

    // e0 + e1 = S0, e0*X0 + e1*X1 = S1
    uint8_t e = want == 1 ? S[0]
              : gf8_div(S[1] ^ gf8_mul(S[0], X[1]), X[0] ^ X[1]);
    rs_fix tmp = {0};
    int i;
    for (i = 0; i < want; ++i)
    {
        uint8_t v = (i == 0) ? e : e ^ S[0];
        uint8_t* byte = (at[i] < len) ? &data[at[i]] : &check[at[i] - len];
        *byte ^= v;
        tmp.pos[i] = at[i];
    }
    if (fix) *fix = tmp;
    return (rs_status)want;
}

#endif


#if RS_DEC16_ENABLED

/* Reed-Solomon (131070,131062) over GF(2^16), polynomial 0x1100B, roots 1, a, a^2, a^3 */

static uint16_t gf16_mul_a(uint16_t x)
{
    return (x << 1U) ^ (-(x >> 15U) & 0x100B);
}

static uint16_t gf16_mul(uint16_t a, uint16_t b)
{
    uint16_t p = 0;
    for (; b; b >>= 1U, a = gf16_mul_a(a))
        p ^= -(b & 1U) & a;
    return p;
}

#if !RS_GF_INV_FERMAT
// a / b for b != 0: scale both by alpha until b == 1
static uint16_t gf16_div(uint16_t a, uint16_t b)
{
    for (; b != 1; b = gf16_mul_a(b))
        a = gf16_mul_a(a);
    return a;
}
#else
// a / b for b != 0: a * b^(2^16-2), where b^(2^16-2) = b^2 * b^4 * ... * b^(2^15)
static uint16_t gf16_div(uint16_t a, uint16_t b)
{
    int k;
    for (k = 1; k < 16; ++k)
    {
        b = gf16_mul(b, b);
        a = gf16_mul(a, b);
    }
    return a;
}
#endif

// Word i of data, little-endian, odd tail zero-padded
static uint16_t gf16_word(const uint8_t* data, int len, int i)
{
    return data[2 * i] | ((2 * i) + 1 < len ? data[(2 * i) + 1] << 8 : 0);
}

static void dec16_compute(const uint8_t* data, int len, uint16_t check[4])
{
    // g(x) = (x + 1)(x + a)(x + a^2)(x + a^3) = x^4 + 15x^3 + 54x^2 + 120x + 64
    // 15 = 1+a+a^2+a^3, 54 = a+a^2+a^4+a^5, 120 = a^3+a^4+a^5+a^6, 64 = a^6
    uint16_t c0 = 0, c1 = 0, c2 = 0, c3 = 0;
    int i;
    for (i = 0; i < (len + 1) / 2; ++i)
    {
        uint16_t f  = gf16_word(data, len, i) ^ c0;
        uint16_t f1 = gf16_mul_a(f),  f2 = gf16_mul_a(f1), f3 = gf16_mul_a(f2);
        uint16_t f4 = gf16_mul_a(f3), f5 = gf16_mul_a(f4), f6 = gf16_mul_a(f5);
        c0 = c1 ^ f  ^ f1 ^ f2 ^ f3;
        c1 = c2 ^ f1 ^ f2 ^ f4 ^ f5;
        c2 = c3 ^ f3 ^ f4 ^ f5 ^ f6;
        c3 = f6;
    }
    check[0] = c0;
    check[1] = c1;
    check[2] = c2;
    check[3] = c3;
}

// XOR the nb low bytes of e into codeword bytes p .. (data || check)
static void dec16_fix_word(uint8_t* data, int len, uint8_t* check, int p, int nb, uint16_t e, rs_fix* fix, int* k)
{
    int b;
    for (b = 0; b < nb; ++b)
    {
        uint8_t v = (uint8_t)(e >> (8 * b));
        if (!v) continue;
        uint8_t* dst = (p + b < len) ? &data[p + b] : &check[p + b - len];
        *dst ^= v;
        fix->pos[(*k)++] = p + b;
    }
}

rs_status rs_ecc_dec16_encode(const uint8_t* data, int len, uint8_t check[8])
{
    if ((len < 0) || (len > RS_DEC16_MAX_LEN)) return RS_INVALID_INPUT;
    uint16_t c[4];
    dec16_compute(data, len, c);
    int j;
    for (j = 0; j < 4; ++j)
        st16(&check[2 * j], c[j]);
    return RS_OK;
}

rs_status rs_ecc_dec16_decode(uint8_t* data, int len, uint8_t check[8], rs_fix* fix)
{
    if ((len < 0) || (len > RS_DEC16_MAX_LEN)) return RS_INVALID_INPUT;

    // Syndromes of the codeword equal those of its remainder mod g(x)
    int nw = (len + 1) / 2, n = nw + 4;
    uint16_t c[4], r[4], S[4] = { 0 };
    int j;
    for (j = 0; j < 4; ++j) c[j] = ld16(&check[2 * j]);
    dec16_compute(data, len, r);
    int q;
    for (q = 0; q < 4; ++q)
    {
        int b;
        for (b = 0; b < 4; ++b)
        {
            int k;
            for (k = 0; k < b; ++k)
            {
                S[b] = gf16_mul_a(S[b]);
            }
            S[b] ^= r[q] ^ c[q];
        }
    }
    if ((S[0] | S[1] | S[2] | S[3]) == 0) return RS_OK;

    // Error locators are the roots of A*x^2 + B*x + C
    uint16_t A = gf16_mul(S[1], S[1]) ^ gf16_mul(S[0], S[2]);
    uint16_t B = gf16_mul(S[1], S[2]) ^ gf16_mul(S[0], S[3]);
    uint16_t C = gf16_mul(S[1], S[3]) ^ gf16_mul(S[2], S[2]);
    if (A == 0)
    {
        // Single error: A, B, C all vanish, locator is S0*x + S1
        if ((B != 0) || (C != 0) || (S[0] == 0)) return RS_UNCORRECTABLE;
        B = S[0];
        C = S[1];
    }

    // Chien search: x = a^i at position n-1-i, terms stepped by a^2 and a
    // A locator of degree 'want' has at most 'want' roots -> stop once found
    int want = (A != 0) ? 2 : 1, roots = 0, at[2];
    uint16_t X[2], x = 1, Ax = A, Bx = B;
    for (q = n - 1; (q >= 0) && (roots < want); --q)
    {
        if ((Ax ^ Bx ^ C) == 0)
        {
            at[roots] = q;
            X[roots++] = x;
        }
        x = gf16_mul_a(x);
        Ax = gf16_mul_a(gf16_mul_a(Ax));
        Bx = gf16_mul_a(Bx);
    }
    if (roots != want) return RS_UNCORRECTABLE;

    // e0 + e1 = S0, e0*X0 + e1*X1 = S1
    uint16_t e[2];
    e[0] = (want == 1) ? S[0]
         : gf16_div(S[1] ^ gf16_mul(S[0], X[1]), X[0] ^ X[1]);
    e[1] = e[0] ^ S[0];

    // The zero-padded high byte of an odd tail can never be in error
    int i;
    for (i = 0; i < want; ++i)
        if ((len & 1) && (at[i] == nw - 1) && ((e[i] >> 8U) != 0))
            return RS_UNCORRECTABLE;

    rs_fix tmp = {0};
    int k = 0;
    for (i = 0; i < want; ++i)
    {
        int q = at[i];
        if (q >= nw)
        {
            dec16_fix_word(data, len, check, len + (2 * (q - nw)), 2, e[i], &tmp, &k);
            continue;
        }
        int p = 2 * q;
        dec16_fix_word(data, len, check, p, ((p + 1) < len) ? 2 : 1, e[i], &tmp, &k);
    }
    if (fix) *fix = tmp;
    return (rs_status)k;
}

#endif


#if RS_DEC32_ENABLED

/* Reed-Solomon (2^32-1,2^32-5) over GF(2^32), polynomial 0x100400007, roots 1, a, a^2, a^3 */

static uint32_t gf32_mul_a(uint32_t x)
{
    return (x << 1U) ^ (-(x >> 31U) & 0x00400007);
}

static uint32_t gf32_mul(uint32_t a, uint32_t b)
{
    uint32_t p = 0;
    while (b != 0)
    {
        p ^= -(b & 1U) & a;
        b >>= 1U;
        a = gf32_mul_a(a);
    }
    return p;
}

// a / b for b != 0: a * b^(2^32-2), where b^(2^32-2) = b^2 * b^4 * ... * b^(2^31)
static uint32_t gf32_div(uint32_t a, uint32_t b)
{
    int k;
    for (k = 1; k < 32; ++k)
    {
        b = gf32_mul(b, b);
        a = gf32_mul(a, b);
    }
    return a;
}

// Word i of data, little-endian, tail zero-padded
static uint32_t gf32_word(const uint8_t* data, int len, int i)
{
    int p = 4 * i;
    if ((p + 3) < len) return ld32(&data[p]);
    uint32_t w = 0;
    int j;
    for (j = 0; (p + j) < len; ++j)
        w |= (uint32_t)data[p + j] << (8 * j);
    return w;
}

static void dec32_compute(const uint8_t* data, int len, uint32_t check[4])
{
    // g(x) = (x + 1)(x + a)(x + a^2)(x + a^3), see dec8_compute
    uint32_t c0 = 0, c1 = 0, c2 = 0, c3 = 0;
    int i;
    for (i = 0; i < (len + 3) / 4; ++i)
    {
        uint32_t f  = gf32_word(data, len, i) ^ c0;
        uint32_t f1 = gf32_mul_a(f),  f2 = gf32_mul_a(f1), f3 = gf32_mul_a(f2);
        uint32_t f4 = gf32_mul_a(f3), f5 = gf32_mul_a(f4), f6 = gf32_mul_a(f5);
        c0 = c1 ^ f ^ f1 ^ f2 ^ f3;
        c1 = c2 ^ f1 ^ f2 ^ f4 ^ f5;
        c2 = c3 ^ f3 ^ f4 ^ f5 ^ f6;
        c3 = f6;
    }
    check[0] = c0;
    check[1] = c1;
    check[2] = c2;
    check[3] = c3;
}

// XOR the nb low bytes of e into codeword bytes p.. (data || check)
static void dec32_fix_word(uint8_t* data, int len, uint8_t* check, int p, int nb, uint32_t e, rs_fix* fix, int *k)
{
    int b;
    for (b = 0; b < nb; ++b)
    {
        uint8_t v = (uint8_t)(e >> (8 * b));
        if (!v) continue;
        uint8_t* dst = ((p + b) < len) ? &data[p + b] : &check[p + b - len];
        *dst ^= v;
        fix->pos[(*k)++] = p + b;
    }
}

rs_status rs_ecc_dec32_encode(const uint8_t* data, int len, uint8_t check[16])
{
    if ((len < 0) || (len > RS_DEC32_MAX_LEN)) return RS_INVALID_INPUT;
    uint32_t c[4];
    dec32_compute(data, len, c);
    int j;
    for (j = 0; j < 4; ++j)
        st32(&check[4 * j], c[j]);
    return RS_OK;
}

rs_status rs_ecc_dec32_decode(uint8_t* data, int len, uint8_t check[16], rs_fix* fix)
{
    if ((len < 0) || (len > RS_DEC32_MAX_LEN)) return RS_INVALID_INPUT;

    // Syndromes of the codeword equal those of its remainder mod g(x)
    int nw = (len + 3) / 4, n = nw + 4;
    uint32_t c[4], r[4], S[4] = { 0 };
    int j;
    for (j = 0; j < 4; ++j)
        c[j] = ld32(&check[4 * j]);
    dec32_compute(data, len, r);
    int q;
    for (q = 0; q < 4; ++q)
    {
        int b;
        for (b = 0; b < 4; ++b)
        {
            int k;
            for (k = 0; k < b; ++k)
                S[b] = gf32_mul_a(S[b]);
            S[b] ^= r[q] ^ c[q];
        }
    }
    if ((S[0] | S[1] | S[2] | S[3]) == 0) return RS_OK;

    // Error locators are the roots of A*x^2 + B*x + C
    uint32_t A = gf32_mul(S[1], S[1]) ^ gf32_mul(S[0], S[2]);
    uint32_t B = gf32_mul(S[1], S[2]) ^ gf32_mul(S[0], S[3]);
    uint32_t C = gf32_mul(S[1], S[3]) ^ gf32_mul(S[2], S[2]);
    if (A == 0)
    {
        // Single error: A, B, C all vanish, locator is S0*x + S1
        if ((B != 0) || (C != 0) || (S[0] == 0)) return RS_UNCORRECTABLE;
        B = S[0];
        C = S[1];
    }

    // Chien search: x = a^i at position n-1-i, terms stepped by a^2 and a
    // A locator of degree 'want' has at most 'want' roots -> stop once found
    int want = A ? 2 : 1, roots = 0, at[2];
    uint32_t X[2], x = 1, Ax = A, Bx = B;
    for (q = n - 1; (q >= 0) && (roots < want); --q)
    {
        if ((Ax ^ Bx ^ C) == 0)
        {
            at[roots] = q;
            X[roots++] = x;
        }
        x = gf32_mul_a(x);
        Ax = gf32_mul_a(gf32_mul_a(Ax));
        Bx = gf32_mul_a(Bx);
    }
    if (roots != want) return RS_UNCORRECTABLE;

    // e0 + e1 = S0, e0*X0 + e1*X1 = S1
    uint32_t e[2];
    e[0] = (want == 1) ? S[0]
         : gf32_div(S[1] ^ gf32_mul(S[0], X[1]), X[0] ^ X[1]);
    e[1] = e[0] ^ S[0];

    // The zero-padded high bytes of a partial tail word can never be in error
    int tail = len & 3;
    int i;
    for (i = 0; i < want; ++i)
        if ((tail != 0) && (at[i] == (nw - 1)) && ((e[i] >> (8 * tail)) != 0))
            return RS_UNCORRECTABLE;

    rs_fix tmp = {0};
    int k = 0;
    for (i = 0; i < want; ++i)
    {
        q = at[i];
        if (q >= nw)
        {
            dec32_fix_word(data, len, check, len + (4 * (q - nw)), 4, e[i], &tmp, &k);
            continue;
        }
        int p = 4 * q;
        dec32_fix_word(data, len, check, p, ((len - p) < 4) ? len - p : 4, e[i], &tmp, &k);
    }
    if (fix) *fix = tmp;
    return (rs_status)k;
}

#endif

