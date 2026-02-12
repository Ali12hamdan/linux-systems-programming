import unittest

from support import ROOT, run


class ThreadsAndPipes(unittest.TestCase):
    def test_pipe(self):
        self.assertEqual(run("channel", stdin="hello\n"), "hello\n")

    def test_broadcast(self):
        script = ROOT / "05-ipc-threads/broadcast.sh"
        out = run(script, 3, stdin="alpha\nbeta\n")
        for i in range(1, 4):
            self.assertEqual([line for line in out.splitlines() if line.startswith(f"[{i}]")],
                             [f"[{i}] alpha", f"[{i}] beta"])
        run(script, 4, ok=False)

    def test_greetings(self):
        output = run("greetings", 3)
        self.assertLess(output.index("Hello from thread 0"), output.index("Creating thread 1"))

    def test_counts(self):
        for strategy in ("primes_static", "primes_mutex"):
            for n, m, expected in [(0, 1, 0), (3, 5, 1), (100, 3, 25), (10000, 4, 1229)]:
                self.assertEqual(run(strategy, n, m), f"Total primes in [0, {n}) = {expected}\n")
            run(strategy, 42, 0, ok=False)
