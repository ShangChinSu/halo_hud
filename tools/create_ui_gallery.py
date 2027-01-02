#!/usr/bin/env python3

import html
import shutil
import sys
from pathlib import Path


def main():
    source_dir = Path(sys.argv[1] if len(sys.argv) > 1 else "build/ui-snapshots/png")
    firmware_dir = Path(sys.argv[2]) if len(sys.argv) > 2 else None
    png_files = sorted(source_dir.glob("*.png"))
    if not png_files:
        raise SystemExit(f"No PNG snapshots found in {source_dir}")

    firmware_links = []
    if firmware_dir and firmware_dir.is_dir():
        published_firmware_dir = source_dir / "firmware"
        shutil.copytree(firmware_dir, published_firmware_dir, dirs_exist_ok=True)
        merged_bins = sorted(published_firmware_dir.glob("*/*-merged.bin"))
        for merged_bin in merged_bins:
            relative_path = merged_bin.relative_to(source_dir).as_posix()
            environment_name = merged_bin.parent.name
            firmware_links.append(
                f'<li><a href="{html.escape(relative_path)}" download>{html.escape(environment_name)} merged firmware (.bin)</a></li>'
            )

    cards = []
    for png in png_files:
        title = html.escape(png.stem.replace("-", " ").title())
        cards.append(
            f"""
            <article class="card">
                <h2>{title}</h2>
                <img src="{html.escape(png.name)}" alt="{title} UI snapshot">
            </article>
            """
        )

    document = f"""<!doctype html>
<html lang="en">
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Halo HUD UI Snapshots</title>
    <style>
        :root {{
            color-scheme: dark;
            font-family: system-ui, sans-serif;
        }}
        body {{
            margin: 0 auto;
            max-width: 1100px;
            padding: 24px;
            background: #101418;
            color: #f4f7f8;
        }}
        h1 {{ margin-bottom: 8px; }}
        .grid {{
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(260px, 1fr));
            gap: 20px;
        }}
        .card {{
            padding: 16px;
            border: 1px solid #394047;
            border-radius: 10px;
            background: #192027;
        }}
        .card h2 {{
            font-size: 16px;
            margin: 0 0 12px;
        }}
        .firmware {{
            margin: 20px 0;
            padding: 16px;
            border: 1px solid #394047;
            border-radius: 10px;
            background: #192027;
        }}
        .firmware h2 {{
            font-size: 16px;
            margin: 0 0 8px;
        }}
        .firmware ul {{
            margin: 8px 0 0;
            padding-left: 20px;
        }}
        .firmware a {{
            color: #73b3ff;
        }}
        img {{
            display: block;
            width: 240px;
            max-width: 100%;
            height: auto;
            margin: 0 auto;
            image-rendering: pixelated;
            clip-path: circle(50% at 50% 50%);
        }}
    </style>
</head>
<body>
    <h1>Halo HUD UI Snapshots</h1>
    <p>240 x 240 circular halo headless rendering results.</p>
    {f'''<section class="firmware">
        <h2>Firmware downloads</h2>
        <ul>
            {''.join(firmware_links)}
        </ul>
    </section>''' if firmware_links else ''}
    <main class="grid">
        {''.join(cards)}
    </main>
</body>
</html>
"""
    (source_dir / "index.html").write_text(document, encoding="utf-8")
    print(source_dir / "index.html")


if __name__ == "__main__":
    main()
