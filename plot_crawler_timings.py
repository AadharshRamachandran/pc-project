import argparse
import csv
from pathlib import Path
from typing import List, Tuple

import matplotlib.pyplot as plt


def read_crawler_timings(path: Path) -> Tuple[List[int], List[int]]:
    threads: List[int] = []
    elapsed: List[int] = []

    with path.open(newline="", encoding="utf-8") as f:
        reader = csv.reader(f)
        for row in reader:
            if not row:
                continue
            if len(row) < 2:
                raise ValueError(f"Expected at least two columns per row, got: {row}")
            thread_count = int(row[0].strip())
            elapsed_ms = int(float(row[1].strip()))
            threads.append(thread_count)
            elapsed.append(elapsed_ms)

    if not threads:
        raise ValueError("crawler_timings.csv is empty or only contains blank lines")

    return threads, elapsed


def plot_timings(threads: List[int], elapsed_ms: List[int], output_path: Path) -> None:
    plt.style.use("seaborn-v0_8-darkgrid")
    fig, ax = plt.subplots(figsize=(8, 5))
    ax.plot(threads, elapsed_ms, marker="o", linewidth=2, color="royalblue")
    ax.set_title("Crawler elapsed time vs. maximum threads")
    ax.set_xlabel("Maximum threads")
    ax.set_ylabel("Elapsed time (ms)")
    ax.set_xticks(threads)
    ax.set_ylim(bottom=0)
    fig.tight_layout()
    output_path.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output_path)
    plt.close(fig)


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Plot crawler timings (elapsed time vs maximum threads)."
    )
    parser.add_argument(
        "csv_path",
        nargs="?",
        default=Path("OUTPUT") / "crawler_timings.csv",
        type=Path,
        help="Path to crawler_timings.csv (default: OUTPUT/crawler_timings.csv)",
    )
    parser.add_argument(
        "--output",
        "-o",
        default=Path("OUTPUT") / "crawler_timings_plot.png",
        type=Path,
        help="Output image path (default: OUTPUT/crawler_timings_plot.png)",
    )

    args = parser.parse_args()
    csv_path: Path = args.csv_path
    output_path: Path = args.output

    if not csv_path.exists():
        raise FileNotFoundError(f"CSV file not found: {csv_path}")

    threads, elapsed_ms = read_crawler_timings(csv_path)
    plot_timings(threads, elapsed_ms, output_path)
    print(f"Plot saved to {output_path.resolve()}")


if __name__ == "__main__":
    main()
