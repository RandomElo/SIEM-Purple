"""Static check that the shared docker-compose.yml starts the dashboard.

The frontend service sat behind a `frontend` profile until frontend/ held a
Vite project; it now starts with `docker compose up` like the SIEM.
"""

import re
import unittest

from tests.shimlib import LAB_DIR

COMPOSE = LAB_DIR.parent / "docker-compose.yml"
FRONTEND_PACKAGE = LAB_DIR.parent / "frontend" / "package.json"


def service_block(text: str, name: str) -> str:
    match = re.search(rf"(?ms)^  {name}:\n(.*?)(?=^  \S|^\S|\Z)", text)
    if match is None:
        raise AssertionError(f"no {name} service in docker-compose.yml")
    return match.group(1)


class TestComposeFrontend(unittest.TestCase):
    def test_frontend_project_exists(self):
        self.assertTrue(FRONTEND_PACKAGE.exists(), "frontend/package.json is missing")

    def test_frontend_service_has_no_profile(self):
        block = service_block(COMPOSE.read_text(encoding="utf-8"), "frontend")
        self.assertNotIn("profiles:", block)

    def test_frontend_service_points_at_the_api(self):
        block = service_block(COMPOSE.read_text(encoding="utf-8"), "frontend")
        self.assertIn("VITE_API_URL: http://localhost:8080", block)
        self.assertIn('"5173:5173"', block)

    def test_api_is_published_on_host_loopback_only(self):
        # contracts/api.md: no authentication, so the API stays on the machine.
        block = service_block(COMPOSE.read_text(encoding="utf-8"), "siem")
        self.assertIn('"127.0.0.1:8080:8080"', block)

    def test_frontend_service_forwards_mock_switch(self):
        # `VITE_USE_MOCKS=true make up` runs the dashboard without the backend.
        block = service_block(COMPOSE.read_text(encoding="utf-8"), "frontend")
        self.assertIn("VITE_USE_MOCKS: ${VITE_USE_MOCKS:-false}", block)


if __name__ == "__main__":
    unittest.main()
