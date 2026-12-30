# A008782 · The spectrum of sums of squared cyclic triple sums

Carlo Corti · [Paper (PDF)](paper/A008782.pdf) · [LaTeX source](paper/A008782.tex) · [Counts](data/b008782.txt) · [Validator inputs](data/a008782.txt)

For a circular permutation of the labels 0 through n−1, add the squares of all
n consecutive triple sums. Indices wrap modulo n, even when a window repeats
a position. [OEIS A008782](https://oeis.org/A008782) counts the distinct
scores, regardless of how many permutations attain each one.

The [historical table](https://oeis.org/A008782/b008782.txt) used here ended
at 16. The calculation reproduces that prefix and extends it through **36**.
For 16 through 36, every second score from the minimum L to the maximum H
occurs except H−2. Thus the count is (H−L)/2. At 36 the endpoints are
99274 and 133382, the missing score is 133380 and **a(36) = 17054**.
The paper proves the upper obstruction for n ≥ 6. The complete interval
description has only been verified here for 16 through 36.

## Verify the result

Start in a clean copy on x86-64 Linux. Tested with Python 3.12.3 (standard
library), GNU Make, gcc-13 and g++-13 (13.3.0), OpenSSL 3.0.13 development
headers and libcrypto. Allow 1 GiB of RAM, writable executable temporary
storage and a few minutes. Run this command before building in place.

```sh
python3 -B verify.py
```

The last line should be

```text
PASS A008782 1..36, a(36)=17054, 154373 witnesses, lower exclusions 16..36
```

A nonzero exit means the check did not complete successfully. The driver
checks all paths and SHA-256 digests in checks.sha256. Only that manifest
itself and a root .git directory are outside its file list. Unexpected files,
including local build products, cause rejection. The manifest checks consistency
and needs a trusted source for authenticity. Builds and tests run in scratch space.

* The C self-test compares the split search with unrestricted subset DP at 16.
  The driver checks counts through 15 and enumerates circular orders with zero
  fixed through 10. The shared-code DP at 17 is compared with the recorded
  support. Temporary test variants exercise the second cap, fallback and
  refusal to accept a gap (check/branches.py and the injection in verify.py).
* check/readback.py scores every stored order and compares the packed supports.
  check/spectrum.cpp independently implements the lower exclusion and generates
  witnesses for 16 through 36. It shares mathematical lemmas with production.
  check/postrun.py checks the record chain, scores the new witnesses and verifies
  coverage. Different orders can give the same score. Equality of witness bytes
  is unnecessary. The original executable digest is pinned from the run record
  and reviewed build. The public reader uses that digest and regenerates the
  DP comparison at 17 in place of reading a private binary and development files.
* The driver checks the paper tables, minimizing orders and production seeds.
  An order proves attainability. The separate lower exclusion establishes minimality.

## Data and execution records

- data/b008782.txt contains consecutive decimal pairs `n a(n)` for 1 through 36.
  outputs/result/b16.txt preserves the historical comparison only.
- data/a008782.txt gives one decimal input per size from 16 through 36.
  Each row contains n, minimum energy `4L - 9n(n-1)^2` and n production seed
  labels. The seed need not minimize the score. Both data files end in a blank line.
- runs/01/run.log records the two sessions on 29 December 2026.
  runs/01/dat contains 36 final little-endian records, one per size, with
  chained digests and support masks. See the C Record definition and Python
  reader for the layout. Never resume a new build in this directory.
- outputs/result/orders.gz contains 4,608,165 uncompressed bytes. For each
  n from 16 to 36 there are a(n) permutations of n unsigned label bytes in
  increasing score order with no separators. 153,019 of the orders are for
  17 through 36. outputs/result/check.log is the original validation output,
  restored as validation.log in scratch space for the original readback script.

For a single validator example, use a separate working copy. Each invocation
takes one row. Standard output gives a score and n labels per line. At 16
expect 1,354 rows and exclusion through energy 88 on standard error.

```sh
g++-13 -std=c++17 -O3 -Wall -Wextra -Werror check/spectrum.cpp -o spectrum
head -n 1 data/a008782.txt | ./spectrum > sample.txt
```

## Recompute all counts separately

The serial C17 solver uses subset DP for small sizes, then combines exhaustive
low-energy searches with constructive coverage. The paper gives the strategy
and proofs referred to by the source. Full production is separate from the
bounded verification above. In another clean copy with a local filesystem
supporting locks and directory sync and with /proc mounted, run

```sh
set -e
make -C src
mkdir fresh
src/a008782 run 30 fresh 3000 > first.txt
src/a008782 run 36 fresh 3000 > counts.txt
printf '\n' >> counts.txt
cmp counts.txt data/b008782.txt
```

Exit 75 indicates a pause. Resume the interrupted command with the same
executable and directory before continuing. Stop on any other error.
A successful comparison is silent. The original two sessions took about
204 seconds of active wall time on one AMD Ryzen 9 7940HS thread with
65,052 KiB peak reported RSS. A fresh executable has its own build identity.

## Manuscript and formal checks

The [paper](paper/A008782.pdf) and its [source](paper/A008782.tex) are
included. The source contains the bibliography and appendix. To rebuild the
PDF without overwriting the distributed copy, run the following in a separate
working copy with TeX Live and the packages listed in the preamble.
The last command requires elan with the toolchain in formal/tool.txt already
installed. Lean 4.36.0 with Std checks eight auxiliary results in
formal/Bounds.lean. These checks cover only the lemmas listed in the paper.

```sh
mkdir -p build
pdflatex -interaction=nonstopmode -halt-on-error -output-directory=build paper/A008782.tex
pdflatex -interaction=nonstopmode -halt-on-error -output-directory=build paper/A008782.tex
lean +leanprover/lean4:v4.36.0 formal/Bounds.lean
```

## Citation and licence

Use [CITATION.cff](CITATION.cff) to cite the paper and software.
[GitHub release v1.0.1](https://github.com/carcorti/A008782/releases/tag/v1.0.1)
includes the typeset paper. The Zenodo DOI
[10.5281/zenodo.25784942](https://doi.org/10.5281/zenodo.25784942)
identifies the release series.

The [MIT + NO CLAUDE License](LICENSE) (MITNC-1.0,
`LicenseRef-MITNC-1.0`) includes exclusions. Read the full terms before use.
