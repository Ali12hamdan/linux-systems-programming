from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / "build"


def run(name, *args, stdin="", cwd=ROOT, ok=True, timeout=5):
    """Run one demo with bounded execution time and capture diagnostics."""
    result = subprocess.run(
        [BIN / name, *map(str, args)], input=stdin, cwd=cwd,
        capture_output=True, text=True, timeout=timeout,
    )
    if (ok and result.returncode != 0) or (not ok and result.returncode <= 0):
        raise AssertionError(f"{result.args}: exit {result.returncode}\n"
                             f"{result.stdout}\n{result.stderr}")
    return result.stdout if ok else result.stderr
