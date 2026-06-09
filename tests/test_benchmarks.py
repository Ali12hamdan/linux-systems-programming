import csv
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from xml.etree import ElementTree

from support import ROOT

PROJECT = ROOT / "concurrency"


class Benchmarks(unittest.TestCase):
    def test_short_run(self):
        with tempfile.TemporaryDirectory() as tmp:
            data = Path(tmp) / "measurements.csv"
            subprocess.run([sys.executable, PROJECT / "benchmark.py", "1000",
                            "--runs", "2", "--output", data], check=True,
                           stdout=subprocess.DEVNULL, timeout=20)
            with data.open() as stream:
                rows = list(csv.DictReader(stream))
            self.assertEqual(len(rows), 20)
            self.assertEqual({row["primes"] for row in rows}, {"168"})
            self.assertEqual({(row["round"], row["method"], row["threads"]) for row in rows},
                             {(r, m, n) for r in ("1", "2") for m in ("static", "mutex")
                              for n in ("1", "2", "4", "10", "100")})
            self.assertTrue(all(float(row["seconds"]) > 0 for row in rows))

    def test_checked_in_chart_matches_raw_results(self):
        with tempfile.TemporaryDirectory() as tmp:
            results = PROJECT / "results"
            chart = Path(tmp) / "chart.svg"
            subprocess.run([sys.executable, PROJECT / "chart.py", results / "primes.csv", chart],
                           check=True, timeout=5)
            ElementTree.parse(chart)
            self.assertEqual(chart.read_bytes(), (results / "prime-times.svg").read_bytes())
