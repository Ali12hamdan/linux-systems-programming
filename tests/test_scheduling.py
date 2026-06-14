import select
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from support import BIN, ROOT, run

DATA = ROOT / "scheduling/data.txt"


class Scheduling(unittest.TestCase):
    def test_published_timeline_matches_scheduler(self):
        with tempfile.TemporaryDirectory() as tmp:
            subprocess.run([sys.executable, DATA.parent / "export.py", tmp],
                           check=True, timeout=10)
            for name in ("schedule.svg", "timeline.html"):
                self.assertEqual((Path(tmp) / name).read_bytes(), (DATA.parent / name).read_bytes())

    def test_metrics(self):
        for args, means in [
            (["fcfs", DATA], "12.29 waiting=8.00 response=8.00"),
            (["sjf", DATA], "9.14 waiting=4.86 response=4.86"),
            (["rr", DATA, 2], "13.43 waiting=9.14 response=3.43"),
        ]:
            out = run("scheduler", *args)
            self.assertTrue(out.startswith("[0,2) idle"))
            self.assertIn("Mean turnaround=" + means, out)

    def test_arrival_at_quantum_and_idle_gap(self):
        with tempfile.TemporaryDirectory() as tmp:
            data = Path(tmp) / "jobs"
            data.write_text("8 2 1\n4 0 3\n3 6 1\n")
            out = run("scheduler", "rr", data, 2, "--tick-ms", 3)
            self.assertEqual([line for line in out.splitlines() if line.startswith("[")],
                             ["[0,2) P4", "[2,3) P8", "[3,4) P4", "[4,6) idle", "[6,7) P3"])
            self.assertEqual(out.count("triangular numbers"), 3)
            run("scheduler", "rr", data, 0, ok=False)
            data.write_text("1 2 3\n1 2 4\n")
            run("scheduler", "sjf", data, ok=False)

    def test_agent_reload_and_shutdown(self):
        with tempfile.TemporaryDirectory() as tmp:
            pid = Path(tmp) / "pid"
            text = Path(tmp) / "text"
            text.write_text("before\n")
            with subprocess.Popen([BIN / "agent", pid, text], stdout=subprocess.PIPE,
                                  text=True) as agent:
                try:
                    self.assertTrue(select.select([agent.stdout], [], [], 3)[0], "agent timed out")
                    self.assertEqual(agent.stdout.readline(), "before\n")
                    text.write_text("after\n")
                    run("controller", pid, stdin="read\n")
                    self.assertTrue(select.select([agent.stdout], [], [], 3)[0], "agent timed out")
                    self.assertEqual(agent.stdout.readline(), "after\n")
                    run("controller", pid, stdin="stop\ncontinue\nexit\n")
                    self.assertEqual(agent.wait(timeout=2), 0)
                    self.assertFalse(pid.exists())
                finally:
                    if agent.poll() is None:
                        agent.kill()
            pid.write_text("9999999\n")
            run("controller", pid, stdin="exit\n", ok=False)
