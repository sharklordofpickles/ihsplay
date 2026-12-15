"""Inspect the complete pinned Buildroot archive before extraction on Linux."""
from collections import deque
from hashlib import file_digest
from pathlib import Path
import sys
import tarfile

ROOT = "arm-webos-linux-gnueabi_sdk-buildroot"
SHA256 = "6037927d651a0ee7721337af5ee23f015cde5cfac298cd457db9d5f3df6c56f6"
OMIT = {
    ROOT + "/arm-webos-linux-gnueabi/sysroot/sbin/udevadm": "/usr/bin/udevadm",
    ROOT + "/share/gettext": "/__w/buildroot-nc4/buildroot-nc4/output/host/share/gettext-tiny",
}


def resolve(name, entries):
    pending = deque(name.split("/"))
    parts = []
    hops = 0
    while pending:
        part = pending.popleft()
        if part in ("", "."):
            continue
        if part == "..":
            if len(parts) <= 1:
                raise ValueError("link escapes SDK: " + name)
            parts.pop()
            continue
        parts.append(part)
        item = entries.get("/".join(parts))
        if item and item.issym():
            hops += 1
            if hops > 40 or item.linkname.startswith("/") or not item.linkname:
                raise ValueError("unsafe link: " + name)
            parts.pop()
            pending.extendleft(reversed(item.linkname.split("/")))
    return "/".join(parts)


def inspect(members):
    entries = {}
    omitted = {}
    for item in members:
        name = item.name
        parts = name.split("/")
        if (parts[0] != ROOT or any(p in ("", ".", "..") for p in parts)
                or name in entries or name in omitted or "\\" in name
                or not (item.isfile() or item.isdir() or item.issym() or item.islnk())):
            raise ValueError("invalid SDK member: " + name)
        if name in OMIT and item.issym():
            omitted[name] = item.linkname
        else:
            entries[name] = item
    if omitted != OMIT or ROOT not in entries or not entries[ROOT].isdir():
        raise ValueError("unexpected SDK layout")
    for name, item in entries.items():
        parent = name.rpartition("/")[0]
        if parent and (parent not in entries or not entries[parent].isdir()):
            raise ValueError("invalid parent: " + name)
        if item.islnk():
            source = entries.get(item.linkname)
            if not source or not source.isfile() or source.offset >= item.offset:
                raise ValueError("invalid hard link: " + name)
        if item.issym():
            resolve(name, entries)
    return entries


if __name__ == "__main__":
    with open(sys.argv[1], "rb") as stream:
        if file_digest(stream, "sha256").hexdigest() != SHA256:
            raise ValueError("wrong SDK digest")
        stream.seek(0)
        with tarfile.open(fileobj=stream) as archive:
            entries = inspect(archive)
            print("Validated", len(entries), "members; omitted", OMIT)
            if len(sys.argv) == 3:
                if sys.platform != "linux":
                    raise RuntimeError("Linux only")
                dest = Path(sys.argv[2])
                dest.mkdir(mode=0o700)
                archive.extractall(dest, members=entries.values(), filter="data")
                sdk = (dest / ROOT).resolve(strict=True)
                for line in (sdk / "share/buildroot/sdk-relocs").read_text().splitlines():
                    path = (sdk / line).resolve(strict=True)
                    if not line.startswith("./") or not path.is_relative_to(sdk) or not path.is_file():
                        raise ValueError("invalid relocation: " + line)
