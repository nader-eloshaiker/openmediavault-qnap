"""tools/sitemap-lastmod.py: dates in the site's sitemap."""
import importlib.util
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

HERE = os.path.dirname(__file__)
spec = importlib.util.spec_from_file_location(
    "sitemap_lastmod", os.path.join(HERE, "..", "tools", "sitemap-lastmod.py"))
sm = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sm)

XML = """<urlset>
<url>
<loc>%s</loc>
</url>
<url>
<loc>%sguide/ts-877.html</loc>
</url>
<url>
<loc>%sgone.html</loc>
</url>
</urlset>""" % (sm.BASE, sm.BASE, sm.BASE)


class TestSitemapLastmod(unittest.TestCase):
    def test_source_of(self):
        with tempfile.TemporaryDirectory() as d:
            docs = Path(d)
            (docs / "guide").mkdir()
            (docs / "index.md").write_text("x")
            (docs / "guide" / "ts-877.md").write_text("x")
            self.assertEqual(sm.source_of(sm.BASE, docs), docs / "index.md")
            self.assertEqual(sm.source_of(sm.BASE + "guide/ts-877.html", docs),
                             docs / "guide" / "ts-877.md")
            self.assertIsNone(sm.source_of(sm.BASE + "gone.html", docs))
            self.assertIsNone(sm.source_of("https://example.org/a.html", docs))

    def test_add_lastmod(self):
        dates = {sm.BASE: "2026-12-01", sm.BASE + "guide/ts-877.html": "2026-12-17"}
        out = sm.add_lastmod(XML, dates.get)
        self.assertIn("<loc>%s</loc>\n<lastmod>2026-12-01</lastmod>\n</url>" % sm.BASE, out)
        self.assertIn("ts-877.html</loc>\n<lastmod>2026-12-17</lastmod>\n</url>", out)
        self.assertIn("gone.html</loc>\n</url>", out)
        # Run twice: no second date.
        self.assertEqual(sm.add_lastmod(out, dates.get), out)

    def test_real_repo_dates(self):
        docs = Path(HERE, "..", "docs")
        try:
            date = sm.commit_date(docs / "index.md")
        except (OSError, subprocess.CalledProcessError):
            # No git, no checkout, or git refuses it (a CI container
            # that runs as another user).
            self.skipTest("git cannot read this checkout")
        self.assertRegex(date, r"^\d{4}-\d{2}-\d{2}$")


if __name__ == "__main__":
    unittest.main()
