# SPDX-License-Identifier: MIT
"""Regression: URLValidator.normalize() must preserve path case (RFC 3986)."""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from test_unit_core import URLValidator


class TestNormalizePathCase(unittest.TestCase):
    def setUp(self):
        self.v = URLValidator()

    def test_scheme_and_host_are_lowered(self):
        self.assertEqual(
            self.v.normalize("HTTPS://Example.COM/"),
            "https://example.com",
        )

    def test_path_case_is_preserved(self):
        result = self.v.normalize("https://Example.COM/Page/SubPage")
        self.assertEqual(result, "https://example.com/Page/SubPage")

    def test_query_case_is_preserved(self):
        result = self.v.normalize("https://host.com/path?Key=Value")
        self.assertEqual(result, "https://host.com/path?Key=Value")

    def test_trailing_slash_stripped(self):
        result = self.v.normalize("https://host.com/Page/")
        self.assertEqual(result, "https://host.com/Page")

    def test_no_path(self):
        result = self.v.normalize("https://EXAMPLE.COM")
        self.assertEqual(result, "https://example.com")


if __name__ == "__main__":
    unittest.main()
