"""Check the lint configuration: pinned ruff, a lint step that can fail, and exempt agent skill trees."""

import pytest
import shutil
import subprocess
import tomllib
import yaml
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IGNORE = ROOT / ".markdownlintignore"
HOOKS = ROOT / ".pre-commit-config.yml"
RUFF = ROOT / "ruff.toml"
LINT_PATHS = ["scripts", "src", "tests", "tools"]

AGENT_TREES = (".agents", ".claude")


def ignore_patterns() -> list[str]:
    return [line.strip() for line in IGNORE.read_text().splitlines() if line.strip() and not line.startswith("#")]


def hook_exclude() -> str:
    return yaml.safe_load(HOOKS.read_text())["exclude"]


@pytest.mark.parametrize("tree", AGENT_TREES)
def test_markdownlintignore_skips_the_agent_tree(tree):
    assert f"{tree}/**" in ignore_patterns()


@pytest.mark.parametrize("tree", AGENT_TREES)
def test_commit_hooks_skip_the_agent_tree(tree):
    assert rf"\{tree}/.*" in hook_exclude()


@pytest.mark.parametrize("tree", AGENT_TREES)
def test_ruff_excludes_the_agent_tree(tree):
    assert tree in tomllib.loads(RUFF.read_text())["exclude"]


@pytest.mark.parametrize("tree", AGENT_TREES)
def test_ruff_format_skips_unformatted_code_in_the_agent_tree(tmp_path, tree):
    """Ruff formats Python in Markdown code fences, so the exclusion has to hold in practice."""
    ruff = shutil.which("ruff")
    if ruff is None:
        pytest.skip("ruff is not on PATH")
    victim = tmp_path / tree / "skills/demo/references/guide.md"
    victim.parent.mkdir(parents=True)
    control = tmp_path / "docs/guide.md"
    control.parent.mkdir(parents=True)
    for path in (victim, control):
        path.write_text("# Guide\n\n```python\ndef f( ):\n  return 1\n```\n")
    shutil.copy(RUFF, tmp_path / "ruff.toml")
    result = subprocess.run(
        [ruff, "format", "--check", "--config", str(tmp_path / "ruff.toml"), "."],
        capture_output=True,
        text=True,
        cwd=tmp_path,
        timeout=120,
    )
    assert result.returncode != 0, "the control file should still be reported"
    assert "docs/guide.md" in result.stdout + result.stderr
    assert f"{tree}/skills/demo/references/guide.md" not in result.stdout + result.stderr


def pinned_ruff_floor() -> str:
    dev = tomllib.loads((ROOT / "pyproject.toml").read_text())["dependency-groups"]["dev"]
    return next(spec for spec in dev if spec.startswith("ruff>=")).removeprefix("ruff>=").split(",")[0]


def test_tool_versions_pins_the_project_ruff():
    pins = dict(line.split() for line in (ROOT / ".tool-versions").read_text().splitlines() if line.startswith("ruff"))
    assert pins["ruff"] == pinned_ruff_floor()


def test_lint_task_runs_the_pinned_ruff():
    cmds = yaml.safe_load((ROOT / "taskfile.yml").read_text())["tasks"]["lint"]["cmds"]
    assert f"uv run ruff check {' '.join(f'{path}/' for path in LINT_PATHS)}" in cmds


def test_commit_hook_runs_the_pinned_ruff():
    hooks = [hook for repo in yaml.safe_load(HOOKS.read_text())["repos"] for hook in repo["hooks"]]
    assert next(hook for hook in hooks if hook["id"] == "ruff")["entry"] == "uv run ruff check --fix"


def test_ruff_check_reports_instead_of_rewriting(tmp_path):
    ruff = shutil.which("ruff")
    if ruff is None:
        pytest.skip("ruff is not on PATH")
    victim = tmp_path / "scripts/unsorted.py"
    victim.parent.mkdir()
    victim.write_text("import sys\nimport os\n\nprint(os, sys)\n")
    before = victim.read_text()
    shutil.copy(RUFF, tmp_path / "ruff.toml")
    result = subprocess.run([ruff, "check", "scripts"], capture_output=True, text=True, cwd=tmp_path, timeout=120)
    assert result.returncode != 0
    assert victim.read_text() == before


def test_the_repo_has_no_ruff_violations():
    ruff = shutil.which("ruff")
    if ruff is None:
        pytest.skip("ruff is not on PATH")
    result = subprocess.run(
        [ruff, "check", "--no-fix", "--no-fix-only", *LINT_PATHS], capture_output=True, text=True, cwd=ROOT, timeout=300
    )
    assert result.returncode == 0, result.stdout
