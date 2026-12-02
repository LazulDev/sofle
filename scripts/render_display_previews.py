#!/usr/bin/env python3
"""Render deterministic nice!view previews from the display source geometry."""

from __future__ import annotations

import argparse
import re
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "docs" / "display-previews"
WIDTH, HEIGHT, SCALE = 160, 68, 4
FONT = ImageFont.load_default()


def point_arrays(path: Path) -> dict[str, list[tuple[int, int]]]:
    source = path.read_text(encoding="utf-8")
    arrays: dict[str, list[tuple[int, int]]] = {}
    pattern = re.compile(
        r"static const lv_point_t\s+(\w+)\[\]\s*=\s*\{(.*?)\};", re.DOTALL
    )
    for name, body in pattern.findall(source):
        points = [(int(x), int(y)) for x, y in re.findall(r"\{\s*(-?\d+)\s*,\s*(-?\d+)\s*\}", body)]
        if points:
            arrays[name] = points
    return arrays


def canvas() -> tuple[Image.Image, ImageDraw.ImageDraw]:
    image = Image.new("1", (WIDTH, HEIGHT), 0)
    return image, ImageDraw.Draw(image)


def text(draw: ImageDraw.ImageDraw, xy: tuple[int, int], value: str, anchor: str = "la") -> None:
    draw.text(xy, value, fill=1, font=FONT, anchor=anchor, spacing=0)


def polyline(draw: ImageDraw.ImageDraw, points: list[tuple[int, int]], origin: tuple[int, int], width: int = 2) -> None:
    ox, oy = origin
    draw.line([(ox + x, oy + y) for x, y in points], fill=1, width=width, joint="curve")


def left_preview(name: str, shape: list[tuple[int, int]] | None, wpm: int = 32) -> Image.Image:
    image, draw = canvas()
    text(draw, (2, 2), "83%  BLE")
    text(draw, (2, 13), "BT 2 +")
    text(draw, (2, 24), "Write")
    text(draw, (158, 2), name, "ra")
    text(draw, (158, 13), f"{wpm} WPM", "ra")

    if name == "WPM":
        text(draw, (126, 43), str(wpm), "mm")
        text(draw, (126, 56), "WPM", "mm")
    elif name == "Dial":
        arc = [(0, 30), (2, 20), (8, 11), (18, 4), (30, 1), (42, 4), (52, 11), (58, 20), (60, 30)]
        polyline(draw, arc, (96, 35))
        level = min(wpm, 50) * (len(arc) - 1) // 50
        draw.line([(126, 65), (96 + arc[level][0], 35 + arc[level][1])], fill=1, width=2)
    elif name == "Historial":
        history = [3, 5, 9, 14, 21, 28, 35, 40, 37, 32, 29, 34, 42, 47, 39, 31, 26, 22, 30, 36, 41, 33, 28, wpm]
        points = [(i * 3, 32 - min(value, 50) * 30 // 50) for i, value in enumerate(history)]
        polyline(draw, points, (88, 34), width=1)
    elif shape:
        polyline(draw, shape, (112, 34))
    return image


def right_preview(title: str, shape: list[tuple[int, int]], scene: str) -> Image.Image:
    image, draw = canvas()
    text(draw, (80, 2), "76%", "ma")
    points = list(shape)
    if scene in {"crystal", "head"}:
        points = [(20 + (x - 20) * 13 // 16, y) for x, y in points]
    polyline(draw, points, ((WIDTH - 40) // 2, 13))
    text(draw, (80, 65), title, "md")
    return image


def scaled(image: Image.Image) -> Image.Image:
    return image.resize((WIDTH * SCALE, HEIGHT * SCALE), Image.Resampling.NEAREST)


def sheet(items: list[tuple[str, Image.Image]], columns: int = 2) -> Image.Image:
    label_height = 22
    cell_width, cell_height = WIDTH * SCALE, HEIGHT * SCALE + label_height
    rows = (len(items) + columns - 1) // columns
    result = Image.new("RGB", (columns * cell_width, rows * cell_height), "#18181b")
    draw = ImageDraw.Draw(result)
    for index, (label, preview) in enumerate(items):
        x = index % columns * cell_width
        y = index // columns * cell_height
        result.paste(scaled(preview).convert("RGB"), (x, y))
        draw.text((x + 8, y + HEIGHT * SCALE + 5), label, fill="white", font=FONT)
    return result


def render() -> dict[Path, Image.Image]:
    left = point_arrays(ROOT / "src" / "left_display.c")
    right = point_arrays(ROOT / "src" / "right_display.c")
    left_items = [
        ("Bongo Cat", left_preview("Bongo Cat", left["bongo"])),
        ("Luna", left_preview("Luna", left["luna"])),
        ("Número", left_preview("WPM", None)),
        ("Velocímetro", left_preview("Dial", None)),
        ("Gráfica", left_preview("Historial", None)),
    ]
    scene_titles = [
        ("crystal", "Cristal"), ("cat", "Gato"), ("head", "Cabeza 3D"),
        ("astronaut", "Astronauta"), ("pikachu", "Pikachu"), ("logo", "LazulDev"),
    ]
    right_items = [(title, right_preview(title, right[name], name)) for name, title in scene_titles]
    return {
        OUTPUT / "left-views.png": sheet(left_items),
        OUTPUT / "right-scenes.png": sheet(right_items),
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="fail if committed previews are stale")
    args = parser.parse_args()
    rendered = render()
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
