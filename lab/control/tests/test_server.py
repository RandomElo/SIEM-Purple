"""Boot the real HTTP server and hit it, to catch wiring/start errors."""

import json
import threading
import unittest
import urllib.request
from http.server import ThreadingHTTPServer

from control.server import make_handler, startup_urls


class FakeActions:
    def list_machines(self):
        return [{"name": "ssh_weak_password"}]

    def list_scenarios(self):
        return [{"name": "ssh_bruteforce", "description": "x"}]

    def list_status(self):
        return []

    def list_events(self):
        return []

    def deploy(self, name):
        return {"machine": name}

    def run_scenario(self, name):
        return {"scenario": name}


class TestStartupUrls(unittest.TestCase):
    def test_always_lists_localhost_with_the_port(self):
        urls = startup_urls("0.0.0.0", 8090)
        self.assertTrue(any("127.0.0.1:8090" in u for u in urls))

    def test_urls_are_well_formed_and_unique(self):
        urls = startup_urls("0.0.0.0", 9000)
        self.assertEqual(len(urls), len(set(urls)))
        for u in urls:
            self.assertTrue(u.startswith("http://") and u.endswith(":9000"))


class TestServerBoots(unittest.TestCase):
    def setUp(self):
        self.server = ThreadingHTTPServer(("127.0.0.1", 0), make_handler(FakeActions()))
        self.port = self.server.server_address[1]
        self.thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        self.thread.start()

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()

    def _get(self, path):
        with urllib.request.urlopen(f"http://127.0.0.1:{self.port}{path}") as r:
            return r.status, r.read()

    def test_serves_the_control_page(self):
        status, body = self._get("/")
        self.assertEqual(status, 200)
        self.assertIn(b"SIEM-Purple", body)

    def test_serves_the_machines_api(self):
        status, body = self._get("/api/machines")
        self.assertEqual(status, 200)
        self.assertEqual(json.loads(body)[0]["name"], "ssh_weak_password")

    def test_serves_the_scenarios_api(self):
        status, body = self._get("/api/scenarios")
        self.assertEqual(status, 200)
        self.assertEqual(json.loads(body)[0]["name"], "ssh_bruteforce")


if __name__ == "__main__":
    unittest.main()
