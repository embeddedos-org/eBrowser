"""
tests/unit/test_release_files.py — Checks on the files that build a release
SPDX-License-Identifier: MIT  Copyright (c) 2026 EmbeddedOS Foundation

The release workflow only runs when a version tag is pushed, so a mistake in
these files is not seen by the checks of a pull request.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WORKFLOW = ROOT / ".github" / "workflows" / "release.yml"
DOCKERFILE = ROOT / "enterprise" / "docker" / "Dockerfile"

# A backtick at the end of a line and "$env:" only mean something in PowerShell.
POWERSHELL_RE = re.compile(r"`\s*$|\$env:", re.MULTILINE)


def workflow_steps(text):
    """Return (job, step name, step text) for each step of a workflow.

    Written without a YAML library, because CI installs only pytest.
    """
    steps = []
    job = None
    for block in re.split(r"^(?=  [\w-]+:\s*$|      - )", text, flags=re.MULTILINE):
        header = re.match(r"  ([\w-]+):\s*$", block, re.MULTILINE)
        if header:
            job = header.group(1)
        if block.startswith("      - "):
            name = re.match(r"      - name: (.+)", block)
            steps.append((job, name.group(1).strip() if name else "(no name)", block))
    return steps


class TestWorkflowSteps(unittest.TestCase):
    def test_steps_without_a_name_are_returned_too(self):
        text = "jobs:\n  build:\n    steps:\n      - run: one\n      - name: Two\n        run: two\n"
        self.assertEqual([(job, name) for job, name, _ in workflow_steps(text)],
                         [("build", "(no name)"), ("build", "Two")])


class TestReleaseWorkflow(unittest.TestCase):
    def setUp(self):
        self.steps = workflow_steps(WORKFLOW.read_text(encoding="utf-8"))

    def test_powershell_is_only_used_in_powershell_steps(self):
        wrong = [f"{job}: {name}" for job, name, text in self.steps
                 if POWERSHELL_RE.search(text) and "shell: pwsh" not in text]
        self.assertEqual(wrong, [])

    def test_each_platform_has_one_build_step(self):
        for job in ("build-linux", "build-windows", "build-macos-arm64"):
            with self.subTest(job=job):
                builds = [name for j, name, text in self.steps
                          if j == job and "cmake --build" in text]
                self.assertEqual(builds, ["Build Release"])


class TestDockerfile(unittest.TestCase):
    def setUp(self):
        self.copies = [line for line in DOCKERFILE.read_text(encoding="utf-8").splitlines()
                       if line.startswith("COPY ")]

    def test_copy_has_no_shell_syntax(self):
        # COPY is not run by a shell: "2>/dev/null || true" are taken as file names.
        wrong = [line for line in self.copies if re.search(r"[|&;<>]", line)]
        self.assertEqual(wrong, [])

    def test_browser_is_copied_from_where_cmake_builds_it(self):
        # port/CMakeLists.txt defines the eBrowser program, so it is in build/port.
        self.assertIn("COPY --from=builder /build/build/port/eBrowser ./ebrowser", self.copies)


if __name__ == "__main__":
    unittest.main()
