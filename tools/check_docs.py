"""Advisory documentation check for a complete GitHub pull request."""

from collections import Counter
from datetime import date
from html import escape
import os
import re
import subprocess
import sys

NEXT = "docs/NEXT_STEPS.md"
LOG = "docs/CHANGELOG.md"
BUILD = "docs/BUILD_AND_FLASH_NOTES.md"
TOPICS = "config/mqtt_topics.md"
DESIGN = ("docs/ARCHITECTURE.md", "docs/DECISIONS.md")
DOCUMENTS = {NEXT, LOG, BUILD, TOPICS, *DESIGN}
SHA = re.compile(r"[0-9a-f]{40}")


def git(*args):
    # Never forward PR-controlled filenames or Git diagnostics to Actions.
    return subprocess.run(
        ["git", "--no-replace-objects", *args], check=True, capture_output=True
    ).stdout


def blob(mode, oid):
    if mode not in (b"100644", b"100755"):
        return ""  # Missing files, symlinks and submodules cannot supply documentation.
    identity = oid.decode("ascii")
    if not SHA.fullmatch(identity):
        raise ValueError("Invalid blob identifier")
    return git("cat-file", "blob", identity).decode("utf-8-sig")


def changes(base, head):
    if not all(SHA.fullmatch(value) for value in (base, head)):
        raise ValueError("Invalid SHA")
    for value in (base, head):
        if git("cat-file", "-t", value).strip() != b"commit":
            raise ValueError("Expected a commit")
    if git("rev-parse", "--is-shallow-repository").strip() != b"false":
        raise ValueError("Full history required")
    ancestor = git("merge-base", "--all", base, head).decode("ascii").strip()
    if not SHA.fullmatch(ancestor):
        raise ValueError("Expected one merge base")

    # Disabling rename detection includes both sides, even across scope boundaries.
    raw = git("diff", "--raw", "-z", "--no-abbrev", "--no-renames",
              "--no-ext-diff", "--no-textconv", "--ignore-submodules=none",
              ancestor, head, "--")
    fields = raw.split(b"\0")
    if fields.pop() or len(fields) % 2:
        raise ValueError("Incomplete Git diff")
    paths, docs = set(), {}
    for index in range(0, len(fields), 2):
        old_mode, new_mode, old_id, new_id, status = fields[index].split()
        if (status not in (b"A", b"D", b"M", b"T") or not fields[index + 1]
                or not re.fullmatch(rb":[0-7]{6}", old_mode)
                or not re.fullmatch(rb"[0-7]{6}", new_mode)):
            raise ValueError("Unexpected Git diff record")
        path = fields[index + 1].decode("utf-8", "surrogateescape")
        paths.add(path)
        if path in DOCUMENTS:
            docs[path] = (blob(old_mode[1:], old_id), blob(new_mode, new_id))
    return paths, docs


def compact(text):
    return "".join(text.split())


def dated_entry(before, after):
    """Look for a new dated heading with a new summary in that same section."""
    def headings(text):
        return Counter(compact(line) for line in text.splitlines() if re.match(r"^##\s", line))

    added = headings(after) - headings(before)
    previous = {compact(line) for line in before.splitlines()}
    candidate = False
    for line in after.splitlines():
        if re.match(r"^#{1,2}\s", line):
            candidate = False
            if not added[compact(line)]:
                continue
            match = re.match(r"^##\s+([0-9]{4}-[0-9]{2}-[0-9]{2})(?=\s|:|$)", line)
            if match:
                try:
                    date.fromisoformat(match[1])
                    candidate = True
                except ValueError:
                    pass
        elif (candidate and not line.lstrip().startswith("#") and compact(line) not in previous
              and any(char.isalnum() for char in line)):
            return True
    return False


def evaluate(paths, docs):
    build = {p for p in paths if p.rsplit("/", 1)[-1] in ("CMakeLists.txt", "idf_component.yml")
             or p.startswith(("main/Kconfig", "sdkconfig.defaults"))
             or p in {"dependencies.lock", "partitions.csv", "config/example_config.json"}}
    source = {p for p in paths if p.startswith("main/") and p.endswith((".c", ".h"))}
    if not (build or source):
        return "Out of scope", []

    updated = {p for p, (old, new) in docs.items() if compact(new) and compact(old) != compact(new)}
    findings = []
    if NEXT not in updated:
        findings.append(("warning", "D01", f"Update {NEXT} with the next checkpoint."))
    if LOG not in updated:
        findings.append(("warning", "D02", f"Update {LOG} with the change."))
    elif not dated_entry(*docs[LOG]):
        findings.append(("warning", "D03", "Check the new ## YYYY-MM-DD heading and summary."))
    if build and BUILD not in updated:
        findings.append(("notice", "D04", f"Check whether build or setup changes affect {BUILD}."))
    if any("mqtt" in p.rsplit("/", 1)[-1].lower() for p in source) and TOPICS not in updated:
        findings.append(("notice", "D05", f"Check whether MQTT behavior affects {TOPICS}."))
    if (any(p.endswith(("_manager.c", ".h", "/app_state.c")) for p in source)
            and not updated.intersection(DESIGN)):
        findings.append(("notice", "D06", "Review architecture and decisions if interfaces changed."))

    return ("Review suggested" if findings else "No omissions detected"), findings


def annotation(text):
    return text.replace("%", "%25").replace("\r", "%0D").replace("\n", "%0A")


def report(result, findings):
    # Only fixed messages reach the log and summary. Never render diff text.
    lines = ["### Documentation consistency", "", result, ""]
    for level, code, message in findings:
        print(f"::{level}::{annotation(code + ' ' + message)}")
        lines.append(f"- **{code}** {message}")
    if summary := os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(summary, "a", encoding="utf-8") as output:
            output.write(escape("\n".join(lines)) + "\n")
    print(result)


def main(args):
    try:
        if len(args) != 2:
            raise ValueError("Expected base and head")
        result, findings = evaluate(*changes(*args))
        report(result, findings)
    except subprocess.CalledProcessError as error:
        # Show the failed operation, without echoing arguments or Git stderr.
        operation = error.cmd[2] if isinstance(error.cmd, list) else "command"
        print(f"::error::Unable to evaluate documentation. Git {annotation(operation)} failed.")
        return 1
    except (OSError, ValueError):
        print("::error::Unable to evaluate documentation. Check the SHAs, history, UTF-8 files and summary path.")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
