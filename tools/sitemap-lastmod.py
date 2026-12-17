#!/usr/bin/env python3
"""Add <lastmod> dates to the sitemap that jekyll-sitemap writes.

Each page gets the date of the last commit that changed its Markdown
source, so search engines can see which pages changed. A page whose
source is not found keeps no date.

Usage: sitemap-lastmod.py SITEMAP DOCS_DIR
"""

import re
import subprocess
import sys
from pathlib import Path

BASE = "https://nader-eloshaiker.github.io/openmediavault-qnap/"


def source_of(loc, docs):
    """The Markdown file in docs that makes the page at loc, or None."""
    if not loc.startswith(BASE):
        return None
    rel = loc[len(BASE):]
    if rel == "" or rel.endswith("/"):
        rel += "index.html"
    if not rel.endswith(".html"):
        return None
    md = docs / (rel[: -len(".html")] + ".md")
    return md if md.is_file() else None


def commit_date(path):
    """The date (YYYY-MM-DD) of the last commit that changed path."""
    out = subprocess.run(
        ["git", "log", "-1", "--format=%cs", "--", str(path)],
        check=True, capture_output=True, text=True,
    ).stdout.strip()
    return out or None


def add_lastmod(xml, date_of):
    """Put a <lastmod> after each <loc> that has none; date_of(loc) gives it."""
    def one(m):
        if "<lastmod>" in m.group(0):
            return m.group(0)
        date = date_of(m.group(2))
        if not date:
            return m.group(0)
        return "%s\n<lastmod>%s</lastmod>%s" % (m.group(1), date, m.group(3))
    return re.sub(r"(<loc>([^<]+)</loc>)((?:(?!</url>).)*</url>)", one, xml, flags=re.S)


def main(argv):
    sitemap, docs = Path(argv[1]), Path(argv[2])

    def date_of(loc):
        src = source_of(loc, docs)
        return commit_date(src) if src else None

    sitemap.write_text(add_lastmod(sitemap.read_text(), date_of))
    print(sitemap.read_text())


if __name__ == "__main__":
    main(sys.argv)
