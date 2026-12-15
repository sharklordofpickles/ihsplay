"""Read-only member checks; never extract or run payloads."""
import os
from pathlib import PurePosixPath
import posixpath
import tarfile
import zipfile
import stat
import io


def check(name, prefix, seen, windows=False, link=None, hard=False):
    name = name.removeprefix("./").rstrip("/")
    parts = name.split("/")
    if (not name or "\\" in name or ":" in name or parts[0] != prefix or
            any(p in ("", ".", "..") for p in parts) or
            any(ord(c) < 32 for c in name)):
        raise ValueError("unexpected path " + name)
    key = name.casefold() if windows else name
    if key in seen or (windows and any(os.path.isreserved(p) for p in parts)):
        raise ValueError("collision/reserved " + name)
    seen.add(key)
    if link is not None:
        dest = posixpath.normpath(posixpath.join("" if hard else posixpath.dirname(name), link))
        if ((windows and (not hard or dest.casefold() not in seen or dest.casefold() == key))
                or not link or "\\" in link or ":" in link or
                not PurePosixPath(dest).is_relative_to(prefix)):
            raise ValueError("unsafe link " + name + " -> " + link)


def scan(stream, prefix, windows=False):
    seen = set()
    size = 0
    with tarfile.open(fileobj=stream, mode="r|*", stream=True) as archive:
        for member in archive:
            if member.name == "." and member.isdir():
                continue
            if not (member.isfile() or member.isdir() or member.islnk() or member.issym()):
                raise ValueError("special file " + member.name)
            size += member.size
            if size > 6 * 2**30 or len(seen) > 500000:
                raise ValueError("oversize archive")
            base = prefix
            if windows and member.name in {".PKGINFO", ".MTREE", ".BUILDINFO", ".INSTALL"}:
                base = member.name
            # Package manager metadata only. Never install or invoke these hooks.
            hooks = "usr/share/libalpm/hooks"
            if windows and ((member.isdir() and (hooks + "/").startswith(member.name + "/"))
                            or (member.isfile() and member.name.startswith(
                                hooks + "/mingw-w64-ucrt-x86_64-") and
                                member.name.endswith(".hook") and member.name.count("/") == 4)):
                base = "usr"
            check(member.name, base, seen, windows,
                  member.linkname if member.issym() or member.islnk() else None, member.islnk())
    if not seen:
        raise ValueError("empty archive")
    return seen


def inspect(path, filename):
    if filename.endswith(".zip"):
        names = set()
        with zipfile.ZipFile(path) as archive:
            for entry in archive.infolist():
                if stat.S_ISLNK(entry.external_attr >> 16):
                    raise ValueError("zip symlink")
                check(entry.filename, filename[:-4], names, True)
        return names
    with path.open("rb") as stream:
        if filename.endswith(".deb"):
            if stream.read(8) != b"!<arch>\n":
                raise ValueError("not deb")
            for expected in ("debian-binary", "control.tar", "data.tar"):
                header = stream.read(60)
                if header[58:] != b"`\n" or header[:16].strip().rstrip(b"/").split(b".tar")[0] != expected.split(".tar")[0].encode():
                    raise ValueError("unexpected ar member")
                length = int(header[48:58])
                data = stream.read(length)
                if length % 2:
                    stream.read(1)
                if expected == "control.tar":
                    with tarfile.open(fileobj=io.BytesIO(data)) as control:
                        for item in control:
                            if item.name != "." and (not item.isfile() or "/" in item.name.removeprefix("./") or ".." in item.name):
                                raise ValueError("unexpected control file")
                if expected == "data.tar":
                    names = scan(io.BytesIO(data), "usr")
            if stream.read(1):
                raise ValueError("extra ar member")
            return names
        if filename.endswith(".zst"):
            return scan(stream, "ucrt64", True)
        return scan(stream, "arm-webos-linux-gnueabi_sdk-buildroot")
