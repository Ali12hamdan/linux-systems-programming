import unittest

from support import run


class Paging(unittest.TestCase):
    def test_shared_mapping(self):
        before, after = run("mapping").splitlines()
        self.assertEqual(before.split()[2], after.split()[2])
        self.assertIn("updated by child", after)
        self.assertIn("Allocated 20 MiB", run("rss", 2, 0))

    def test_writeback_and_tlb_invalidation(self):
        for policy in ("random", "nfu", "aging"):
            out = run("pager", 12, 1, policy, "--tlb", "W10", "R10", "R0", "R10")
            self.assertIn("Hits=1 faults=3", out)
            self.assertIn("TLB entries=2 misses=3", out)
            self.assertIn("Disk reads=3 writebacks=1 accesses=4", out)
            self.assertIn("R10 fault frame=0 dirty=0 TLB=miss", out)

    def test_victim_choice(self):
        trace = "R0 R1 W1 R0 R2 W2 R0 R3 W2 R3 R0 R1".split()
        for policy, writes in (("aging", 3), ("nfu", 1)):
            out = run("pager", 10, 2, policy, *trace)
            self.assertIn("Hits=5 faults=7", out)
            self.assertIn(f"Disk reads=7 writebacks={writes}", out)

    def test_translation_miss_without_fault(self):
        for pages, misses in ((5, 3), (10, 2)):
            out = run("pager", pages, 2, "aging", "--tlb", "R0", "R1", "R0")
            self.assertIn("Hits=1 faults=2", out)
            self.assertIn(f"misses={misses}", out)

    def test_invalid_requests(self):
        for request in ("R4", "X1", "R", "W-1"):
            run("pager", 4, 2, "random", request, ok=False)
