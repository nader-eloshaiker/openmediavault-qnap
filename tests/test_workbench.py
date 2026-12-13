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


if __name__ == "__main__":
    unittest.main()
