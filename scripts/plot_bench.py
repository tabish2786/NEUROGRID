#!/usr/bin/env python3
"""Regenerate a small SVG comparison and summary from neurogrid benchmark CSV."""

import argparse
import csv
import html
import statistics
from collections import defaultdict
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("csv_file", type=Path)
    parser.add_argument("--output", type=Path, required=True, help="SVG output path")
    args = parser.parse_args()

    groups = defaultdict(list)
    with args.csv_file.open(newline="", encoding="utf-8") as source:
        for row in csv.DictReader(source):
            key = row["controller"]
            groups[key].append(row)
    if not groups:
        raise SystemExit("benchmark CSV has no runs")

    summaries = {}
    for name, rows in sorted(groups.items()):
        good = [row for row in rows if row["status"] == "ok"]
        served = [int(row["served"]) for row in good]
        delay = [int(row["queue_delay"]) for row in good]
        latency = [int(row["elapsed_us"]) for row in good]
        summaries[name] = {
            "runs": len(rows), "ok": len(good),
            "mean_served": statistics.mean(served) if served else 0,
            "mean_queue_delay": statistics.mean(delay) if delay else 0,
            "median_us": statistics.median(latency) if latency else 0,
            "failed": len(rows) - len(good),
        }

    width, height = 720, 390
    left, top, plot_w, plot_h = 75, 55, 590, 250
    max_value = max((item["mean_served"] for item in summaries.values()), default=1) or 1
    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">',
             '<rect width="100%" height="100%" fill="#101820"/>',
             '<text x="75" y="30" fill="#f0f4f8" font-family="sans-serif" font-size="18">Mean served vehicles by controller</text>',
             f'<path d="M {left} {top} V {top + plot_h} H {left + plot_w}" fill="none" stroke="#9eacb8"/>']
    count = len(summaries)
    slot = plot_w / count
    for index, (name, item) in enumerate(summaries.items()):
        bar_h = plot_h * item["mean_served"] / max_value
        x = left + index * slot + slot * 0.22
        y = top + plot_h - bar_h
        bar_w = slot * 0.56
        parts.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{bar_w:.1f}" height="{bar_h:.1f}" rx="4" fill="#45c4a1"/>')
        parts.append(f'<text x="{x + bar_w / 2:.1f}" y="{y - 8:.1f}" text-anchor="middle" fill="#f0f4f8" font-family="sans-serif" font-size="13">{item["mean_served"]:.1f}</text>')
        parts.append(f'<text x="{x + bar_w / 2:.1f}" y="{top + plot_h + 25}" text-anchor="middle" fill="#c4d0da" font-family="sans-serif" font-size="13">{html.escape(name)}</text>')
    parts.append('</svg>')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text("\n".join(parts), encoding="utf-8")
    summary_path = args.output.with_suffix(".summary.md")
    lines = ["# Benchmark comparison", "", f"Source: `{args.csv_file.as_posix()}`", "", "| Controller | Runs | Passed | Failed | Mean served | Mean cumulative queue delay (vehicle ticks) | Median runtime (us) |", "|---|---:|---:|---:|---:|---:|---:|"]
    for name, item in summaries.items():
        lines.append(f"| {name} | {item['runs']} | {item['ok']} | {item['failed']} | {item['mean_served']:.2f} | {item['mean_queue_delay']:.2f} | {item['median_us']:.1f} |")
    summary_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"wrote {args.output} and {summary_path}")


if __name__ == "__main__":
    main()
