import tempfile
import unittest
from pathlib import Path

from support import ROOT, run


class TinyFS(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.image = Path(tmp.name) / "disk"

    def test_restart(self):
        commands = (ROOT / "filesystems/commands.txt").read_text()
        out = run("tinyfs", stdin=f"{self.image}\n{commands}")
        self.assertIn("Created scratch (1 block)", out)
        self.assertIn("scratch 1 block\n", out)
        self.assertEqual(self.image.stat().st_size, 128 * 1024)
        self.assertEqual(run("tinyfs", self.image, stdin="L\nR notes 1\n"),
                         "notes 2 blocks\nnotes[1] = still here after restart\n")

    def test_all_blocks_and_inodes(self):
        commands = "".join(f"C file{i} 8\n" for i in range(15))
        run("tinyfs", self.image, stdin=commands)
        self.assertIn("insufficient", run("tinyfs", self.image, stdin="C last 8\n", ok=False))
        run("tinyfs", self.image, stdin="C last 7\nW last 6 end\n")
        self.assertIn("last[6] = end", run("tinyfs", self.image, stdin="R last 6\n"))
        self.assertIn("inode", run("tinyfs", self.image, stdin="C extra 0\n", ok=False))

    def test_reuse_and_name_length(self):
        name = "abcdefghijklmnop"
        run("tinyfs", self.image, stdin=f"C {name} 1\nW {name} 0 old\nC b 1\nW b 0 live\n")
        out = run("tinyfs", self.image, stdin=f"D {name}\nR b 0\nC c 1\nR c 0\n")
        self.assertIn("b[0] = live", out)
        self.assertIn("c[0] = \n", out)

    def test_invalid_batch_keeps_saved_data(self):
        run("tinyfs", self.image, stdin="C a 1\nW a 0 original\n")
        saved = self.image.read_bytes()
        for bad in ("R a 1", "W a -1", "C a 1", "C too_big 9", "C abcdefghijklmnopq 1",
                    "W a 0 " + "x" * 1024, "D missing", "X"):
            run("tinyfs", self.image, stdin=f"W a 0 change\n{bad}\n", ok=False)
            self.assertEqual(saved, self.image.read_bytes())

    def test_invalid_image(self):
        for data in (b"unrelated", bytes(128 * 1024)):
            self.image.write_bytes(data)
            run("tinyfs", self.image, stdin="L\n", ok=False)
            self.assertEqual(self.image.read_bytes(), data)
