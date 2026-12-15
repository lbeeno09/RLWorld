import csv
import sys
from collections import defaultdict
from pathlib import Path

DEFAULT_CSV = Path("Saved/Telemetry/tier0_baseline_500.csv")

PROFILE_NAMES = {
    0: "CoverSeeking",
    1: "DirectPath",
    2: "StochasticSwitcher",
    3: "HeldOutUnseen",
}

def load_rows(csv_path: Path):
    if not csv_path.exists():
        print(f"ERROR: File not found: {csv_path.resolve()}")
        sys.exit(1)
    with csv_path.open("r", encoding="utf-8-sig", newline="") as f:
        rows = list(csv.DictReader(f))
    if not rows:
        print(f"ERROR: CSV has header only (0 episode rows): {csv_path}")
        sys.exit(1)
    return rows

def summarize(label: str, subset: list[dict]) -> dict:
    n = len(subset)
    win = sum(int(r["EvaderWin"]) for r in subset) / n
    cap = sum(int(r["Capture"]) for r in subset) / n
    to  = sum(int(r["Timeout"]) for r in subset) / n
    dur = sum(float(r["DurationSec"]) for r in subset) / n
    stk = sum(float(r["AvgStuckRatio"]) for r in subset) / n
    cmp = sum(float(r["AvgGoalCampRatio"]) for r in subset) / n
    tor = sum(float(r["AvgTortuosity"]) for r in subset) / n
    yaw = sum(float(r["AvgYawJitterDegS"]) for r in subset) / n
    swp = sum(int(r["SweepCellsVisited"]) for r in subset) / n
    dsp = sum(float(r["AvgDispersionCm"]) for r in subset) / n

    print(
        f"{label:<22} n={n:<4} | "
        f"Win={win:.3f}  Cap={cap:.3f}  TO={to:.3f} | "
        f"Dur={dur:5.2f}s  Stuck={stk:.3f}  Camp={cmp:.3f} | "
        f"Tort={tor:.2f}  Yaw={yaw:5.1f}  Sweep={swp:5.1f}  Disp={dsp:6.1f}"
    )
    return {"n": n, "win": win, "cap": cap, "to": to, "dur": dur, "stuck": stk}

def main():
    csv_path = Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_CSV
    rows = load_rows(csv_path)

    print(f"File: {csv_path} ({len(rows)} episodes)\n")
    overall = summarize("ALL EPISODES", rows)
    print("-" * 118)

    groups = defaultdict(list)
    for r in rows:
        groups[int(r["EvaderProfile"])].append(r)

    profile_stats = {}
    for prof_id in sorted(groups):
        name = PROFILE_NAMES.get(prof_id, f"Profile_{prof_id}")
        profile_stats[prof_id] = summarize(f"{prof_id}: {name}", groups[prof_id])

    print("\n=== MILESTONE 1 LOCK GATES ===")
    checks = [
        ("Episode count >= 500", overall["n"] >= 500, f"n={overall['n']}"),
        ("Overall Win in [0.40, 0.50]", 0.40 <= overall["win"] <= 0.50, f"Win={overall['win']:.3f} (parity band: [{overall['win']-0.05:.3f}, {overall['win']+0.05:.3f}])"),
        ("AvgStuckRatio < 0.15", overall["stuck"] < 0.15, f"Stuck={overall['stuck']:.3f}"),
        ("Timeout < 0.10", overall["to"] < 0.10, f"TO={overall['to']:.3f}"),
        ("No degenerate profile (0 or 1)", all(0.05 <= s["win"] <= 0.95 for s in profile_stats.values()),
         ", ".join(f"P{k}={v['win']:.2f}" for k, v in sorted(profile_stats.items()))),
    ]

    all_passed = True
    for title, passed, detail in checks:
        status = "PASS" if passed else "FAIL"
        if not passed:
            all_passed = False
        print(f"[{status}] {title:<32} -> {detail}")

    print("\n" + ("READY TO LOCK TIER 0 AND PROCEED TO MILESTONE 2." if all_passed else "FIX FAILED GATE(S) BEFORE LOCKING TIER 0."))

if __name__ == "__main__":
    main()