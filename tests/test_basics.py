import unittest

from support import run


class Basics(unittest.TestCase):
    def test_hello_and_limits(self):
        self.assertEqual(run("hello"), "Hello world!\n")
        self.assertIn("unsigned short", run("limits"))

    def test_reverse_terminators(self):
        for text in ("abc.def", "abc\n", "abc"):
            self.assertEqual(run("reverse", stdin=text), '"cba"\n')
        run("reverse", stdin="a" * 257, ok=False)

    def test_conversion(self):
        self.assertEqual(run("convert", 1234, 8, 2), "1010011100\n")
        self.assertEqual(run("convert", stdin="0 2 10"), "0\n")
        self.assertEqual(run("convert", 2**63 - 1, 10, 2), "1" * 63 + "\n")
        for value in ("9", "-1", "101a", "1" * 64):
            run("convert", value, 2, 10, ok=False)

    def test_frequency(self):
        self.assertEqual(run("frequency", "Aa!"), "a:2, a:2, !:1\n")

    def test_structures(self):
        for name in ("cells", "tribonacci"):
            self.assertIn("Tribonacci(4) = 4", run(name))
        self.assertIn("14.250000", run("triangle"))
        self.assertIn("/bin/bash (20 bytes)", run("directory"))
        self.assertEqual(run("aggregate").splitlines(), [
            "Sum: int=15 double=17.50", "Product: int=120 double=324.84",
            "Maximum: int=5 double=5.50",
        ])
