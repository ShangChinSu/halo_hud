#!/usr/bin/env python3

import html
import sys
from pathlib import Path


def main():
    source_dir = Path(sys.argv[1] if len(sys.argv) > 1 else "build/ui-snapshots/png")
    png_files = sorted(source_dir.glob("*.png"))
    if not png_files:
        raise SystemExit(f"No PNG snapshots found in {source_dir}")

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
        img {{
            display: block;
            width: 240px;
            max-width: 100%;
            height: auto;
            margin: 0 auto;
            image-rendering: pixelated;
        }}
    </style>
</head>
<body>
    <h1>Halo HUD UI Snapshots</h1>
    <p>240 x 240 circular halo headless rendering results.</p>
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
