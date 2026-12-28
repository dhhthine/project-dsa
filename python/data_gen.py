"""data_gen.py - simulated national exam data (>= 10^6 rows). Owner: A.
Sinh du lieu diem thi mo phong. Dinh dang file: docs/DATA_FORMAT.md.

Run inside the python/ folder:
    python data_gen.py --n 1000000 --seed 42 --out ../data/exam_1m.csv    # big file: NOT committed
    python data_gen.py --n 1000 --seed 1 --out ../data/sample_1000.csv    # small sample: committed

WHAT IS SIMULATED (every number below is an ASSUMPTION so that the data looks like an exam;
they are NOT official statistics):
  * sbd      : 8 digits = 2-digit province code + 6-digit running number. Unique by construction.
  * subjects : everybody takes Toan and Van; Ngoai ngu with probability 0.9; then ONE track: natural
               sciences (Ly, Hoa, Sinh) or social sciences (Su, Dia, GDCD); 3% also take one extra
               subject of the other track. A subject NOT taken is an EMPTY cell (it is not 0 points).
  * scores   : truncated normal on [0, 10] for every subject, rounded to steps of 0.25.
               A shared "ability" factor makes a strong candidate strong in every subject.
  * priority : 0 for most candidates, up to 2.0 for a few.
  * seed     : the same --seed (and the same numpy version) always gives exactly the same file.
"""

import argparse
import sys
import time
from pathlib import Path

import numpy as np
import pandas as pd

COLUMNS = ["sbd", "name", "province", "toan", "van", "ngoai_ngu", "ly", "hoa", "sinh",
           "su", "dia", "gdcd", "priority_pts"]
SUBJECTS = COLUMNS[3:12]                       # the 9 subject columns, same order as record.h

# ASSUMED mean and standard deviation of every subject (same order as SUBJECTS).
MEAN = np.array([6.4, 7.0, 5.6, 6.8, 6.5, 6.3, 6.4, 7.0, 7.5])
STD = np.array([1.7, 1.3, 1.9, 1.5, 1.5, 1.5, 1.4, 1.3, 1.2])
ABILITY_WEIGHT = 0.6                           # how much of a score comes from the candidate's overall ability

N_PROVINCES = 63
MAX_PER_PROVINCE = 999_999                     # the running number has 6 digits
PRIORITY_QUARTERS = np.array([0, 1, 2, 3, 4, 8])                  # 0, 0.25, 0.5, 0.75, 1.0, 2.0 points
PRIORITY_PROB = np.array([0.80, 0.07, 0.06, 0.04, 0.02, 0.01])

FAMILY = ["Nguyen", "Tran", "Le", "Pham", "Hoang", "Huynh", "Phan", "Vu", "Vo", "Dang",
          "Bui", "Do", "Ho", "Ngo", "Duong", "Ly"]
MIDDLE = ["Van", "Thi", "Minh", "Quoc", "Thanh", "Ngoc", "Anh", "Gia", "Hong", "Duc"]
GIVEN = ["An", "Binh", "Chi", "Dung", "Giang", "Hanh", "Hieu", "Hoa", "Hung", "Khanh",
         "Lan", "Linh", "Long", "Mai", "Nam", "Nga", "Phuc", "Quang", "Son", "Tam",
         "Thao", "Thu", "Trang", "Tuan", "Tung", "Uyen", "Vy", "Xuan", "Yen", "Hai"]

# "0.0", "0.25", "0.5", "0.75", "1.0", ... "10.0": the text of a score given in quarter points (index = quarters).
QUARTER_TEXT = np.array(
    ["%d%s" % (q // 4, (".0", ".25", ".5", ".75")[q % 4]) for q in range(41)], dtype=object)


def truncated_normal(rng, mean, std, size, shared):
    """Scores from a normal distribution kept inside [0, 10]: every value outside is drawn again
    (rejection sampling). `shared` is each candidate's overall ability (standard normal numbers);
    the rest of the score is independent noise.
    Time O(size) on average (only a few percent are drawn again), Space O(size)."""
    noise = rng.normal(size=size)
    x = mean + std * (ABILITY_WEIGHT * shared + np.sqrt(1 - ABILITY_WEIGHT ** 2) * noise)
    bad = (x < 0) | (x > 10)
    while bad.any():
        noise[bad] = rng.normal(size=int(bad.sum()))
        x = mean + std * (ABILITY_WEIGHT * shared + np.sqrt(1 - ABILITY_WEIGHT ** 2) * noise)
        bad = (x < 0) | (x > 10)
    return x


def provinces_and_numbers(rng, n):
    """The province of every candidate and a running number inside that province (1, 2, 3, ...).
    Time O(n log n) (one stable sort of the provinces), Space O(n)."""
    weights = rng.random(N_PROVINCES) + 0.5            # big provinces get more candidates
    weights /= weights.sum()
    prov = rng.choice(N_PROVINCES, size=n, p=weights)
    counts = np.bincount(prov, minlength=N_PROVINCES)
    if counts.max() > MAX_PER_PROVINCE:
        raise ValueError("too many candidates for a 6-digit running number; use a smaller --n")
    order = np.argsort(prov, kind="stable")             # candidates grouped by province
    starts = np.cumsum(counts) - counts                 # where each province starts in `order`
    number = np.empty(n, dtype=np.int64)
    number[order] = np.arange(n) - starts[prov[order]] + 1
    return prov, number


def taken_matrix(rng, n):
    """taken[i, j] is True when candidate i takes subject j (9 columns, same order as SUBJECTS).
    Time O(n), Space O(n)."""
    taken = np.zeros((n, 9), dtype=bool)
    taken[:, 0] = True                                   # toan
    taken[:, 1] = True                                   # van
    taken[:, 2] = rng.random(n) < 0.9                    # ngoai_ngu
    natural = rng.random(n) < 0.55                       # natural-science track, otherwise social-science
    taken[:, 3:6] = natural[:, None]                     # ly, hoa, sinh
    taken[:, 6:9] = ~natural[:, None]                    # su, dia, gdcd
    extra = np.nonzero(rng.random(n) < 0.03)[0]          # a few candidates also take one subject of the other track
    other = np.where(natural[extra], rng.integers(6, 9, extra.size), rng.integers(3, 6, extra.size))
    taken[extra, other] = True
    return taken


def build_table(n, seed=42):
    """The whole table as a DataFrame of text columns (rows in random order).
    Time O(n log n) (dominated by the stable sort in provinces_and_numbers), Space O(n)."""
    if n < 1:
        raise ValueError("--n must be at least 1")
    rng = np.random.default_rng(seed)                    # ALL randomness comes from this one seeded generator

    prov, number = provinces_and_numbers(rng, n)
    sbd_num = (prov + 1) * 1_000_000 + number            # 8 digits, unique
    taken = taken_matrix(rng, n)

    shared = rng.normal(size=n)                          # overall ability of each candidate
    quarters = np.zeros((n, 9), dtype=np.int16)          # score in quarter points: 8.25 -> 33
    for j in range(9):
        x = truncated_normal(rng, MEAN[j], STD[j], n, shared)
        quarters[:, j] = np.rint(x * 4).astype(np.int16)  # round to steps of 0.25
    priority = rng.choice(PRIORITY_QUARTERS, size=n, p=PRIORITY_PROB)
    names = (rng.choice(FAMILY, n).astype(object) + " " + rng.choice(MIDDLE, n).astype(object) + " " +
             rng.choice(GIVEN, n).astype(object))

    perm = rng.permutation(n)                            # rows in random order
    table = {"sbd": np.char.mod("%08d", sbd_num[perm]),
             "name": names[perm],
             "province": np.array(["%02d" % p for p in range(1, N_PROVINCES + 1)], dtype=object)[prov[perm]]}
    for j, column in enumerate(SUBJECTS):
        text = QUARTER_TEXT[quarters[perm, j]]
        text[~taken[perm, j]] = ""                        # a subject not taken is an EMPTY cell
        table[column] = text
    table["priority_pts"] = QUARTER_TEXT[priority[perm]]
    return pd.DataFrame(table, columns=COLUMNS)


def main(argv=None):
    """Command line. Time and space: those of build_table plus writing the file (O(n))."""
    here = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description="Generate simulated exam data (format: docs/DATA_FORMAT.md).")
    parser.add_argument("--n", type=int, default=1_000_000, help="number of candidates (default 1000000)")
    parser.add_argument("--seed", type=int, default=42, help="random seed (default 42)")
    parser.add_argument("--out", type=Path, default=None,
                        help="output CSV (default: data/exam_<n>.csv in the project folder)")
    args = parser.parse_args(argv)

    out = args.out if args.out is not None else here.parent / "data" / ("exam_%d.csv" % args.n)
    start = time.time()
    try:
        table = build_table(args.n, args.seed)
    except ValueError as error:
        print("error: %s" % error, file=sys.stderr)
        return 2
    out.parent.mkdir(parents=True, exist_ok=True)
    table.to_csv(out, index=False, lineterminator="\n", encoding="utf-8")
    print("wrote %d rows to %s (%.1f MB, %.1f s, seed %d)" %
          (len(table), out, out.stat().st_size / 1e6, time.time() - start, args.seed))
    return 0


if __name__ == "__main__":
    sys.exit(main())
