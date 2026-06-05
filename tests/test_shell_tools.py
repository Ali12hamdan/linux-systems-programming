import os
import subprocess
import tempfile
import unittest
from pathlib import Path

from support import ROOT, run

SHELL = ROOT / "shell-tools"


class ShellTools(unittest.TestCase):
    def test_compiler_list(self):
        names = run(SHELL / "compilers.sh").splitlines()
        self.assertLessEqual(len(names), 5)
        self.assertEqual(names, sorted(names, reverse=True))
        self.assertTrue(all("gcc" in name for name in names))

    def test_isolated_history_and_snapshot(self):
        with tempfile.TemporaryDirectory() as tmp:
            home = Path(tmp)
            history = home / "history"
            history.write_text("original history\n")
            env = dict(os.environ, HOME=tmp, HISTFILE=str(history), TMPDIR=tmp, DELAY="0")
            for script in ("history.sh", "snapshot.sh"):
                out = subprocess.check_output([SHELL / script], env=env, text=True, timeout=5)
                self.assertNotIn("original history", out)
            self.assertEqual(history.read_text(), "original history\n")
            snapshot = next(home.glob("tmp.*"))
            self.assertIn("history", (snapshot / "home/home.txt").read_text())
            self.assertTrue((snapshot / "root/root.txt").is_file())
