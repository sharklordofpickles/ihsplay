import tarfile
import unittest

from sdk import ROOT, OMIT, inspect


def member(name, kind=tarfile.SYMTYPE, target=""):
    item = tarfile.TarInfo(name)
    item.type = kind
    item.linkname = target
    return item


class SDKTest(unittest.TestCase):
    def test_map(self):
        base = [member(ROOT, tarfile.DIRTYPE),
                *(member(k, target=v) for k, v in OMIT.items()),
                member(ROOT + "/usr", target=".")]
        self.assertEqual(len(inspect(base)), 2)
        for extra in [
            [member(ROOT + "/usr", target=".")],
            [member(ROOT + "/usr/file", tarfile.REGTYPE)],
            [member(ROOT + "/hard", tarfile.LNKTYPE, "../host")],
            [member(ROOT + "/link", target="/host")],
            [member(ROOT + "/link", target="usr/../host")],
            [member(ROOT + "/link", target="link")],
            [member(ROOT + "/fifo", tarfile.FIFOTYPE)],
        ]:
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                inspect(base + extra)
        base[1].linkname = "/changed"
        with self.assertRaises(ValueError):
            inspect(base)


if __name__ == "__main__":
    unittest.main()
