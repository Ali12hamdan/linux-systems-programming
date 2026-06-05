import tempfile
import unittest
from pathlib import Path

from support import ROOT, run


class Memory(unittest.TestCase):
    def test_fragmentation(self):
        out = run("allocator", ROOT / "memory-allocation/queries.txt", 24)
        self.assertIn("id=5 offset=0", out)
        self.assertIn("id=5 offset=8", out)
        self.assertIn("id=5 offset=14", out)
        self.assertIn("worst: 8 queries, 1 failed", out)
        self.assertEqual(out.count("id=6 offset=-1"), 1)

    def test_file_mapping(self):
        with tempfile.TemporaryDirectory() as tmp:
            sample = Path(tmp) / "sample"
            run("mmap_text", sample, 5)
            data = sample.read_bytes()
            self.assertEqual(len(data), 5 * 1024**2)
            self.assertEqual(data, data.lower())
            self.assertEqual(data[1024::1025], b"\n" * (len(data) // 1025))
            run("mmap_text", sample, 1, ok=False)
            self.assertEqual(data, sample.read_bytes())
