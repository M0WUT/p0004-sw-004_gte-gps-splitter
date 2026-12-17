"""PlatformIO pre-script: writes <build dir>/generated/instrument_version.h.

The Instrument's version, by the same rules as GTE Core's scripts/version_numbering.py
(which, as Core is the PlatformIO project directory, gives Core's own version): the tag
if HEAD is tagged, else <tag>_dev<hash>, else <hash>, with "_dirty" added for staged,
unstaged or untracked changes.
"""

import subprocess
from pathlib import Path
from typing import TYPE_CHECKING, Any

if TYPE_CHECKING:  # SCons provides Import() when PlatformIO runs this script

    def Import(*names: str) -> None: ...


Import("env")
env: Any = globals()["env"]  # put there by Import("env")

repo = Path(env["PROJECT_DIR"]).resolve().parent


def git(*args: str) -> str:
    return subprocess.check_output(
        ["git", "-C", str(repo), *args], text=True, stderr=subprocess.DEVNULL
    ).strip()


def version() -> str:
    commit_hash = git("rev-parse", "--short", "HEAD")
    try:
        tag = git("describe", "--tags", "--abbrev=0")
    except subprocess.CalledProcessError:
        v = commit_hash
    else:
        ahead = int(git("rev-list", "--count", f"{tag}..HEAD"))
        v = f"{tag}_dev{commit_hash}" if ahead else tag
    return v + "_dirty" if git("status", "--porcelain") else v


out_dir = Path(env.subst("$BUILD_DIR")) / "generated"
out_dir.mkdir(parents=True, exist_ok=True)
(out_dir / "instrument_version.h").write_text(
    f'#pragma once\n#define INSTRUMENT_VERSION "{version()}"\n', encoding="utf-8"
)
