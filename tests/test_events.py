import re
import unittest

from support import ROOT, run


class Events(unittest.TestCase):
    def test_links_and_events(self):
        out = run(ROOT / "10-file-events/demo.sh")
        inodes = re.findall(r"Hard link: .* inode=(\d+)", out)
        self.assertEqual(len(inodes), 3)
        self.assertEqual(len(set(inodes)), 1)
        self.assertIn(f"Kept myfile11.txt inode={inodes[0]} links=2", out)
        self.assertIn("modify myfile11.txt", out)
        self.assertNotIn("modify myfile13.txt", out)
        self.assertIn("delete myfile12.txt", out)
        self.assertIn("Final directory contents", out)
