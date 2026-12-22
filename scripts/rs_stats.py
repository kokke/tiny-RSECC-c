"""
Compare Monte Carlo decoder statistics (CSV from build/random_test) with exact theory for MDS codes.

Usage: python3 scripts/rs_stats.py <results.csv> <doc.md>

The CSV may be the concatenation of several random_test runs with distinct seeds; rows for the same (code, len, w) are summed.

Only the part of <doc.md> between BEGIN_MARK and END_MARK is replaced; the rest of the document is hand-written.

Theory: every code here is MDS [n, n-r, r+1] over GF(q) (shortened codes are still MDS), decoded by a bounded-distance decoder with radius t = r/2.

The weight distribution A_l of an MDS code is known in closed form, so for w random nonzero symbol errors at w distinct random positions, the probability of each decoder outcome can be computed exactly:

 - undetected:   The error pattern is itself a nonzero codeword -> syndrome 0, decoder returns RS_OK
 - miscorrected: The received word is within distance 1..t of another codeword -> decoder "fixes" to the wrong codeword
 - detected:     Everything else -> RS_UNCORRECTABLE

"""

import csv
import sys
from fractions import Fraction
from math import comb, sqrt

Z_LIMIT = 5.0
BEGIN_MARK = "<!-- BEGIN GENERATED RESULTS (make stats) -->"
END_MARK = "<!-- END GENERATED RESULTS -->"


def mds_weight(n, r, q, l):
    """Number of codewords of weight l in an MDS [n, n-r, r+1] code over GF(q)"""
    d = r + 1
    if l == 0:
        return 1
    if l < d or l > n:
        return 0
    return comb(n, l) * sum((-1) ** j * comb(l, j) * (q ** (l - d + 1 - j) - 1) for j in range(l - d + 1))


def shell_count(n, q, l, w, s):
    """Number of vectors of weight w at distance s from a fixed vector of weight l, length n over GF(q)"""
    total = 0
    for i in range(l + 1):  # positions in supp(x) where y = 0
        k = w - l + i       # positions outside supp(x) where y != 0
        j = s - i - k       # positions in supp(x) where y != 0 and y != x
        if 0 <= k <= n - l and 0 <= j <= l - i:
            total += comb(l, i) * comb(l - i, j) * (q - 2) ** j * comb(n - l, k) * (q - 1) ** k
    return total


def theory(n, r, q, t, w):
    """Exact (undetected, miscorrected, detected) probabilities for w random symbol errors, w > t"""
    total = comb(n, w) * (q - 1) ** w
    und = mds_weight(n, r, q, w)
    mis = sum(mds_weight(n, r, q, l) * shell_count(n, q, l, w, s)
              for s in range(1, t + 1) for l in range(max(r + 1, w - s), min(n, w + s) + 1))
    return Fraction(und, total), Fraction(mis, total), Fraction(total - und - mis, total)


def z_score(k, N, p):
    if p == 0 or p == 1:
        return 0.0 if k == N * p else float("inf")
    return (k - N * p) / sqrt(N * p * (1 - p))


def fmt(p):
    p = float(p)
    if p == 0:
        return "0"
    if p >= 0.001:
        return f"{p:.4f}"
    return f"{p:.2e}"


COUNTS = ("samples", "corrected", "undetected", "miscorrected", "detected")


def merge(rows):
    """Sum counts of rows with the same (code, len_bytes, w), keeping first-seen order. Returns (rows, seeds)."""
    merged, seeds = {}, set()
    for row in rows:
        seeds.add(int(row["seed"]))
        key = (row["code"], row["len_bytes"], row["w"])
        if key not in merged:
            merged[key] = dict(row)
        else:
            for c in COUNTS:
                merged[key][c] = str(int(merged[key][c]) + int(row[c]))
    return list(merged.values()), seeds


def results(rows, seeds):
    """Markdown tables comparing observed outcome rates with theory. Returns (markdown, number of deviating rows)"""
    out = []
    p = out.append
    bad = 0

    p(f"{len(seeds)} parallel job(s), seeds {min(seeds)}..{max(seeds)}.\n")
    p(f"`z` is the largest of the three per-outcome deviations `(observed - expected) / sigma` (binomial). Rows with `|z| >= {Z_LIMIT}` are flagged with **!**. "
      "For expected counts well below 1 the normal approximation is crude, but an implementation bug typically shows up as a deviation of many sigma.")

    cur = None
    for row in rows:
        code = row["code"]
        sym_bits, r, t = int(row["sym_bits"]), int(row["check_syms"]), int(row["t"])
        n, w, N = int(row["n_syms"]), int(row["w"]), int(row["samples"])
        if w <= t:
            continue
        q = 2 ** sym_bits
        if code != cur:
            cur = code
            p(f"\n### {code.upper()}: GF(2^{sym_bits}), r = {r} check symbols, t = {t}\n")
            p("| payload bytes | n | w | samples | miscorrected | theory | detected | theory | undetected | theory | z |")
            p("|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
        pu, pm, pd = theory(n, r, q, t, w)
        ku, km, kd = int(row["undetected"]), int(row["miscorrected"]), int(row["detected"])
        z = max((z_score(k, N, pr) for k, pr in ((km, pm), (kd, pd), (ku, pu))), key=abs)
        flag = " **!**" if abs(z) >= Z_LIMIT else ""
        bad += bool(flag)
        p(f"| {row['len_bytes']} | {n} | {w} | {N} | {fmt(Fraction(km, N))} | {fmt(pm)} | {fmt(Fraction(kd, N))} | {fmt(pd)} | "
          f"{fmt(Fraction(ku, N))} | {fmt(pu)} | {z:+.2f}{flag} |")

    p("\n**All rows agree with theory.**" if bad == 0 else f"\n**{bad} row(s) deviate from theory by {Z_LIMIT} sigma or more.**")
    return "\n".join(out), bad


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    csv_path, doc_path = sys.argv[1], sys.argv[2]
    with open(csv_path) as f:
        rows = list(csv.DictReader(f))
    with open(doc_path) as f:
        doc = f.read()

    begin, end = doc.find(BEGIN_MARK), doc.find(END_MARK)
    if begin < 0 or end < begin:
        sys.exit(f"{doc_path}: missing '{BEGIN_MARK}' / '{END_MARK}' markers")

    md, bad = results(*merge(rows))
    with open(doc_path, "w") as f:
        f.write(doc[:begin + len(BEGIN_MARK)] + "\n" + md + "\n" + doc[end:])
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

