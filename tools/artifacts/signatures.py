"""Check detached and cleartext signatures using a dedicated Git-for-Windows gpgv."""
import base64
import hashlib
from pathlib import Path
import re
import subprocess

PACKAGERS = {"87771331B3F1FF5263856A6D974C8BE49078F532",
             "5F944B027F7FE2091985AA2EFA11531AA0AA7F57"}
DEBIAN = {"B8B80B5B623EAB6AD8775C45B7C5D7D6350947F8",
          "04B54C3CDCA79751B16BC6B5225629DF75B188BD",
          "4D64FEC119C2029067D6E791F8D2585B8783D481"}
CMAKE = {"CBA23971357C2E6590D9EFD3EC8FEF3A7BFB4EDA"}


def keyring(root, *keys):
    binary = bytearray()
    for key in keys:
        data = key.read_bytes().replace(b"\r", b"")
        for block in re.findall(rb"-----BEGIN PGP PUBLIC KEY BLOCK-----.*?\n\n(.*?)\n-----END", data, re.S):
            binary.extend(base64.b64decode(b"".join(block.split(b"\n=")[0].split()), validate=True))
    if not binary:
        raise ValueError("no public keys")
    path = root / hashlib.sha256(binary).hexdigest()
    if not path.exists():
        with path.open("xb") as out:
            out.write(binary)
    if path.read_bytes() != binary:
        raise ValueError("keyring mismatch")
    return path


def verify(ring, allowed, *files):
    exe = Path.home() / "scoop/apps/git/current/usr/bin/gpgv.exe"
    proc = subprocess.run([exe, "--homedir", ".", "--keyring", "./" + ring.name,
                           "--status-fd", "1", *(p.name for p in files)],
                          cwd=ring.parent, capture_output=True)
    status = proc.stdout.decode("utf8", "replace")
    signatures = re.findall(r"^\[GNUPG:\] VALIDSIG (.+)$", status, re.M)
    if proc.returncode or not signatures or re.search(r"\] (EXP|REV|BAD|ERR)", status):
        raise ValueError(proc.stderr.decode(errors="replace")[:500])
    for signature in signatures:
        fields = signature.split()
        if fields[-1] not in allowed or fields[7] not in ("8", "9", "10"):
            raise ValueError(signature)
    return [sig.split()[-1] for sig in signatures]
