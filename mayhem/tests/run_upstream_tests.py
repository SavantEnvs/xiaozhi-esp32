"""Run upstream's host test suite (scripts/tests, as .github/workflows/build.yml does with
`python -m unittest discover -s scripts/tests -v`) and print one machine-readable line per
test plus a final count line for mayhem/test.sh:

    UT <PASS|FAIL|SKIP> <test id> [reason]
    UT-SUMMARY passed=<n> failed=<n> skipped=<n>

Errors count as failures, unexpected successes as failures, expected failures as passes.
A class-level skip (setUpClass raising SkipTest) is reported as one SKIP line, as unittest does.
No test is excluded here; the only skip is upstream's own:
  - test_ota_url.UrlTests: needs ESP-IDF's components/http_parser ($IDF_PATH); ESP-IDF is not
    in the image (the firmware build is idf.py-only).
"""

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


class Result(unittest.TextTestResult):
    def __init__(self, *a, **k):
        super().__init__(*a, **k)
        self.lines = []
        self.n = {"passed": 0, "failed": 0, "skipped": 0}

    def _rec(self, kind, test, extra=""):
        key = {"PASS": "passed", "FAIL": "failed", "SKIP": "skipped"}[kind]
        self.n[key] += 1
        self.lines.append(f"UT {kind} {test.id() if hasattr(test, 'id') else test} {extra}".rstrip())

    def addSuccess(self, test):
        super().addSuccess(test)
        self._rec("PASS", test)

    def addFailure(self, test, err):
        super().addFailure(test, err)
        self._rec("FAIL", test)

    def addError(self, test, err):
        super().addError(test, err)
        self._rec("FAIL", test, "(error)")

    def addSkip(self, test, reason):
        super().addSkip(test, reason)
        self._rec("SKIP", test, f"({reason})")

    def addExpectedFailure(self, test, err):
        super().addExpectedFailure(test, err)
        self._rec("PASS", test, "(expected failure)")

    def addUnexpectedSuccess(self, test):
        super().addUnexpectedSuccess(test)
        self._rec("FAIL", test, "(unexpected success)")

    def addSubTest(self, test, subtest, err):
        super().addSubTest(test, subtest, err)
        if err is not None:
            self._rec("FAIL", subtest)


def main():
    suite = unittest.defaultTestLoader.discover(str(ROOT / "scripts/tests"), top_level_dir=str(ROOT / "scripts/tests"))
    runner = unittest.TextTestRunner(stream=sys.stderr, verbosity=2, resultclass=Result)
    result = runner.run(suite)
    sys.stdout.flush()
    for line in result.lines:
        print(line)
    n = result.n
    print(f"UT-SUMMARY passed={n['passed']} failed={n['failed']} skipped={n['skipped']}")
    return 0 if n["failed"] == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
