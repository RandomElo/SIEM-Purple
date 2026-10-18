"""Static check that mongoose is downloaded at build time, pinned by hash.

mongoose is not vendored in the repository (38k lines): CMake downloads the
two files of tag 7.23 and refuses them if their SHA-256 differs.
"""

import unittest

from tests.shimlib import LAB_DIR

BACKEND = LAB_DIR.parent / "backend"
THIRD_PARTY = BACKEND / "third_party"

HASHES = {
    "mongoose.c": "651d514ee52761c26af774d74e91346bf150c915120d967ec4332a69ea1600f5",
    "mongoose.h": "0ee23157099964b7ca1c7bf3e02b1b8250cbd7838a6938fed63726e720f70b0b",
}


class TestMongooseDownload(unittest.TestCase):
    def setUp(self):
        self.cmake = (THIRD_PARTY / "CMakeLists.txt").read_text(encoding="utf-8")

    def test_sources_are_not_vendored(self):
        for name in HASHES:
            self.assertFalse((THIRD_PARTY / "mongoose" / name).exists(), f"{name} is still vendored")

    def test_each_file_is_downloaded_from_the_pinned_tag(self):
        for name in HASHES:
            self.assertIn(f"cesanta/mongoose/7.23/{name}", self.cmake)

    def test_each_download_is_checked_against_its_hash(self):
        self.assertIn("EXPECTED_HASH SHA256=", self.cmake)
        for name, sha256 in HASHES.items():
            self.assertIn(sha256, self.cmake, f"no pinned hash for {name}")


if __name__ == "__main__":
    unittest.main()
