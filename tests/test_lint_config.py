"""Check that the agent skill trees are exempt from the repo's lint surfaces."""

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
