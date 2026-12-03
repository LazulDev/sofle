#!/usr/bin/env python3
"""Render deterministic nice!view previews from Zephyr framebuffer captures."""

from __future__ import annotations

import argparse
import subprocess
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "docs" / "display-previews"
WIDTH, HEIGHT, SCALE = 160, 68, 4
FONT = ImageFont.load_default()


def scaled(image: Image.Image) -> Image.Image:
    portrait = image.transpose(Image.Transpose.ROTATE_90)
    return portrait.resize((HEIGHT * SCALE, WIDTH * SCALE), Image.Resampling.NEAREST)


def sheet(items: list[tuple[str, Image.Image]], columns: int = 3) -> Image.Image:
    label_height = 22
    cell_width, cell_height = HEIGHT * SCALE, WIDTH * SCALE + label_height
    rows = (len(items) + columns - 1) // columns
    result = Image.new("RGB", (columns * cell_width, rows * cell_height), "#18181b")
    draw = ImageDraw.Draw(result)
    for index, (label, preview) in enumerate(items):
        x = index % columns * cell_width
        y = index // columns * cell_height
        result.paste(scaled(preview).convert("RGB"), (x, y))
        draw.text((x + 8, y + WIDTH * SCALE + 5), label, fill="white", font=FONT)
    return result


def render(simulator: Path) -> dict[Path, Image.Image]:
    labels = {
        "left": ["Bongo Cat", "Luna", "Número", "Velocímetro", "Gráfica"],
        "right": ["Cristal", "Gato", "Cabeza 3D", "Astronauta", "Pikachu", "LazulDev"],
    }
    run = subprocess.run([simulator.resolve(), "-no-rt", "-stop_at=60"], stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, check=True, timeout=90)
    frames = {}
    lines = iter(run.stdout.splitlines())
    for line in lines:
        if line.startswith("FRAME "):
            _, side, index = line.split()
            rows = [bytes.fromhex(next(lines)) for _ in range(HEIGHT)]
            if any(len(row) != WIDTH // 8 for row in rows):
                raise ValueError(f"Incomplete framebuffer for {side} {index}")
            frame = Image.frombytes("1", (WIDTH, HEIGHT), b"".join(rows), "raw", "1;R")
            if frame.getextrema() != (0, 255):
                raise ValueError(f"Blank framebuffer for {side} {index}")
            key = side, int(index)
            if key in frames:
                raise ValueError(f"Duplicate capture {key}")
            frames[key] = frame
        elif line == "PREVIEWS COMPLETE":
            break
    else:
        raise RuntimeError(f"Simulator stopped before completing the captures: {run.stdout[-500:]}")
    expected = {(side, i) for side, names in labels.items() for i in range(len(names))}
    if expected != frames.keys():
        raise ValueError(f"Unexpected set of captures: {expected ^ frames.keys()}")
    return {
        OUTPUT / filename: sheet([(name, frames[side, i]) for i, name in enumerate(labels[side])])
        for side, filename in [("left", "left-views.png"), ("right", "right-scenes.png")]
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="fail if committed previews are stale")
    parser.add_argument("--simulator", type=Path, default=ROOT / "build/preview/zephyr/zephyr.exe")
    args = parser.parse_args()
    rendered = render(args.simulator)
    stale: list[Path] = []
    for path, image in rendered.items():
        if args.check:
            if not path.exists():
                stale.append(path)
                continue
            with Image.open(path) as current:
                if current.convert("RGB").tobytes() != image.convert("RGB").tobytes() or current.size != image.size:
                    stale.append(path)
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            image.save(path, optimize=True)
            print(path.relative_to(ROOT))
    if stale:
        print("Stale display previews: " + ", ".join(str(path.relative_to(ROOT)) for path in stale))
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
