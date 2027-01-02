"""Static checks of the workbench YAML (no PyYAML needed)."""
import glob
import os
import re
import unittest

ROOT = os.path.join(os.path.dirname(__file__), "..", "usr", "share",
                    "openmediavault", "workbench")


class TestWorkbenchText(unittest.TestCase):
    def test_no_colon_space_in_unquoted_strings(self):
        """OMV writes _("...") values without YAML quotes, so ": " inside
        the text makes the file invalid and the page does not load."""
        bad = []
        for path in glob.glob(os.path.join(ROOT, "**", "*.yaml"),
                              recursive=True):
            with open(path, encoding="utf-8") as f:
                for n, line in enumerate(f, 1):
                    m = re.match(r'^\s*(- )?[A-Za-z]+: (_\(".*"\))\s*$', line)
                    if m and ": " in m.group(2):
                        bad.append("%s:%d" % (os.path.relpath(path, ROOT), n))
        self.assertEqual(bad, [])


DASHBOARD = os.path.join(ROOT, "dashboard.d")
QNAPD = os.path.join(os.path.dirname(__file__), "..", "usr", "sbin", "qnapd")


class TestDashboardWidgets(unittest.TestCase):
    def widgets(self):
        for path in sorted(glob.glob(os.path.join(DASHBOARD, "*.yaml"))):
            with open(path, encoding="utf-8") as f:
                yield os.path.basename(path), f.read()

    def test_ids_are_unique(self):
        ids = [re.search(r"^  id: (\S+)$", text, re.M).group(1)
               for _, text in self.widgets()]
        self.assertEqual(len(ids), len(set(ids)))

    def test_data_comes_from_data_source(self):
        """OMV 8.10.0 deprecated chart.request and grid/datatable.store;
        debian/control needs >= 8.10.0 for dataSource and livechart."""
        for name, text in self.widgets():
            with self.subTest(name):
                self.assertNotRegex(text, r"(?m)^    (request|store):")
                if "type: rrd" not in text:
                    self.assertEqual(text.count("\n  dataSource:\n"), 1)
        with open(os.path.join(ROOT, "..", "..", "..", "..", "debian",
                               "control"), encoding="utf-8") as f:
            self.assertIn("openmediavault (>= 8.10.0)", f.read())

    def test_gauge_props_exist_in_qnapd(self):
        """Every getGauges prop a widget reads is a key qnapd writes."""
        with open(QNAPD, encoding="utf-8") as f:
            src = f.read()
        keys = set(re.findall(r'"(\w+)"', re.search(
            r"values = dict\.fromkeys\((.*?)\)\n", src).group(1)))
        keys |= set(re.findall(r'"(\w+)"', re.search(
            r"^SOURCES = (.*)$", src, re.M).group(1)))
        for name, text in self.widgets():
            if "method: getGauges" not in text:
                continue
            with self.subTest(name):
                for prop in re.findall(r"prop: (\w+)", text):
                    self.assertIn(prop, keys)


if __name__ == "__main__":
    unittest.main()
