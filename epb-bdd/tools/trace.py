"""Builds reports/traceability.md from the @REQ tags and behave's JUnit results."""
import platform
import re
import subprocess
import sys
from datetime import datetime
from pathlib import Path
from xml.etree import ElementTree

ROOT = Path(__file__).resolve().parent.parent
BULLETS = {1: 3, 2: 2, 3: 2, 4: 4, 5: 4, 6: 3, 7: 3}    # requirements per user story in the brief
TARGETS = [p.name for p in sorted((ROOT / "reports").glob("*")) if p.is_dir()]    # one column per results folder


def scenarios():
    """Yields (requirement id, scenario title, feature file) from the @REQ tags."""
    for feature in sorted((ROOT / "features").glob("*.feature")):
        tags = []
        for line in map(str.strip, feature.read_text(encoding="utf-8").splitlines()):
            if line.startswith("@"):
                tags = re.findall(r"@REQ-([\d.]+)", line)
            elif line.startswith("Scenario"):
                for tag in tags:
                    yield tag, line.split(":", 1)[1].strip(), feature.name
                tags = []


def results(target):
    """Maps (feature, scenario name) to behave's status from its JUnit files."""
    found = {}
    for xml in (ROOT / "reports" / target).glob("TESTS-*.xml"):
        for case in ElementTree.parse(xml).getroot().iter("testcase"):
            found[xml.stem.removeprefix("TESTS-"), case.get("name")] = case.get("status")
    return found


def status(title, feature, found):
    # An outline title holds <placeholders>; behave reports one case per example row.
    pattern = re.compile(re.sub(r"<\w+>", ".+", re.escape(title).replace(r"\<", "<").replace(r"\>", ">")) + r"( -- @.*)?")
    hits = {state for (file, name), state in found.items()
            if file == Path(feature).stem and pattern.fullmatch(name)}
    if not hits:
        return "not run"
    if hits == {"passed"}:
        return "pass"
    # A skipped scenario verified nothing, so it is named and still fails the report.
    return "skipped" if hits <= {"passed", "skipped"} else "FAIL"


def recorded(target):
    stamps = [ElementTree.parse(xml).getroot().get("timestamp", "")
              for xml in (ROOT / "reports" / target).glob("TESTS-*.xml")]
    return max(stamps, default="")[:10] or "date unknown"


def record():
    """The test record: what was tested, when, by whom and on what."""
    def git(*args):
        done = subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True, check=False)
        return done.stdout.strip()

    import behave
    changed = " plus uncommitted changes" if git("status", "--porcelain", "--", ".", ":!reports") else ""
    return [f"- Software under test: commit {git('rev-parse', '--short', 'HEAD') or 'unknown'}{changed}",
            f"- Date: {datetime.now().astimezone():%Y-%m-%d %H:%M %z}",
            f"- Tester: {git('config', 'user.name') or 'unknown'}",
            f"- Environment: Python {platform.python_version()}, behave {behave.__version__}, {platform.platform()}",
            "- Results read: " + ", ".join(f"{target} ({recorded(target)})" for target in TARGETS),
            "- Test cases: `features/*.feature`. Anomalies and limitations: `README.md`."]


def main():
    if not TARGETS:
        sys.exit("No results under reports/. Run: behave --junit --junit-directory reports/fake")
    rows = sorted(scenarios(), key=lambda row: [int(n) for n in row[0].split(".")])
    found = {target: results(target) for target in TARGETS}
    expected = {f"{story}.{n}" for story, count in BULLETS.items() for n in range(1, count + 1)}
    missing = sorted(expected - {row[0] for row in rows})
    unknown = sorted({row[0] for row in rows} - expected)

    lines = ["# Requirement traceability", "", *record(), "",
             f"{len(expected) - len(missing)} of {len(expected)} requirements have a scenario.", "",
             "| Req | Scenario | Feature | " + " | ".join(TARGETS) + " |",
             "|---|---|---|" + "---|" * len(TARGETS)]
    bad = bool(missing or unknown)
    for req, title, feature in rows:
        cells = [status(title, feature, found[target]) for target in TARGETS]
        bad |= any(cell != "pass" for cell in cells)
        lines.append(f"| {req} | {title} | {feature} | " + " | ".join(cells) + " |")
    lines += ["", "Requirements without a scenario: " + (", ".join(missing) or "none") + ".",
              "Tags that name no requirement: " + (", ".join(unknown) or "none") + "."]

    (ROOT / "reports" / "traceability.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
