#!/usr/bin/env python3
"""Copy the charts of a load performance report into SVG files that README.md can show.

Usage: script/performance/extract_charts.py [report.html]

Default report: performance/osx_load_perf_report.html. Writes <os>_load_time.svg and
<os>_load_memory.svg next to the report. Run it after the perf_report target.
"""
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
CHARTS = {"Load time vs file size": "load_time", "Memory vs file size": "load_memory"}
WIDTH, HEIGHT, TOP, BOTTOM = 640, 360, 32, 32  # chart size, plus space for the title and legend

# The report's light theme (CSS in test/perf/PerfReport.cpp). Fixed colours and a solid background,
# so the image is readable on light and dark pages.
STYLE = """text{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif}
.title{fill:#0b0b0b;font-size:15px;font-weight:600}.legend{fill:#52514e;font-size:12px}
.grid{stroke:#e2e1dc}.axis{stroke:#8a8984}.tick{fill:#8a8984;font-size:11px}.axis-label{fill:#52514e;font-size:12px}
.hit{fill:none}.dot{stroke:#fcfcfb;stroke-width:2}.s1{fill:#2a78d6}.s2{fill:#eb6834}"""


def main() -> int:
    report = Path(sys.argv[1]) if len(sys.argv) > 1 else REPO / "performance/osx_load_perf_report.html"
    html = report.read_text(encoding="utf-8")
    prefix = report.name.split("_")[0]
    for title, name in CHARTS.items():
        match = re.search(rf'<svg [^>]*aria-label="{re.escape(title)}">(.*?)</svg>', html, re.S)
        if not match:
            print(f"{report}: chart '{title}' not found", file=sys.stderr)
            return 1
        y = TOP + HEIGHT + 16
        svg = (
            f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {WIDTH} {TOP + HEIGHT + BOTTOM}" '
            f'width="{WIDTH}" height="{TOP + HEIGHT + BOTTOM}" role="img" aria-label="{title}">\n'
            f"<style>{STYLE}</style>\n"
            f'<rect width="100%" height="100%" rx="8" fill="#fcfcfb"/>\n'
            f'<text class="title" x="16" y="24">{title}</text>\n'
            f'<g transform="translate(0 {TOP})">{match.group(1)}</g>\n'
            f'<circle class="s1" cx="78" cy="{y - 4}" r="5"/><text class="legend" x="90" y="{y}">Small files (&lt; 1 GB)</text>\n'
            f'<circle class="s2" cx="228" cy="{y - 4}" r="5"/><text class="legend" x="240" y="{y}">Large files (≥ 1 GB)</text>\n'
            "</svg>\n"
        )
        out = report.with_name(f"{prefix}_{name}.svg")
        out.write_text(svg, encoding="utf-8")
        print(f"wrote {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
