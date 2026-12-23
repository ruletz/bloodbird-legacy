#!/usr/bin/env python3
"""Compare two screenshots with pixel-level metrics.

Usage:
    python scripts/pixel_compare.py REF.png CANDIDATE.png \
        --ref-crop 160,0,1600,1018 [--heatmap diff.png]

Reports MAE, RMSE, exact-match percentage, and the percentage of pixels
whose largest channel error is within a small tolerance. The optional
heatmap highlights mismatching pixels for visual inspection.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image


def parse_crop(value: str) -> tuple[int, int, int, int]:
    parts = [int(p.strip()) for p in value.split(",")]
    if len(parts) != 4:
        raise argparse.ArgumentTypeError("crop must be x,y,width,height")
    x, y, w, h = parts
    if min(w, h) <= 0:
        raise argparse.ArgumentTypeError("crop width and height must be positive")
    return x, y, w, h


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("reference")
    ap.add_argument("candidate")
    ap.add_argument("--ref-crop", type=parse_crop, help="crop reference as x,y,width,height")
    ap.add_argument("--cand-crop", type=parse_crop, help="crop candidate as x,y,width,height")
    ap.add_argument("--tolerances", default="4,8,16,32,64", help="comma-separated channel tolerances")
    ap.add_argument("--heatmap", help="write a PNG heatmap of mismatching pixels")
    args = ap.parse_args()

    ref = Image.open(args.reference).convert("RGB")
    cand = Image.open(args.candidate).convert("RGB")
    if args.ref_crop:
        x, y, w, h = args.ref_crop
        ref = ref.crop((x, y, x + w, y + h))
    if args.cand_crop:
        x, y, w, h = args.cand_crop
        cand = cand.crop((x, y, x + w, y + h))
    if ref.size != cand.size:
        print(f"note: resizing candidate from {cand.size} to reference size {ref.size}")
        cand = cand.resize(ref.size, Image.Resampling.LANCZOS)

    a = np.asarray(ref, dtype=np.int16)
    b = np.asarray(cand, dtype=np.int16)
    diff = np.abs(a - b)
    max_diff = diff.max(axis=2)
    total = max_diff.size

    tolerances = [int(v) for v in args.tolerances.split(",") if v.strip()]
    metrics = {
        "size": list(ref.size),
        "mae": float(diff.mean()),
        "rmse": float(np.sqrt((diff.astype(np.float64) ** 2).mean())),
        "exact_percent": float((max_diff == 0).sum() * 100.0 / total),
        "within_percent": {
            str(t): float((max_diff <= t).sum() * 100.0 / total) for t in tolerances
        },
    }
    print(json.dumps(metrics, indent=2))

    if args.heatmap:
        heat = np.zeros((*max_diff.shape, 3), dtype=np.uint8)
        heat[..., 0] = np.clip(max_diff * 4, 0, 255).astype(np.uint8)
        heat[..., 1] = np.clip(max_diff * 2, 0, 255).astype(np.uint8)
        heat[..., 2] = np.clip(max_diff, 0, 255).astype(np.uint8)
        Path(args.heatmap).parent.mkdir(parents=True, exist_ok=True)
        Image.fromarray(heat).save(args.heatmap)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
