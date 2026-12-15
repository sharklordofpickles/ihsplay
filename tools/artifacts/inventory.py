"""Build a review candidate from this audit's local transfer ledgers, offline."""
import json
import re
import tarfile

from layout import inspect
from signatures import CMAKE, PACKAGERS, keyring, verify
from validate import MANIFEST, cache_root, digest, require, validate
from review import review


def inventory(root):
    plan = json.loads((root / "plan.json").read_text()) | json.loads((root / "extra.json").read_text())
    files = {}
    for log in ("ledger", "extra.ledger"):
        for name, size, h, error in map(json.loads, (root / log).read_text().splitlines()):
            require(not error and re.fullmatch("[a-f0-9]{64}", h), name)
            path = root / h
            require(not path.is_symlink() and path.stat().st_size == size and digest(path) == h, name)
            require(plan[name][1] in (None, h), name)
            files[name] = path
    require(files.keys() == plan.keys(), "incomplete transfers")
    ring = keyring(root, files["msys2.gpg"])
    keys = PACKAGERS - set(files["msys2-revoked"].read_text().splitlines())
    rows = []
    evidence = {}
    for name, (url, expected, _) in sorted(plan.items()):
        path = files[name]
        filename = url.split("/")[-1]
        if name in ("SDL2_net", "SDL2_net.sig"):
            continue  # rejected 2.2.0 feasibility probe, not a provider
        identity = name.replace("SDL2_net-new", "SDL2_net")
        deps = []
        proofs = []
        signer = None
        basis = "GitHub release SHA-256"
        platform = "windows-x64"
        abi = "MinGW-w64 UCRT64"
        arch = "x86_64"
        if filename.endswith(".zst"):
            signer, = verify(ring, keys, files[name + ".sig"], path)
            proofs = ["msys2.gpg", "msys2-revoked", identity + ".sig"]
            basis = "MSYS2 SHA-256 and detached signature" if expected else "local SHA-256 after detached signature verification"
            with tarfile.open(path, mode="r|*") as archive:
                meta = archive.extractfile(next(i for i in archive if i.name == ".PKGINFO")).read().decode()
            version = re.search("^pkgver = (.+)$", meta, re.M)[1]
            license_text = "; ".join(re.findall("^license = (.+)$", meta, re.M))
            deps = re.findall("^depend = mingw-w64-ucrt-x86_64-([^=<>\\n]+)", meta, re.M)
            deps = ["vulkan-loader" if dep == "vulkan" else dep for dep in deps]
            role = "host tool" if name in ("gcc", "binutils", "ninja", "pkgconf") else "native dependency"
        elif name == "cmake":
            signer, = CMAKE
            proofs = ["cmkey", "checksums.asc", "checksums"]
            version, license_text, role, abi = "3.31.10", "BSD-3-Clause and bundled", "host tool", "Win64"
            basis = "Kitware signed SHA-256 list"
        elif name in ("Packages", "InRelease"):
            platform, abi, version = "linux-x64", "glibc", "bookworm@20260712T000000Z"
            license_text, role = "Debian metadata; package licenses mixed", "repository metadata"
            proofs = ["archive-key-12", "archive-key-13", "release-12"]
            signer = "4D64FEC119C2029067D6E791F8D2585B8783D481"
            deps = ["InRelease"] if name == "Packages" else []
            basis = "signed InRelease SHA-256" if deps else "local SHA-256 of signed metadata"
        elif name in ("historical", "current"):
            platform, arch = "webos-" + name, "x86_64 -> ARMv7-A"
            abi, role = "Linux glibc -> gnueabi softfp", "cross SDK"
            version = url.split("/")[-2]
            license_text = "Mixed GCC, binutils, glibc and sysroot; notices pending"
            if name == "historical":
                basis = "third-party webosbrew Nix SRI; publisher hash unavailable"
        elif filename.endswith(".deb"):
            platform, abi = "webos-tools", "Linux amd64 glibc"
            version = filename.split("_")[1]
            license_text, role = "Apache-2.0 project; data rights pending", "host packaging / verification"
            if name.endswith("ipk-verify"):
                deps = ["webosbrew-toolbox-fw-symbols"]
        else:
            evidence[identity] = dict(url=url, sha256=path.name)
            continue
        status = "authenticated" if signer else "digest-matched"
        result = "signed metadata"
        if platform != "linux-x64":
            try:
                result = f"checked {len(inspect(path, filename))} entries"
            except ValueError as exc:
                result, status = "rejected: " + str(exc), "blocked"
        rows.append(dict(id=identity, platform=platform, version=version, url=url,
                         bytes=path.stat().st_size, expectedSha256=expected or path.name,
                         calculatedSha256=path.name, basis=basis, proofs=proofs,
                         signer=signer, signature="verified" if signer else "not-established",
                         architecture=arch, abi=abi, license=license_text, role=role,
                         host="windows-x64" if platform == "windows-x64" else "linux-x64",
                         target="webos-arm" if platform.startswith("webos") else platform,
                         depends=deps, mandatory=not platform.startswith("webos-") or platform == "webos-tools",
                         layout=result, status=status, approved=False))
    doc = dict(schema=1, kind="candidate", artifacts=rows, evidence=evidence)
    validate(doc, root)
    review(doc, root)
    return doc


if __name__ == "__main__":
    candidate = inventory(cache_root())
    with MANIFEST.open("x", encoding="utf8", newline="\n") as output:
        json.dump(candidate, output, indent=2)
        output.write("\n")
