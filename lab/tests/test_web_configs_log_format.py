"""Static checks that the static-file web targets (no adapter in front) also
log in the extended `lab_combined` format (contracts/lab.md): a 1-second
timestamp and no POST body would make several web attacks invisible.
"""

import unittest

from tests.shimlib import LAB_DIR

CONFIGS = {
    "web_dir_listing": LAB_DIR / "bank" / "web_dir_listing" / "default.conf",
    "web_verbose_errors": LAB_DIR / "bank" / "web_verbose_errors" / "default.conf",
}


class TestWebConfigsLogFormat(unittest.TestCase):
    def test_each_config_defines_and_uses_lab_combined(self):
        for name, path in CONFIGS.items():
            conf = path.read_text(encoding="utf-8")
            with self.subTest(target=name):
                self.assertIn("log_format lab_combined", conf)
                self.assertIn("$msec", conf)
                self.assertIn("$request_body", conf)
                self.assertIn("access_log /var/log/lab/web/access.log lab_combined;", conf)


if __name__ == "__main__":
    unittest.main()
