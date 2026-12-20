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
`z` is the largest of the three per-outcome deviations `(observed - expected) / sigma` (binomial). Rows with `|z| >= 5.0` are flagged with **!**. For expected counts well below 1 the normal approximation is crude, but an implementation bug typically shows up as a deviation of many sigma.

### SEC8: GF(2^8), r = 2 check symbols, t = 1

| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 4 | 6 | 2 | 1000000 | 0.0157 | 0.0157 | 0.9843 | 0.9843 | 0 | 0 | +0.17 |
| 4 | 6 | 3 | 1000000 | 0.0235 | 0.0234 | 0.9765 | 0.9766 | 1.40e-05 | 1.54e-05 | +0.42 |
| 4 | 6 | 4 | 1000000 | 0.0232 | 0.0233 | 0.9767 | 0.9766 | 1.70e-05 | 1.53e-05 | -0.70 |
| 4 | 6 | 5 | 1000000 | 0.0234 | 0.0233 | 0.9766 | 0.9766 | 1.40e-05 | 1.53e-05 | -0.32 |
| 16 | 18 | 2 | 1000000 | 0.0623 | 0.0627 | 0.9377 | 0.9373 | 0 | 0 | -1.70 |
| 16 | 18 | 3 | 1000000 | 0.0701 | 0.0701 | 0.9299 | 0.9299 | 1.90e-05 | 1.54e-05 | +0.92 |
| 16 | 18 | 4 | 1000000 | 0.0700 | 0.0700 | 0.9300 | 0.9299 | 1.60e-05 | 1.53e-05 | +0.19 |
| 16 | 18 | 5 | 1000000 | 0.0700 | 0.0700 | 0.9299 | 0.9299 | 1.40e-05 | 1.53e-05 | -0.32 |
| 64 | 66 | 2 | 1000000 | 0.2515 | 0.2510 | 0.7485 | 0.7490 | 0 | 0 | +1.28 |
| 64 | 66 | 3 | 1000000 | 0.2570 | 0.2568 | 0.7430 | 0.7431 | 1.30e-05 | 1.54e-05 | -0.61 |
| 64 | 66 | 4 | 1000000 | 0.2574 | 0.2568 | 0.7426 | 0.7432 | 1.50e-05 | 1.53e-05 | +1.31 |
| 64 | 66 | 5 | 1000000 | 0.2566 | 0.2568 | 0.7434 | 0.7432 | 1.30e-05 | 1.53e-05 | -0.58 |
| 255 | 257 | 2 | 1000000 | 1.0000 | 1.0000 | 0 | 0 | 0 | 0 | +0.00 |
| 255 | 257 | 3 | 1000000 | 1.0000 | 1.0000 | 0 | 0 | 1.90e-05 | 1.54e-05 | -0.92 |
| 255 | 257 | 4 | 1000000 | 1.0000 | 1.0000 | 0 | 0 | 1.60e-05 | 1.53e-05 | -0.19 |
| 255 | 257 | 5 | 1000000 | 1.0000 | 1.0000 | 0 | 0 | 1.90e-05 | 1.53e-05 | -0.96 |

### SEC16: GF(2^16), r = 2 check symbols, t = 1

| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 16 | 10 | 2 | 1000000 | 1.32e-04 | 1.22e-04 | 0.9999 | 0.9999 | 0 | 0 | +0.90 |
| 16 | 10 | 3 | 1000000 | 1.69e-04 | 1.53e-04 | 0.9998 | 0.9998 | 0 | 2.33e-10 | +1.33 |
| 16 | 10 | 4 | 1000000 | 1.55e-04 | 1.53e-04 | 0.9998 | 0.9998 | 0 | 2.33e-10 | +0.20 |
| 16 | 10 | 5 | 1000000 | 1.57e-04 | 1.53e-04 | 0.9998 | 0.9998 | 0 | 2.33e-10 | +0.36 |
| 1024 | 514 | 2 | 1000000 | 0.0077 | 0.0078 | 0.9923 | 0.9922 | 0 | 0 | -1.47 |
| 1024 | 514 | 3 | 1000000 | 0.0079 | 0.0078 | 0.9921 | 0.9922 | 0 | 2.33e-10 | +0.13 |
| 1024 | 514 | 4 | 1000000 | 0.0079 | 0.0078 | 0.9921 | 0.9922 | 0 | 2.33e-10 | +1.01 |
| 1024 | 514 | 5 | 1000000 | 0.0078 | 0.0078 | 0.9922 | 0.9922 | 0 | 2.33e-10 | +0.66 |
| 16384 | 8194 | 2 | 122040 | 0.1245 | 0.1250 | 0.8755 | 0.8750 | 0 | 0 | -0.52 |
| 16384 | 8194 | 3 | 122040 | 0.1242 | 0.1250 | 0.8758 | 0.8750 | 0 | 2.33e-10 | +0.89 |
| 16384 | 8194 | 4 | 122040 | 0.1250 | 0.1250 | 0.8750 | 0.8750 | 0 | 2.33e-10 | +0.06 |
| 16384 | 8194 | 5 | 122040 | 0.1255 | 0.1250 | 0.8745 | 0.8750 | 0 | 2.33e-10 | +0.53 |
| 131070 | 65537 | 2 | 15258 | 1.0000 | 1.0000 | 0 | 0 | 0 | 0 | +0.00 |
| 131070 | 65537 | 3 | 15258 | 1.0000 | 1.0000 | 0 | 0 | 0 | 2.33e-10 | +0.00 |
| 131070 | 65537 | 4 | 15258 | 1.0000 | 1.0000 | 0 | 0 | 0 | 2.33e-10 | +0.00 |
| 131070 | 65537 | 5 | 15258 | 1.0000 | 1.0000 | 0 | 0 | 0 | 2.33e-10 | +0.00 |

### SEC32: GF(2^32), r = 2 check symbols, t = 1

| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 16 | 6 | 2 | 1000000 | 0 | 9.31e-10 | 1.0000 | 1.0000 | 0 | 0 | -0.03 |
| 16 | 6 | 3 | 1000000 | 0 | 1.40e-09 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.04 |
| 16 | 6 | 4 | 1000000 | 0 | 1.40e-09 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.04 |
| 16 | 6 | 5 | 1000000 | 0 | 1.40e-09 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.04 |
| 1024 | 258 | 2 | 1000000 | 0 | 5.96e-08 | 1.0000 | 1.0000 | 0 | 0 | -0.24 |
| 1024 | 258 | 3 | 1000000 | 0 | 6.01e-08 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.25 |
| 1024 | 258 | 4 | 1000000 | 0 | 6.01e-08 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.25 |
| 1024 | 258 | 5 | 1000000 | 0 | 6.01e-08 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.25 |
| 65536 | 16386 | 2 | 30513 | 0 | 3.81e-06 | 1.0000 | 1.0000 | 0 | 0 | -0.34 |
| 65536 | 16386 | 3 | 30513 | 0 | 3.82e-06 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.34 |
| 65536 | 16386 | 4 | 30513 | 0 | 3.82e-06 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.34 |
| 65536 | 16386 | 5 | 30513 | 0 | 3.82e-06 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.34 |

### DEC8: GF(2^8), r = 4 check symbols, t = 2

| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 4 | 8 | 3 | 1000000 | 1.28e-04 | 1.54e-04 | 0.9999 | 0.9998 | 0 | 0 | -2.08 |
| 4 | 8 | 4 | 1000000 | 3.52e-04 | 3.36e-04 | 0.9996 | 0.9997 | 0 | 0 | +0.86 |
| 4 | 8 | 5 | 1000000 | 3.90e-04 | 4.26e-04 | 0.9996 | 0.9996 | 0 | 2.37e-10 | +1.72 |
| 4 | 8 | 6 | 1000000 | 4.35e-04 | 4.24e-04 | 0.9996 | 0.9996 | 0 | 2.33e-10 | +0.52 |
| 16 | 20 | 3 | 1000000 | 0.0021 | 0.0021 | 0.9979 | 0.9979 | 0 | 0 | +0.93 |
| 16 | 20 | 4 | 1000000 | 0.0027 | 0.0028 | 0.9973 | 0.9972 | 0 | 0 | -0.98 |
| 16 | 20 | 5 | 1000000 | 0.0028 | 0.0029 | 0.9972 | 0.9971 | 0 | 2.37e-10 | +0.78 |
| 16 | 20 | 6 | 1000000 | 0.0029 | 0.0029 | 0.9971 | 0.9971 | 0 | 2.33e-10 | +0.22 |
| 64 | 68 | 3 | 1000000 | 0.0321 | 0.0320 | 0.9679 | 0.9680 | 0 | 0 | +0.56 |
| 64 | 68 | 4 | 1000000 | 0.0344 | 0.0344 | 0.9656 | 0.9656 | 0 | 0 | -0.25 |
| 64 | 68 | 5 | 1000000 | 0.0345 | 0.0345 | 0.9655 | 0.9655 | 0 | 2.37e-10 | +0.08 |
| 64 | 68 | 6 | 1000000 | 0.0348 | 0.0345 | 0.9652 | 0.9655 | 0 | 2.33e-10 | +1.85 |
| 251 | 255 | 3 | 1000000 | 0.4874 | 0.4864 | 0.5126 | 0.5136 | 0 | 0 | +2.08 |
| 251 | 255 | 4 | 1000000 | 0.4903 | 0.4903 | 0.5097 | 0.5097 | 0 | 0 | -0.10 |
| 251 | 255 | 5 | 1000000 | 0.4899 | 0.4903 | 0.5101 | 0.5097 | 0 | 2.37e-10 | +0.87 |
| 251 | 255 | 6 | 1000000 | 0.4901 | 0.4903 | 0.5099 | 0.5097 | 0 | 2.33e-10 | +0.43 |

### DEC16: GF(2^16), r = 4 check symbols, t = 2

| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 16 | 12 | 3 | 1000000 | 0 | 8.38e-09 | 1.0000 | 1.0000 | 0 | 0 | -0.09 |
| 16 | 12 | 4 | 1000000 | 0 | 1.40e-08 | 1.0000 | 1.0000 | 0 | 0 | -0.12 |
| 16 | 12 | 5 | 1000000 | 0 | 1.54e-08 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.12 |
| 16 | 12 | 6 | 1000000 | 0 | 1.54e-08 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.12 |
| 1024 | 516 | 3 | 1000000 | 3.80e-05 | 3.06e-05 | 1.0000 | 1.0000 | 0 | 0 | +1.34 |
| 1024 | 516 | 4 | 1000000 | 4.00e-05 | 3.09e-05 | 1.0000 | 1.0000 | 0 | 0 | +1.63 |
| 1024 | 516 | 5 | 1000000 | 3.40e-05 | 3.09e-05 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.55 |
| 1024 | 516 | 6 | 1000000 | 2.80e-05 | 3.09e-05 | 1.0000 | 1.0000 | 0 | 5.42e-20 | +0.53 |
| 16384 | 8196 | 3 | 122010 | 0.0078 | 0.0078 | 0.9922 | 0.9922 | 0 | 0 | +0.09 |
| 16384 | 8196 | 4 | 122010 | 0.0077 | 0.0078 | 0.9923 | 0.9922 | 0 | 0 | -0.32 |
| 16384 | 8196 | 5 | 122010 | 0.0076 | 0.0078 | 0.9924 | 0.9922 | 0 | 5.42e-20 | +0.78 |
| 16384 | 8196 | 6 | 122010 | 0.0077 | 0.0078 | 0.9923 | 0.9922 | 0 | 5.42e-20 | +0.49 |
| 131062 | 65535 | 3 | 15259 | 0.5015 | 0.4999 | 0.4985 | 0.5001 | 0 | 0 | +0.38 |
| 131062 | 65535 | 4 | 15259 | 0.4948 | 0.5000 | 0.5052 | 0.5000 | 0 | 0 | -1.28 |
| 131062 | 65535 | 5 | 15259 | 0.5007 | 0.5000 | 0.4993 | 0.5000 | 0 | 5.42e-20 | +0.18 |
| 131062 | 65535 | 6 | 15259 | 0.5053 | 0.5000 | 0.4947 | 0.5000 | 0 | 5.42e-20 | +1.31 |

### DEC32: GF(2^32), r = 4 check symbols, t = 2

| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 16 | 8 | 3 | 1000000 | 0 | 5.42e-19 | 1.0000 | 1.0000 | 0 | 0 | -0.00 |
| 16 | 8 | 4 | 1000000 | 0 | 1.19e-18 | 1.0000 | 1.0000 | 0 | 0 | -0.00 |
| 16 | 8 | 5 | 1000000 | 0 | 1.52e-18 | 1.0000 | 1.0000 | 0 | 2.94e-39 | -0.00 |
| 16 | 8 | 6 | 1000000 | 0 | 1.52e-18 | 1.0000 | 1.0000 | 0 | 2.94e-39 | -0.00 |
| 1024 | 260 | 3 | 1000000 | 0 | 1.78e-15 | 1.0000 | 1.0000 | 0 | 0 | -0.00 |
| 1024 | 260 | 4 | 1000000 | 0 | 1.82e-15 | 1.0000 | 1.0000 | 0 | 0 | -0.00 |
| 1024 | 260 | 5 | 1000000 | 0 | 1.83e-15 | 1.0000 | 1.0000 | 0 | 2.94e-39 | -0.00 |
| 1024 | 260 | 6 | 1000000 | 0 | 1.83e-15 | 1.0000 | 1.0000 | 0 | 2.94e-39 | -0.00 |
| 65536 | 16388 | 3 | 30510 | 0 | 7.28e-12 | 1.0000 | 1.0000 | 0 | 0 | -0.00 |
| 65536 | 16388 | 4 | 30510 | 0 | 7.28e-12 | 1.0000 | 1.0000 | 0 | 0 | -0.00 |
| 65536 | 16388 | 5 | 30510 | 0 | 7.28e-12 | 1.0000 | 1.0000 | 0 | 2.94e-39 | -0.00 |
| 65536 | 16388 | 6 | 30510 | 0 | 7.28e-12 | 1.0000 | 1.0000 | 0 | 2.94e-39 | -0.00 |

**All rows agree with theory.**
<!-- END GENERATED RESULTS -->
