#!/usr/bin/env python3
"""Render the deterministic native demo JSON into an SVG signal/decision figure."""

import argparse
import json
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("result_json", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    result = json.loads(args.result_json.read_text(encoding="utf-8"))
    decisions = result["decisions"]
    colors = {0: "#36c6a5", 1: "#ff8c69", -1: "#657482"}
    svg = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="920" height="430" viewBox="0 0 920 430">',
        '<rect width="920" height="430" fill="#101820"/>',
        '<text x="32" y="42" fill="#f4f7fa" font-family="sans-serif" font-size="23">NEUROGRID native traffic demo</text>',
        f'<text x="32" y="70" fill="#b9c6d0" font-family="sans-serif" font-size="14">{result["scenario"]} · seed {result["seed"]} · {result["ticks"]} ticks · {result["served"]} vehicles served</text>',
        '<rect x="70" y="115" width="200" height="220" rx="12" fill="#263440"/>',
        '<rect x="25" y="170" width="290" height="110" rx="12" fill="#263440"/>',
        '<rect x="145" y="170" width="50" height="110" fill="#101820"/>',
        '<rect x="115" y="200" width="110" height="50" fill="#101820"/>',
        '<circle cx="170" cy="225" r="20" fill="#45c4a1"/>',
        '<text x="170" y="231" text-anchor="middle" fill="#101820" font-family="sans-serif" font-size="14" font-weight="bold">SIG</text>',
        '<text x="170" y="137" text-anchor="middle" fill="#dbe4eb" font-family="sans-serif" font-size="14">Approach 0</text>',
        '<text x="170" y="320" text-anchor="middle" fill="#dbe4eb" font-family="sans-serif" font-size="14">Approach 2</text>',
        '<text x="34" y="228" fill="#dbe4eb" font-family="sans-serif" font-size="14">3</text>',
        '<text x="282" y="228" fill="#dbe4eb" font-family="sans-serif" font-size="14">1</text>',
        '<text x="340" y="119" fill="#dbe4eb" font-family="sans-serif" font-size="15">Per-tick phase decisions (gray = yellow/all-red clearance)</text>',
        '<text x="340" y="349" fill="#b9c6d0" font-family="sans-serif" font-size="13">phase 0</text>',
        '<text x="400" y="349" fill="#b9c6d0" font-family="sans-serif" font-size="13">phase 1</text>',
        '<text x="460" y="349" fill="#b9c6d0" font-family="sans-serif" font-size="13">clearance</text>',
    ]
    x0, y0, cell, gap = 340, 160, 4, 1
    for tick, decision in enumerate(decisions):
        x = x0 + tick * (cell + gap)
        if x + cell > 890:
            break
        svg.append(f'<rect x="{x}" y="{y0}" width="{cell}" height="145" rx="1" fill="{colors.get(decision, "#71808c")}"/>')
    queues = result["final_queues"]
    svg.append(f'<text x="32" y="390" fill="#dbe4eb" font-family="sans-serif" font-size="14">Final movement queues: {", ".join(f"{key}: {value}" for key, value in sorted(queues.items()))}</text>')
    svg.append('</svg>')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text("\n".join(svg), encoding="utf-8")
    print(f"wrote {args.output}")


if __name__ == "__main__":
    main()
