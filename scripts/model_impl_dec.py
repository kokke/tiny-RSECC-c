# Python model of the double-error-correcting code (ca_ecc_dec2.c).
#
# Reed-Solomon code over GF(2^m) with 4 check symbols, roots 1, a, a^2, a^3.
# Data and check symbols form one codeword of at most 2^m - 1 symbols.
# Corrects any 2 symbol errors anywhere in data or check.

import random


class Field:
    def __init__(self, bits, poly):
        self.bits = bits
        self.poly = poly
        self.max_len = (1 << bits) - 1 - 4  # max data symbols
        # g(x) = (x + 1)(x + a)(x + a^2)(x + a^3), highest coefficient dropped
        g, r = [1], 1
        for _ in range(4):
            g = [(g[i] if i < len(g) else 0) ^ (self.mul(g[i - 1], r) if i else 0)
                 for i in range(len(g) + 1)]
            r = self.mul_a(r)
        self.g = g[1:]

    def mul_a(self, x):
        x <<= 1
        return x ^ self.poly if x >> self.bits else x

    def mul(self, a, b):
        p = 0
        while b:
            if b & 1:
                p ^= a
            a = self.mul_a(a)
            b >>= 1
        return p

    def div(self, a, b):
        # C steps both by alpha until b == 1, too slow for 32 bit in Python.
        # Here: b^-1 = b^(2^m - 2).
        e, r = (1 << self.bits) - 2, 1
        while e:
            if e & 1:
                r = self.mul(r, b)
            b = self.mul(b, b)
            e >>= 1
        return self.mul(a, r)



GF8  = Field(8,  0x11D)               # x^8 + x^4 + x^3 + x^2 + 1
GF16 = Field(16, 0x1100B)             # x^16 + x^12 + x^3 + x + 1
GF32 = Field(32, 0x100400007)         # x^32 + x^22 + x^2 + x + 1
GF64 = Field(64, 0x1B000000000000001) # x^63 + x^61 + x^60 + 1




def encode(F, data):
    check = [0, 0, 0, 0]
    for d in data:
        f = d ^ check[0]
        check = [check[j + 1] ^ F.mul(f, F.g[j]) for j in range(3)] + [F.mul(f, F.g[3])]
    return check


# Returns (ret, data, check) with corrected copies. ret is 0 (no error),
# 1 or 2 (symbols corrected) or -2 (uncorrectable, inputs returned as-is).
def decode(F, data, check):
    if len(data) > F.max_len:
        return -2, data, check

    word = list(data) + list(check)
    n = len(word)
    S = [0, 0, 0, 0]
    for d in word:
        for b in range(4):
            for _ in range(b):
                S[b] = F.mul_a(S[b])
            S[b] ^= d
    if not any(S):
        return 0, data, check

    # Error locators are the roots of A*x^2 + B*x + C.
    A = F.mul(S[1], S[1]) ^ F.mul(S[0], S[2])
    B = F.mul(S[1], S[2]) ^ F.mul(S[0], S[3])
    C = F.mul(S[1], S[3]) ^ F.mul(S[2], S[2])
    if not A:
        # Single error: A, B, C all vanish, locator is S0*x + S1.
        if B or C or not S[0]:
            return -2, data, check
        B, C = S[0], S[1]

    # Chien search: x = a^i at position n-1-i, terms stepped by a^2 and a.
    want = 2 if A else 1
    roots = []
    x, Ax, Bx = 1, A, B
    for q in range(n - 1, -1, -1):
        if Ax ^ Bx ^ C == 0:
            roots.append((q, x))
        x = F.mul_a(x)
        Ax = F.mul_a(F.mul_a(Ax))
        Bx = F.mul_a(Bx)
    if len(roots) != want:
        return -2, data, check

    # e0 + e1 = S0, e0*X0 + e1*X1 = S1
    if want == 1:
        errs = [S[0]]
    else:
        (_, X0), (_, X1) = roots
        e0 = F.div(S[1] ^ F.mul(S[0], X1), X0 ^ X1)
        errs = [e0, e0 ^ S[0]]

    for (q, _), e in zip(roots, errs):
        word[q] ^= e
    return want, word[:len(data)], word[len(data):]



def corrupt(F, data, check, k):
    word = list(data) + list(check)
    for q in random.sample(range(len(word)), k):
        word[q] ^= random.randrange(1, 1 << F.bits)
    return word[:len(data)], word[len(data):]


def test(F, data=None, k=None):
    if data is None:
        data = [random.getrandbits(F.bits) for _ in range(random.randint(0, 64))]
    if k is None:
        k = random.randint(0, 2)
    check = encode(F, data)
    d, c = corrupt(F, data, check, k)
    r, d, c = decode(F, d, c)
    assert r == k, "expected %d corrections, got %d" % (k, r)
    assert d == list(data) and c == check, "miscorrected"



if __name__ == "__main__":
    import array
    from tqdm import tqdm as progress

    msg = bytes("hej mor!", "utf-8")
    test(GF8, list(msg), 2)
    test(GF16, array.array("H", msg).tolist(), 2)
    test(GF32, array.array("I", msg).tolist(), 2)
    test(GF64, array.array("Q", msg).tolist(), 2)

    # Max-length message, errors at both ends of the codeword.
    data = [random.getrandbits(8) for _ in range(GF8.max_len)]
    check = encode(GF8, data)
    r, d, c = decode(GF8, [data[0] ^ 1] + data[1:], check[:3] + [check[3] ^ 1])
    assert r == 2 and d == data and c == check

    for i in progress(range(100000)):
        for F in (GF8, GF16, GF32, GF64):
            test(F)
    print("OK")
