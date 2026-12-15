#!/usr/bin/env python3
"""Compare performance.csv files from the same input replay (ES/EN).

Each file is the CSV of one console run replaying the same recorded input
(input_replay=1). The board scene only is compared: frames FIRST..LAST of the
replay (default 4500..12600, after the menus and before the replay ends).
Usage: replay_compare.py [--first N] [--last M] NAME=FILE.csv ...
"""
import argparse
import csv
import statistics as st


def load(path, first, last):
    rows = [r for r in csv.DictReader(open(path)) if r.get('running') == '1' and r.get('frame_ms')]
    rows = rows[first:last]
    return [r for r in rows if float(r['frame_ms']) < 1000]


def pct(values, p):
    values = sorted(values)
    return values[int(p * (len(values) - 1))]


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--first', type=int, default=4500)
    ap.add_argument('--last', type=int, default=12600)
    ap.add_argument('runs', nargs='+', help='NAME=file.csv')
    a = ap.parse_args()
    head = f"{'run':14s} {'n':>6s} {'fps':>6s} {'f50':>6s} {'f90':>6s} {'f99':>6s} {'>16.7%':>7s} {'>25%':>6s} {'upd':>5s} {'drw':>5s} {'prs':>5s} {'cpy':>5s}"
    print(head)
    for item in a.runs:
        name, path = item.split('=', 1)
        rows = load(path, a.first, a.last)
        f = [float(r['frame_ms']) for r in rows]
        mean = lambda k: st.mean(float(r[k]) for r in rows)
        print(f"{name:14s} {len(rows):6d} {1000 / st.mean(f):6.1f} {pct(f, .5):6.1f} {pct(f, .9):6.1f} {pct(f, .99):6.1f} "
              f"{100 * sum(x > 16.9 for x in f) / len(f):7.1f} {100 * sum(x > 25 for x in f) / len(f):6.1f} "
              f"{mean('update_ms'):5.2f} {mean('draw_ms'):5.2f} {mean('present_ms'):5.2f} {mean('copy_ms'):5.2f}")


if __name__ == '__main__':
    main()
