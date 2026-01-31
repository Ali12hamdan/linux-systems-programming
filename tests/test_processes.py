import re
import unittest

from support import run


class Processes(unittest.TestCase):
    def test_siblings(self):
        output = run("siblings")
        parent = re.search(r"Parent PID=(\d+)", output)[1]
        self.assertEqual(re.findall(r"Child PID=\d+ PPID=(\d+)", output), [parent, parent])

    def test_all_components_included(self):
        expected = run("dot_product", 1)
        for n in (2, 7, 16, 32):
            self.assertEqual(run("dot_product", n), expected)
        run("dot_product", 0, ok=False)

    def test_tree(self):
        self.assertEqual(len(run("fork_tree", 3, 0).splitlines()), 8)
        run("fork_tree", 6, 0, ok=False)

    def test_shell(self):
        self.assertEqual(run("shell", stdin="\n echo one\nbg true\necho two\n"), "one\ntwo\n")
        self.assertEqual(run("shell", stdin="exit\necho no\n"), "")
