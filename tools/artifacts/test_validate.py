import json
from pathlib import Path
import tempfile
import unittest

from layout import check
from validate import digest, unique, validate


class CandidateTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(dir=Path(__file__).parent)
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        path = self.root / "sample"
        path.write_bytes(b"test")
        h = digest(path)
        self.path = path.rename(self.root / h)
        self.row = dict(id="demo", version="1", url="https://example.org/demo",
                        architecture="x64", abi="ucrt", host="windows-x64",
                        target="windows-x64", role="compiler", license="MIT",
                        signature="not-established", basis="publisher", layout="checked",
                        platform="windows-x64", mandatory=True, approved=False,
                        status="digest-matched", calculatedSha256=h, expectedSha256=h,
                        bytes=4, depends=[])
        self.doc = dict(schema=1, kind="candidate", artifacts=[self.row], evidence={})

    def test_cache(self):
        validate(self.doc, self.root)
        self.path.write_bytes(b"fake")
        with self.assertRaises(ValueError):
            validate(self.doc, self.root)

    def test_required(self):
        for key in self.row.copy():
            value = self.row.pop(key)
            with self.subTest(key=key), self.assertRaises((KeyError, ValueError)):
                validate(self.doc, self.root)
            self.row[key] = value

    def test_reject(self):
        for patch in [dict(expectedSha256="a"*64), dict(calculatedSha256="../outside"),
                      dict(depends=["absent"]), dict(approved=True), dict(platform="pi"),
                      dict(target="raspberrypi"), dict(status="authenticated"),
                      dict(signature="failed"), dict(layout="rejected: unsafe")]:
            with self.subTest(patch=patch), self.assertRaises(ValueError):
                validate(dict(self.doc, artifacts=[self.row | patch]), self.root)

    def test_duplicate(self):
        self.doc["artifacts"].append(dict(self.row, id="Demo"))
        with self.assertRaises(ValueError):
            validate(self.doc, self.root)
        with self.assertRaises(ValueError):
            json.loads('{"a":1,"a":2}', object_pairs_hook=unique)

    def test_dependency_scope(self):
        self.row["depends"] = ["runtime"]
        runtime = dict(self.row, id="runtime", depends=[], mandatory=False)
        self.doc["artifacts"].append(runtime)
        with self.assertRaises(ValueError):
            validate(self.doc, self.root)
        runtime["mandatory"] = True
        validate(self.doc, self.root)
        runtime.update(platform="linux-x64", host="linux-x64", target="linux-x64")
        with self.assertRaises(ValueError):
            validate(self.doc, self.root)

    def test_proof_required(self):
        self.row.update(status="authenticated", signature="verified",
                        signer="A"*40, proofs=["missing.sig"])
        with self.assertRaises(ValueError):
            validate(self.doc, self.root)

    def test_paths(self):
        for name in ("../x", "/x", "root/../x", "root/C:x", "root/\\x", "other/x"):
            with self.assertRaises(ValueError):
                check(name, "root", set())
        with self.assertRaises(ValueError):
            check("root/link", "root", set(), link="../../escape")
        seen = set()
        check("root/file", "root", seen, True)
        check("root/alias", "root", seen, True, "root/file", True)
        with self.assertRaises(ValueError):
            check("root/FILE", "root", seen, True)


if __name__ == "__main__":
    unittest.main()
