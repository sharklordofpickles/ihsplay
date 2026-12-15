"""Replay archived M001.3 evidence offline. Does not acquire or install software."""
import json
import re
import tarfile

from layout import inspect
from signatures import CMAKE, DEBIAN, PACKAGERS, keyring, verify
from validate import MANIFEST, cache_root, digest, require, unique, validate


def review(doc, root):
    validate(doc, root)
    files = {}
    for name, entry in doc["evidence"].items():
        h = entry["sha256"]
        require(re.fullmatch("[0-9a-f]{64}", h), name)
        path = root / h
        require(not path.is_symlink() and digest(path) == h, name)
        files[name] = path
    for row in doc["artifacts"]:
        files[row["id"]] = root / row["calculatedSha256"]
    packagers = PACKAGERS - set(files["msys2-revoked"].read_text().splitlines())
    msys = keyring(root, files["msys2.gpg"])
    deb = keyring(root, files["archive-key-12"], files["archive-key-13"], files["release-12"])
    keys = verify(deb, DEBIAN, files["InRelease"])
    require(set(keys) == DEBIAN, "Debian signers")
    index = files["Packages"]
    line = f"{index.name} {index.stat().st_size} main/binary-amd64/Packages.gz"
    require(line in files["InRelease"].read_text().splitlines() or
            " " + line in files["InRelease"].read_text().splitlines(), "index")
    cmake = verify(keyring(root, files["cmkey"]), CMAKE, files["checksums.asc"], files["checksums"])
    for row in doc["artifacts"]:
        name = row["id"]
        path = files[name]
        filename = row["url"].split("/")[-1]
        if filename.endswith(".zst"):
            require(verify(msys, packagers, files[name + ".sig"], path) == [row["signer"]], name)
            with tarfile.open(path, mode="r|*") as archive:
                info = next(item for item in archive if item.name == ".PKGINFO")
                fields = archive.extractfile(info).read().decode().splitlines()
                require("pkgname = mingw-w64-ucrt-x86_64-" + name in fields and
                        "pkgver = " + row["version"] in fields, name)
        elif name == "cmake":
            require(cmake == [row["signer"]] and
                    path.name + "  " + filename in files["checksums"].read_text().splitlines(), name)
        elif name in ("InRelease", "Packages"):
            require(row["signer"] in keys, name)
            continue
        try:
            names = inspect(path, filename)
            result = f"checked {len(names)} entries"
        except ValueError as error:
            result = "rejected: " + str(error)
        require(result == row["layout"], f"{name}: {result}")


if __name__ == "__main__":
    review(json.loads(MANIFEST.read_text(encoding="utf8"), object_pairs_hook=unique), cache_root())
    print("Signature, package identity and layout observations reproduced")
