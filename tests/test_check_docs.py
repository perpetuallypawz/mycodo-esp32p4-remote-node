"""Offline fixtures. No repository writes, network, or compiler required."""

from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import check_docs as check

BASE, HEAD, FORK = "a" * 40, "b" * 40, "c" * 40
ENTRY = "## 2026-12-18 — Status\n\n- Explain the new status.\n"
DOCS = {check.NEXT: ("Old", "Review the status."), check.LOG: ("", ENTRY)}


def codes(paths, docs):
    return [code for _, code, _ in check.evaluate(set(paths), docs)[1]]


class Rules(unittest.TestCase):
    def test_documented_source(self):
        self.assertEqual(check.evaluate({"main/main.c"}, DOCS), ("No omissions detected", []))

    def test_no_docs(self):
        self.assertEqual(codes(["main/main.c"], {}), ["D01", "D02"])

    def test_only_log(self):
        self.assertEqual(codes(["main/main.c"], {check.LOG: ("", ENTRY)}), ["D01"])

    def test_only_next(self):
        self.assertEqual(codes(["main/main.c"], {check.NEXT: ("", "Plan")}), ["D02"])

    def test_build_inputs(self):
        for name in ("CMakeLists.txt", "main/CMakeLists.txt", "idf_component.yml",
                     "main/idf_component.yml", "main/Kconfig.projbuild", "dependencies.lock",
                     "config/example_config.json", "partitions.csv", "sdkconfig.defaults",
                     "sdkconfig.defaults.esp32p4"):
            with self.subTest(name=name):
                self.assertEqual(codes([name], DOCS), ["D04"])
                self.assertEqual(codes([name], {**DOCS, check.BUILD: ("", "Build")}), [])

    def test_mqtt_refactor(self):
        self.assertEqual(codes(["main/mqtt_manager.c"], DOCS), ["D05", "D06"])
        for design in check.DESIGN:
            docs = {**DOCS, design: ("", "Design"), check.TOPICS: ("", "New topic")}
            self.assertEqual(codes(["main/mqtt_manager.h"], docs), [])

    def test_nested_source_and_interfaces(self):
        for path in ("main/sub/fan_manager.c", "main/app_state.c", "main/sub/type.h"):
            self.assertEqual(codes([path], DOCS), ["D06"])

    def test_neutral_paths(self):
        for name in ("docs/NEXT_STEPS.md", "config/mqtt_topics.md", "README.md",
                     "tests/mqtt_session_test.c", "tests/host_stubs/sdkconfig.h",
                     ".github/workflows/host-tests.yml", "tools/check_docs.py"):
            self.assertEqual(check.evaluate({name}, {}), ("Out of scope", []))

    def test_whitespace_is_not_an_update(self):
        docs = {check.NEXT: ("Next item", " Next\titem \n"), check.LOG: (ENTRY, ENTRY + "\n"),
                check.BUILD: ("Build", "Build  ")}
        self.assertEqual(codes(["sdkconfig.defaults"], docs), ["D01", "D02", "D04"])

    def test_deleting_or_emptying_docs(self):
        docs = {check.NEXT: ("Next", ""), check.LOG: (ENTRY, " \n")}
        self.assertEqual(codes(["main/main.c"], docs), ["D01", "D02"])

    def test_invalid_or_incomplete_entry(self):
        for change in ("## 2026-02-30\n- Invalid date", "## 2026-12-18\n-   ",
                       "New line only", "## 2026-12-18\n## Other\n- Unrelated"):
            self.assertEqual(codes(["main/main.c"], {**DOCS, check.LOG: ("", change)}), ["D03"])

    def test_same_date_entries(self):
        for title in ("Status", "Another change"):
            new = f"## 2026-12-18 — {title}\n- Handle reconnection.\n"
            self.assertTrue(check.dated_entry(ENTRY, new + ENTRY))
            self.assertTrue(check.dated_entry(ENTRY, ENTRY + new))

    def test_editing_old_summary_is_not_new_entry(self):
        self.assertFalse(check.dated_entry(ENTRY, ENTRY + "- Another detail\n"))


def record(path, status="M"):
    # Git --raw -z --no-renames emits separate deletion and addition records.
    old = "000000" if status == "A" else "100644"
    new = "000000" if status == "D" else "100644"
    return f":{old} {new} {BASE} {HEAD} {status}\0".encode() + path + b"\0"


class History(unittest.TestCase):
    def test_two_commit_pr_with_firmware_then_docs(self):
        # Real offline fixture from PR #9. The final commit alone is docs-only.
        paths, docs = check.changes("210b63a796407296d2249f0b6a322c55f2350f17",
                                    "148876465c579416e0eacadeef692f4940efe57c")
        self.assertIn("main/sd_csv_bench.c", paths)
        self.assertIn(check.NEXT, docs)
        self.assertIn(check.LOG, docs)
        self.assertEqual(codes(paths, docs), ["D06"])


class Comparison(unittest.TestCase):
    def setUp(self):
        self.output = StringIO()
        self.temp = TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.summary = Path(self.temp.name) / "summary.md"
        # Keep Git's inherited environment intact, including empty Windows values.
        fake_os = SimpleNamespace(environ={"GITHUB_STEP_SUMMARY": str(self.summary)})
        self.enterContext(patch.object(check, "os", fake_os))
        self.git = self.enterContext(patch.object(check, "git"))
        self.raw = b""
        self.git.side_effect = self.fixture

    def fixture(self, command, *args):
        if command == "cat-file":
            if args[0] == "-t":
                return b"commit\n"
            return ENTRY.encode() if args[1] == HEAD else b""
        if command == "rev-parse":
            return b"false\n"
        if command == "merge-base":
            return FORK.encode()
        if command == "diff":
            return self.raw
        self.fail(command)

    def run_check(self, *args):
        with redirect_stdout(self.output):
            return check.main(args or [BASE, HEAD])

    def test_entire_range_includes_earlier_docs(self):
        self.raw = (record(b"docs/NEXT_STEPS.md", "A") + record(b"docs/CHANGELOG.md", "A")
                    + record(b"main/main.c"))
        self.assertEqual(self.run_check(), 0)
        self.git.assert_any_call("merge-base", "--all", BASE, HEAD)
        diff = next(c.args for c in self.git.call_args_list if c.args[0] == "diff")
        self.assertEqual(diff[-3:], (FORK, HEAD, "--"))
        self.assertIn("--no-renames", diff)
        self.assertIn("-z", diff)
        self.assertIn("No omissions detected", self.output.getvalue())

    def test_rename_out_of_scope_and_rename_docs_away(self):
        self.raw = (record(b"main/old.c", "D") + record(b"tests/old.c", "A")
                    + record(b"docs/NEXT_STEPS.md", "D") + record(b"docs/other.md", "A"))
        self.assertEqual(self.run_check(), 0)
        self.assertIn("::warning::D01", self.output.getvalue())

    def test_rename_into_scope_and_untrusted_paths(self):
        self.raw = (record(b"tests/former.c", "D")
                    + record(b"main/-odd %0A\t\n::error::$(echo x)<tag>\xff.c", "A"))
        self.assertEqual(self.run_check(), 0)
        self.assertIn("::warning::D02", self.output.getvalue())
        for output in (self.output.getvalue(), self.summary.read_text(encoding="utf-8")):
            self.assertNotIn("odd", output)
            self.assertNotIn("::error::", output)

    def test_warning_and_notice_do_not_fail(self):
        self.raw = record(b"main/mqtt_manager.c")
        self.assertEqual(self.run_check(), 0)
        self.assertIn("::notice::D05", self.output.getvalue())
        self.assertIn("D06", self.summary.read_text(encoding="utf-8"))

    def test_empty_diff(self):
        self.assertEqual(self.run_check(), 0)
        self.assertIn("Out of scope", self.output.getvalue())

    def test_invalid_arguments(self):
        for args in (("--help", HEAD), (BASE, "HEAD~1"), (BASE,), ("a" * 39, HEAD)):
            self.assertNotEqual(self.run_check(*args), 0)
        self.git.assert_not_called()

    def test_missing_head_or_base_and_no_common_history(self):
        for failure in (BASE, HEAD, "merge-base", "diff"):
            def fail_git(*args):
                if failure in args:
                    raise subprocess.CalledProcessError(1, "git")
                return self.fixture(*args)

            self.git.side_effect = fail_git
            self.assertNotEqual(self.run_check(), 0)
        self.assertNotIn("No omissions", self.output.getvalue())
        self.assertFalse(self.summary.exists())

    def test_non_commit_shallow_and_ambiguous_history(self):
        for command, value in (("cat-file", b"tree"), ("rev-parse", b"true"),
                               ("merge-base", b""), ("merge-base", (BASE + "\n" + HEAD).encode())):
            def override(*args):
                return value if args[0] == command else self.fixture(*args)

            self.git.side_effect = override
            self.assertNotEqual(self.run_check(), 0)
        self.assertNotIn("No omissions", self.output.getvalue())

    def test_truncated_diff(self):
        self.raw = record(b"main/main.c")[:-1]
        self.assertNotEqual(self.run_check(), 0)
        self.assertIn("Unable to evaluate", self.output.getvalue())

    def test_summary_failure_never_prints_success(self):
        self.summary.mkdir()
        self.assertNotEqual(self.run_check(), 0)
        self.assertNotIn("Out of scope", self.output.getvalue())
        self.assertIn("Unable to evaluate", self.output.getvalue())

    def test_symlink_cannot_supply_documentation(self):
        self.raw = (record(b"main/main.c") +
                    record(b"docs/NEXT_STEPS.md", "A").replace(b"100644", b"120000"))
        self.assertEqual(self.run_check(), 0)
        self.assertIn("::warning::D01", self.output.getvalue())

    def test_invalid_document_encoding(self):
        self.raw = record(b"main/main.c") + record(b"docs/NEXT_STEPS.md", "A")

        def invalid_blob(*args):
            if args[:2] == ("cat-file", "blob"):
                return b"\xff"
            return self.fixture(*args)

        self.git.side_effect = invalid_blob
        self.assertNotEqual(self.run_check(), 0)
        self.assertFalse(self.summary.exists())

    def test_summary_escapes_html(self):
        with redirect_stdout(self.output):
            check.report("Review suggested", [("notice", "D04", "<example> & text")])
        self.assertIn("&lt;example&gt; &amp; text", self.summary.read_text(encoding="utf-8"))

    def test_escaping(self):
        self.assertEqual(check.annotation("%\r\n::error::"), "%25%0D%0A::error::")


if __name__ == "__main__":
    unittest.main(verbosity=2)
