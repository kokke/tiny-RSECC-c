# Decoder statistics beyond the correction radius

Quantitative comparison between this implementation and its theoretical performance.

## Method

All six codes are [MDS](https://en.wikipedia.org/wiki/Singleton_bound#MDS_codes) codes `[n, n-r, r+1]` over GF(q), with `n` = payload symbols + `r` check symbols.

Shortening (payload below max length) keeps a code MDS, so `n` is the only length parameter. The decoders are bounded-distance decoders with radius `t = r/2`.

Error model: `w` errors at distinct, uniformly random symbol positions (data and check), each XORed with a uniformly random nonzero symbol value. Payload lengths are multiples of the symbol size so every symbol is a full field element.

Outcomes:

- **miscorrected**: decoder returns `RS_FIXED_n`, but the result is a different codeword than the one sent
- **detected**: decoder returns `RS_UNCORRECTABLE`
- **undetected**: the error pattern is itself a codeword, decoder returns `RS_OK` with wrong data

For `w <= t` the test asserts that every sample is corrected.

Theory: the weight distribution of an MDS code is known in closed form (MacWilliams & Sloane, *The Theory of Error-Correcting Codes*, ch. 11, Thm 6):

    A_l = C(n,l) * sum_{j=0}^{l-d} (-1)^j C(l,j) (q^(l-d+1-j) - 1)

By linearity the sent codeword can be taken as 0, so the received word equals the error pattern `e`. `P(undetected) = A_w / (C(n,w)(q-1)^w)`, and `P(miscorrected)` counts weight-`w` vectors within distance `1..t` of a nonzero codeword. Decoding spheres are disjoint, so this is `sum_l A_l * N(l,w,s)` over `s = 1..t`, where `N(l,w,s)` is the number of weight-`w` vectors at distance `s` from a fixed weight-`l` vector. All values are computed exactly with rational arithmetic. For large `w` the miscorrection rate approaches `V_t / q^r` (decoding-sphere volume / number of syndromes), cf. [McEliece & Swanson, *On the decoder error probability for Reed-Solomon codes*, IEEE Trans. IT-32, 1986](https://ieeexplore.ieee.org/document/1057212).

Notable: a full-length SEC code `[q+1, q-1, 3]` is *perfect* (`1 + (q+1)(q-1) = q^2`): every received word is within distance 1 of a codeword, so at maximum payload, 2 or more errors are always miscorrected (or undetected), never detected. Only shortening gives SEC its detection ability.

Rule of thumb for `w > t` errors (`n` in symbols): SEC miscorrects with probability `~ (1 + n(q-1)) / q^2 ~ n/q`, DEC with `~ (1 + n(q-1) + C(n,2)(q-1)^2) / q^4 ~ n^2 / (2 q^2)`. Undetected errors occur with probability `~ 1/q^r`. Everything else is detected.

## Results

<!-- BEGIN GENERATED RESULTS (make stats) -->
8 parallel job(s), seeds 1797936888..1797936895.

`z` is the largest of the three per-outcome deviations `(observed - expected) / sigma` (binomial). Rows with `|z| >= 5.0` are flagged with **!**. For expected counts well below 1 the normal approximation is crude, but an implementation bug typically shows up as a deviation of many sigma.

### SEC8: GF(2^8), r = 2 check symbols, t = 1

| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 4 | 6 | 2 | 10000000 | 0.0157 | 0.0157 | 0.9843 | 0.9843 | 0 | 0 | -0.10 |
| 4 | 6 | 3 | 10000000 | 0.0234 | 0.0234 | 0.9766 | 0.9766 | 1.41e-05 | 1.54e-05 | -1.03 |
| 4 | 6 | 4 | 10000000 | 0.0233 | 0.0233 | 0.9766 | 0.9766 | 1.43e-05 | 1.53e-05 | -0.78 |
| 4 | 6 | 5 | 10000000 | 0.0234 | 0.0233 | 0.9766 | 0.9766 | 1.50e-05 | 1.53e-05 | +1.33 |
| 16 | 18 | 2 | 10000000 | 0.0628 | 0.0627 | 0.9372 | 0.9373 | 0 | 0 | +0.67 |
| 16 | 18 | 3 | 10000000 | 0.0701 | 0.0701 | 0.9299 | 0.9299 | 1.71e-05 | 1.54e-05 | +1.39 |
| 16 | 18 | 4 | 10000000 | 0.0701 | 0.0700 | 0.9299 | 0.9299 | 1.65e-05 | 1.53e-05 | +1.01 |
| 16 | 18 | 5 | 10000000 | 0.0700 | 0.0700 | 0.9300 | 0.9299 | 1.78e-05 | 1.53e-05 | +2.06 |
| 64 | 66 | 2 | 10000000 | 0.2509 | 0.2510 | 0.7491 | 0.7490 | 0 | 0 | -0.76 |
| 64 | 66 | 3 | 10000000 | 0.2569 | 0.2568 | 0.7431 | 0.7431 | 1.47e-05 | 1.54e-05 | +0.57 |
| 64 | 66 | 4 | 10000000 | 0.2569 | 0.2568 | 0.7431 | 0.7432 | 1.39e-05 | 1.53e-05 | -1.10 |
| 64 | 66 | 5 | 10000000 | 0.2566 | 0.2568 | 0.7434 | 0.7432 | 1.63e-05 | 1.53e-05 | -1.58 |
| 255 | 257 | 2 | 10000000 | 1.0000 | 1.0000 | 0 | 0 | 0 | 0 | +0.00 |
| 255 | 257 | 3 | 10000000 | 1.0000 | 1.0000 | 0 | 0 | 1.63e-05 | 1.54e-05 | -0.74 |
| 255 | 257 | 4 | 10000000 | 1.0000 | 1.0000 | 0 | 0 | 1.31e-05 | 1.53e-05 | +1.75 |
| 255 | 257 | 5 | 10000000 | 1.0000 | 1.0000 | 0 | 0 | 1.49e-05 | 1.53e-05 | +0.29 |

### SEC16: GF(2^16), r = 2 check symbols, t = 1

| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 16 | 10 | 2 | 10000000 | 1.23e-04 | 1.22e-04 | 0.9999 | 0.9999 | 0 | 0 | +0.21 |
| 16 | 10 | 3 | 10000000 | 1.48e-04 | 1.53e-04 | 0.9999 | 0.9998 | 0 | 2.33e-10 | +1.28 |
| 16 | 10 | 4 | 10000000 | 1.50e-04 | 1.53e-04 | 0.9998 | 0.9998 | 0 | 2.33e-10 | +0.59 |
| 16 | 10 | 5 | 10000000 | 1.54e-04 | 1.53e-04 | 0.9998 | 0.9998 | 0 | 2.33e-10 | +0.29 |
| 1024 | 514 | 2 | 10000000 | 0.0078 | 0.0078 | 0.9922 | 0.9922 | 0 | 0 | -0.74 |
| 1024 | 514 | 3 | 10000000 | 0.0079 | 0.0078 | 0.9921 | 0.9922 | 0 | 2.33e-10 | +1.53 |
| 1024 | 514 | 4 | 10000000 | 0.0079 | 0.0078 | 0.9921 | 0.9922 | 0 | 2.33e-10 | +0.79 |
| 1024 | 514 | 5 | 10000000 | 0.0079 | 0.0078 | 0.9921 | 0.9922 | 0 | 2.33e-10 | +1.01 |
| 16384 | 8194 | 2 | 6102024 | 0.1250 | 0.1250 | 0.8750 | 0.8750 | 0 | 0 | -0.02 |
| 16384 | 8194 | 3 | 6102024 | 0.1249 | 0.1250 | 0.8751 | 0.8750 | 0 | 2.33e-10 | +0.96 |
| 16384 | 8194 | 4 | 6102024 | 0.1253 | 0.1250 | 0.8747 | 0.8750 | 0 | 2.33e-10 | +2.14 |
| 16384 | 8194 | 5 | 6102024 | 0.1251 | 0.1250 | 0.8749 | 0.8750 | 0 | 2.33e-10 | +0.45 |
| 131070 | 65537 | 2 | 762920 | 1.0000 | 1.0000 | 0 | 0 | 0 | 0 | +0.00 |
| 131070 | 65537 | 3 | 762920 | 1.0000 | 1.0000 | 0 | 0 | 0 | 2.33e-10 | +0.01 |
| 131070 | 65537 | 4 | 762920 | 1.0000 | 1.0000 | 0 | 0 | 0 | 2.33e-10 | +0.01 |
| 131070 | 65537 | 5 | 762920 | 1.0000 | 1.0000 | 0 | 0 | 0 | 2.33e-10 | +0.01 |

### SEC32: GF(2^32), r = 2 check symbols, t = 1

| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 16 | 6 | 2 | 10000000 | 0 | 9.31e-10 | 1.0000 | 1.0000 | 0 | 0 | -0.10 |
| 16 | 6 | 3 | 10000000 | 0 | 1.40e-09 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.12 |
| 16 | 6 | 4 | 10000000 | 0 | 1.40e-09 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.12 |
| 16 | 6 | 5 | 10000000 | 0 | 1.40e-09 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.12 |
| 1024 | 258 | 2 | 10000000 | 1.00e-07 | 5.96e-08 | 1.0000 | 1.0000 | 0 | 0 | +0.52 |
| 1024 | 258 | 3 | 10000000 | 0 | 6.01e-08 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.78 |
| 1024 | 258 | 4 | 10000000 | 2.00e-07 | 6.01e-08 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +1.81 |
| 1024 | 258 | 5 | 10000000 | 0 | 6.01e-08 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.78 |
| 65536 | 16386 | 2 | 1525688 | 5.24e-06 | 3.81e-06 | 1.0000 | 1.0000 | 0 | 0 | +0.90 |
| 65536 | 16386 | 3 | 1525688 | 4.59e-06 | 3.82e-06 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.49 |
| 65536 | 16386 | 4 | 1525688 | 5.24e-06 | 3.82e-06 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.90 |
| 65536 | 16386 | 5 | 1525688 | 2.62e-06 | 3.82e-06 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.75 |

### DEC8: GF(2^8), r = 4 check symbols, t = 2

| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 4 | 8 | 3 | 10000000 | 1.53e-04 | 1.54e-04 | 0.9998 | 0.9998 | 0 | 0 | -0.28 |
| 4 | 8 | 4 | 10000000 | 3.35e-04 | 3.36e-04 | 0.9997 | 0.9997 | 0 | 0 | -0.27 |
| 4 | 8 | 5 | 10000000 | 4.17e-04 | 4.26e-04 | 0.9996 | 0.9996 | 0 | 2.37e-10 | +1.34 |
| 4 | 8 | 6 | 10000000 | 4.23e-04 | 4.24e-04 | 0.9996 | 0.9996 | 0 | 2.33e-10 | +0.27 |
| 16 | 20 | 3 | 10000000 | 0.0021 | 0.0021 | 0.9979 | 0.9979 | 0 | 0 | +1.38 |
| 16 | 20 | 4 | 10000000 | 0.0028 | 0.0028 | 0.9972 | 0.9972 | 0 | 0 | -1.07 |
| 16 | 20 | 5 | 10000000 | 0.0029 | 0.0029 | 0.9971 | 0.9971 | 0 | 2.37e-10 | +0.55 |
| 16 | 20 | 6 | 10000000 | 0.0029 | 0.0029 | 0.9971 | 0.9971 | 0 | 2.33e-10 | +2.26 |
| 64 | 68 | 3 | 10000000 | 0.0321 | 0.0320 | 0.9679 | 0.9680 | 0 | 0 | +1.39 |
| 64 | 68 | 4 | 10000000 | 0.0344 | 0.0344 | 0.9656 | 0.9656 | 0 | 0 | -0.39 |
| 64 | 68 | 5 | 10000000 | 0.0345 | 0.0345 | 0.9655 | 0.9655 | 0 | 2.37e-10 | +0.33 |
| 64 | 68 | 6 | 10000000 | 0.0345 | 0.0345 | 0.9655 | 0.9655 | 0 | 2.33e-10 | +0.08 |
| 251 | 255 | 3 | 10000000 | 0.4861 | 0.4864 | 0.5139 | 0.5136 | 0 | 0 | -1.98 |
| 251 | 255 | 4 | 10000000 | 0.4902 | 0.4903 | 0.5098 | 0.5097 | 0 | 0 | -0.63 |
| 251 | 255 | 5 | 10000000 | 0.4901 | 0.4903 | 0.5099 | 0.5097 | 0 | 2.37e-10 | +1.49 |
| 251 | 255 | 6 | 10000000 | 0.4905 | 0.4903 | 0.5095 | 0.5097 | 0 | 2.33e-10 | +0.86 |

### DEC16: GF(2^16), r = 4 check symbols, t = 2

| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 16 | 12 | 3 | 10000000 | 0 | 8.38e-09 | 1.0000 | 1.0000 | 0 | 0 | -0.29 |
| 16 | 12 | 4 | 10000000 | 0 | 1.40e-08 | 1.0000 | 1.0000 | 0 | 0 | -0.37 |
| 16 | 12 | 5 | 10000000 | 0 | 1.54e-08 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.39 |
| 16 | 12 | 6 | 10000000 | 0 | 1.54e-08 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.39 |
| 1024 | 516 | 3 | 10000000 | 2.81e-05 | 3.06e-05 | 1.0000 | 1.0000 | 0 | 0 | -1.42 |
| 1024 | 516 | 4 | 10000000 | 3.38e-05 | 3.09e-05 | 1.0000 | 1.0000 | 0 | 0 | +1.63 |
| 1024 | 516 | 5 | 10000000 | 3.04e-05 | 3.09e-05 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.30 |
| 1024 | 516 | 6 | 10000000 | 3.18e-05 | 3.09e-05 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.49 |
| 16384 | 8196 | 3 | 6100536 | 0.0078 | 0.0078 | 0.9922 | 0.9922 | 0 | 0 | +0.49 |
| 16384 | 8196 | 4 | 6100536 | 0.0079 | 0.0078 | 0.9921 | 0.9922 | 0 | 0 | +1.23 |
| 16384 | 8196 | 5 | 6100536 | 0.0078 | 0.0078 | 0.9922 | 0.9922 | 0 | 5.42e-20 | +1.07 |
| 16384 | 8196 | 6 | 6100536 | 0.0078 | 0.0078 | 0.9922 | 0.9922 | 0 | 5.42e-20 | +0.62 |
| 131062 | 65535 | 3 | 762944 | 0.5004 | 0.4999 | 0.4996 | 0.5001 | 0 | 0 | +0.83 |
| 131062 | 65535 | 4 | 762944 | 0.5005 | 0.5000 | 0.4995 | 0.5000 | 0 | 0 | +0.93 |
| 131062 | 65535 | 5 | 762944 | 0.5008 | 0.5000 | 0.4992 | 0.5000 | 0 | 5.42e-20 | +1.39 |
| 131062 | 65535 | 6 | 762944 | 0.4995 | 0.5000 | 0.5005 | 0.5000 | 0 | 5.42e-20 | -0.88 |

### DEC32: GF(2^32), r = 4 check symbols, t = 2

| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 16 | 8 | 3 | 10000000 | 0 | 5.42e-19 | 1.0000 | 1.0000 | 0 | 0 | -0.00 |
| 16 | 8 | 4 | 10000000 | 0 | 1.19e-18 | 1.0000 | 1.0000 | 0 | 0 | -0.00 |
| 16 | 8 | 5 | 10000000 | 0 | 1.52e-18 | 1.0000 | 1.0000 | 0 | 2.94e-39 | -0.00 |
| 16 | 8 | 6 | 10000000 | 0 | 1.52e-18 | 1.0000 | 1.0000 | 0 | 2.94e-39 | -0.00 |
| 1024 | 260 | 3 | 10000000 | 0 | 1.78e-15 | 1.0000 | 1.0000 | 0 | 0 | -0.00 |
| 1024 | 260 | 4 | 10000000 | 0 | 1.82e-15 | 1.0000 | 1.0000 | 0 | 0 | -0.00 |
| 1024 | 260 | 5 | 10000000 | 0 | 1.83e-15 | 1.0000 | 1.0000 | 0 | 2.94e-39 | -0.00 |
| 1024 | 260 | 6 | 10000000 | 0 | 1.83e-15 | 1.0000 | 1.0000 | 0 | 2.94e-39 | -0.00 |
| 65536 | 16388 | 3 | 1525504 | 0 | 7.28e-12 | 1.0000 | 1.0000 | 0 | 0 | -0.00 |
| 65536 | 16388 | 4 | 1525504 | 0 | 7.28e-12 | 1.0000 | 1.0000 | 0 | 0 | -0.00 |
| 65536 | 16388 | 5 | 1525504 | 0 | 7.28e-12 | 1.0000 | 1.0000 | 0 | 2.94e-39 | -0.00 |
| 65536 | 16388 | 6 | 1525504 | 0 | 7.28e-12 | 1.0000 | 1.0000 | 0 | 2.94e-39 | -0.00 |

**All rows agree with theory.**
<!-- END GENERATED RESULTS -->
