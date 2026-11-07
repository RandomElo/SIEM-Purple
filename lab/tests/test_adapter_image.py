"""Static checks on the web log adapter: an nginx reverse proxy that fronts an
external vulnerable image (DVWA, Juice Shop, ...) and writes its access log, in
the format the SIEM parses, to the shared volume. Checks the config without
building the image.
"""

import unittest

from tests.shimlib import LAB_DIR

ADAPTER = LAB_DIR / "adapter"
TEMPLATE = ADAPTER / "default.conf.template"
DOCKERFILE = ADAPTER / "Dockerfile"


class TestAdapterImage(unittest.TestCase):
    def test_logs_combined_format_to_the_shared_siem_path(self):
        conf = TEMPLATE.read_text(encoding="utf-8")
        self.assertIn("/var/log/lab/web/access.log", conf)
        self.assertIn("lab_combined", conf)

    def test_log_format_adds_millisecond_timestamp_and_request_body(self):
        # $time_local alone only has a 1-second resolution (contracts/lab.md);
        # $request_body is what makes a POST payload visible at all (nginx's
        # stock "combined" format never logs it).
        conf = TEMPLATE.read_text(encoding="utf-8")
        self.assertIn("log_format lab_combined", conf)
        self.assertIn("$msec", conf)
        self.assertIn("$request_body", conf)

    def test_proxies_to_the_upstream_given_by_the_environment(self):
        conf = TEMPLATE.read_text(encoding="utf-8")
        self.assertIn("proxy_pass", conf)
        self.assertIn("${UPSTREAM_HOST}", conf)
        self.assertIn("${UPSTREAM_PORT}", conf)

    def test_dockerfile_builds_on_nginx(self):
        dockerfile = DOCKERFILE.read_text(encoding="utf-8")
        self.assertIn("nginx", dockerfile)


if __name__ == "__main__":
    unittest.main()
