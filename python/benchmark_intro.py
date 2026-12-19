import csv
import math
import platform
import statistics
import subprocess
import sys

from pathlib import Path
from tempfile import TemporaryDirectory


root = Path(__file__).resolve().parents[1]
exe = Path(sys.argv[1]).resolve()

out = root / "results"
out.mkdir(exist_ok=True)

sizes = [500, 1000, 2000, 4000, 8000]

colors = {
    "quick-first": "#b45309",
    "intro": "#0369a1"
}

rows = []

svg = [
    '<svg xmlns="http://www.w3.org/2000/svg" width="800" height="420">',
    '<rect width="100%" height="100%" fill="white"/>',
    '<g font-family="Arial" font-size="15" fill="#172033">',
    '<text x="30" y="30">Reverse SBD | First pivot | Mean time (ms, log scale) | 5 runs</text>'
]

# Time: O(n^2) worst per run
# Space: O(n) including the C++ process
with TemporaryDirectory() as tmp:
    source = Path(tmp) / "reverse.csv"

    header = (
        root / "docs/example_input.csv"
    ).read_text(encoding="utf-8-sig").splitlines()[0]

    for j, n in enumerate(sizes):
        x = 90 + 140 * j

        svg.append(
            f'<text x="{x}" y="390" text-anchor="middle">{n}</text>'
        )

        # Generate reversed input
        with source.open("w", newline="") as f:
            writer = csv.writer(f)
            writer.writerow(header.split(","))

            for i in range(n, 0, -1):
                writer.writerow(
                    [f"{i:08d}", "An", "01"] + [8] * 9 + [0]
                )

        # Run both algorithms
        for algo in colors:
            cmd = [
                str(exe),
                "--algo", algo,
                "--input", str(source),
                "--benchmark",
                "--runs", "5"
            ]

            run = subprocess.run(
                cmd,
                capture_output=True,
                text=True,
                check=True
            )

            data = list(
                csv.DictReader(run.stdout.splitlines())
            )

            assert len(data) == 5
            assert all(int(r["n"]) == n for r in data)

            times = [
                float(r["time_ms"]) for r in data
            ]

            rows.append([
                algo,
                n,
                statistics.mean(times),
                statistics.stdev(times)
            ])

# Export benchmark results
with (out / "intro.csv").open("w", newline="") as f:
    writer = csv.writer(f)

    writer.writerow([
        "algo", "n", "mean_ms", "std_ms"
    ])

    writer.writerows(rows)

# Calculate logarithmic scale
lo = math.floor(math.log10(min(r[2] for r in rows)))
hi = math.ceil(math.log10(max(r[2] for r in rows)))

step = 300 / max(1, hi - lo)

# Draw grid
for k in range(lo, hi + 1):
    y = 360 - (k - lo) * step

    svg.append(
        f'<text x="15" y="{y}">{10**k:g}</text>'
    )

    svg.append(
        f'<path d="M70 {y} H680" stroke="#ddd"/>'
    )

# Draw algorithm lines
for algo, color in colors.items():
    points = []

    for name, n, mean, sd in rows:
        if name == algo:
            x = 90 + 140 * sizes.index(n)
            y = 360 - (math.log10(mean) - lo) * step

            points.append(f"{x},{y}")

            svg.append(
                f'<circle cx="{x}" cy="{y}" r="4" fill="{color}"/>'
            )

    svg.append(
        f'<polyline points="{" ".join(points)}" '
        f'fill="none" stroke="{color}" stroke-width="2"/>'
    )

    svg.append(
        f'<text x="690" y="{y}" fill="{color}">{algo}</text>'
    )

svg.append(
    '<text x="350" y="412">Records</text></g></svg>'
)

# Save chart
(out / "intro.svg").write_text(
    "\n".join(svg),
    encoding="utf-8"
)

print(platform.platform(), platform.processor())