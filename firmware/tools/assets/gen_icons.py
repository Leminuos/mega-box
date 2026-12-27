"""Sinh file icon_*.c và icons.h trong main/ui/icons từ các file SVG cùng thư mục.

Cần Node.js và: pip install -r tools\\assets\\requirements.txt
Chạy trong firmware/ sau khi đổi file SVG, trước khi build:

    python tools\\assets\\gen_icons.py
"""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import png

ICON_DIR = Path(__file__).resolve().parents[2] / "main" / "ui" / "icons"
SHARP_CLI = "sharp-cli@6.1.2"

HEADER = """#pragma once

#include "lvgl.h"

/**
 * File do tools/assets/gen_icons.py sinh ra
 */

{declarations}
"""

SOURCE = """// File do tools/assets/gen_icons.py sinh ra từ {svg}
#include "lvgl.h"

static const uint8_t {name}_map[] = {{
{rows}
}};

const lv_image_dsc_t {name} = {{
    .header = {{
        .magic = LV_IMAGE_HEADER_MAGIC,
        .cf = LV_COLOR_FORMAT_A8,
        .w = {width},
        .h = {height},
        .stride = {width},
    }},
    .data_size = sizeof({name}_map),
    .data = {name}_map,
}};
"""


def write_if_changed(path, text):
    """Giữ nguyên file không đổi để lần build sau không phải biên dịch lại."""
    if path.exists() and path.read_text(encoding="utf-8") == text:
        return
    path.write_text(text, encoding="utf-8", newline="\n")
    print(f"updated {path.name}")


def run_npx(work_dir, *args):
    npx = shutil.which("npx")
    if npx is None:
        sys.exit("npx not found, install Node.js first")
    result = subprocess.run([npx, "--yes", *args], cwd=work_dir, capture_output=True, text=True, encoding="utf-8")
    if result.returncode != 0:
        sys.exit(f"{args[0]} failed:\n{result.stdout}{result.stderr}")


def generate_icon(png_path, svg):
    name = f"icon_{svg.stem}"
    width, height, rows, _ = png.Reader(filename=str(png_path)).asRGBA8()
    # Chỉ giữ kênh alpha, màu do LVGL tô lúc vẽ
    lines = ["    " + " ".join(f"0x{alpha:02x}," for alpha in row[3::4]) for row in rows]
    source = SOURCE.format(svg=svg.name, name=name, rows="\n".join(lines), width=width, height=height)
    write_if_changed(ICON_DIR / f"{name}.c", source)
    return f"LV_IMAGE_DECLARE({name});   /**< {width}x{height} */"


def main():
    svgs = sorted(ICON_DIR.glob("*.svg"))

    with tempfile.TemporaryDirectory() as temp:
        work_dir = Path(temp)
        for svg in svgs:
            shutil.copy(svg, work_dir)
        (work_dir / "png").mkdir()
        run_npx(work_dir, SHARP_CLI, "-i", *[svg.name for svg in svgs], "-f", "png", "-o", "png")
        declarations = [generate_icon(work_dir / "png" / f"{svg.stem}.png", svg) for svg in svgs]

    write_if_changed(ICON_DIR / "icons.h", HEADER.format(declarations="\n".join(declarations)))
    print(f"done: {len(svgs)} icons")


if __name__ == "__main__":
    main()
