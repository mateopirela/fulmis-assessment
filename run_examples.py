"""Check your program against the four public examples.

    python3 run_examples.py ./solution            # compiled C++
    python3 run_examples.py python3 solution.py   # Python

The real grading uses more tests than these, including edge cases.
"""
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent

cmd = sys.argv[1:]
if not cmd:
    sys.exit(__doc__)
for lv in range(1, 5):
    inp = HERE / "examples" / f"level{lv}.in"
    want = (HERE / "examples" / f"level{lv}.out").read_text().splitlines()
    try:
        got = subprocess.run(cmd, input=inp.read_text(), capture_output=True, text=True, timeout=5).stdout.splitlines()
    except (subprocess.TimeoutExpired, OSError) as e:
        print(f"Level {lv}: could not run ({e})")
        continue
    got = [l.rstrip() for l in got]
    bad = [i for i in range(max(len(got), len(want))) if (got[i] if i < len(got) else None) != (want[i] if i < len(want) else None)]
    if not bad:
        print(f"Level {lv}: pass")
    else:
        i = bad[0]
        line = inp.read_text().splitlines()[i] if i < len(want) else "(extra output)"
        print(f"Level {lv}: fail at line {i + 1} {line!r}: expected {want[i] if i < len(want) else None!r}, got {got[i] if i < len(got) else None!r}")
