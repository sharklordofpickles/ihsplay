"""Offline validator for M001.3 review records. Never grants execution rights."""
import hashlib
import json
import os
from pathlib import Path
import re
from urllib.parse import urlsplit


MANIFEST = Path(__file__).with_name("candidate.json")
PLATFORMS = {"windows-x64", "linux-x64", "webos-current", "webos-historical", "webos-tools"}


def cache_root():
    root = Path(os.environ["LOCALAPPDATA"]) / "IHSplay/cache/artifacts"
    if not root.resolve().is_relative_to(Path.home().resolve()):
        raise ValueError("cache outside user profile")
    return root


def unique(pairs):
    obj = dict(pairs)
    if len(obj) != len(pairs):
        raise ValueError("duplicate JSON key")
    return obj


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def validate(doc, root):
    require(type(doc["schema"]) is int and doc["schema"] == 1 and
            doc["kind"] == "candidate", "unsupported manifest")
    records = doc["artifacts"]
    require(isinstance(records, list) and records, "empty inventory")
    require(isinstance(doc["evidence"], dict), "evidence")
    for name, entry in doc["evidence"].items():
        h = entry["sha256"]
        require(re.fullmatch("[a-f0-9]{64}", h) and
                entry["url"].startswith("https://"), name)
        path = root / h
        require(not path.is_symlink() and digest(path) == h, "evidence: " + name)
    seen = {}
    for row in records:
        for key in ("id", "version", "url", "architecture", "abi", "host",
                    "target", "role", "license", "signature", "basis", "layout"):
            require(isinstance(row[key], str) and row[key].strip(), key)
        name = row["id"]
        require(name.casefold() not in seen and name not in doc["evidence"], "duplicate: " + name)
        seen[name.casefold()] = row
        url = urlsplit(row["url"])
        require(url.scheme == "https" and url.hostname and not url.username, name)
        require(row["platform"] in PLATFORMS and type(row["mandatory"]) is bool, name)
        require(row["host"] in {"windows-x64", "linux-x64"} and
                row["target"] in {"windows-x64", "linux-x64", "webos-arm"}, name)
        platform = row["platform"]
        require(row["host"] == ("windows-x64" if platform == "windows-x64" else "linux-x64")
                and row["target"] == ("webos-arm" if platform.startswith("webos") else platform),
                name)
        # Even authenticated bytes have not passed provisioning or ABI review.
        require(row["approved"] is False and row["status"] in
                {"authenticated", "digest-matched", "blocked"}, name)
        require(row["signature"] in {"verified", "not-established", "failed"}, name)
        if row["status"] == "authenticated":
            require(row["signature"] == "verified" and
                    re.fullmatch("[A-F0-9]{40}", row["signer"]), name)
            require(all(key in doc["evidence"] for key in row["proofs"]) and
                    row["proofs"], name)
        if row["signature"] == "failed" or row["layout"].startswith("rejected"):
            require(row["status"] == "blocked", name)
        h = row["calculatedSha256"]
        require(re.fullmatch("[a-f0-9]{64}", h) and row["expectedSha256"] == h, name)
        path = root / h
        require(not path.is_symlink() and path.is_file() and path.stat().st_size ==
                row["bytes"] and digest(path) == h, "cache mismatch: " + name)
        require(isinstance(row["depends"], list), name)
    for row in records:
        for dep in row["depends"]:
            target = seen.get(dep.casefold())
            require(target and dep == target["id"] and dep != row["id"] and
                    row["platform"] == target["platform"] and
                    (not row["mandatory"] or target["mandatory"]), "dependency: " + dep)


if __name__ == "__main__":
    try:
        data = json.loads(MANIFEST.read_text(encoding="utf8"), object_pairs_hook=unique)
        validate(data, cache_root())
    except (ValueError, KeyError, OSError, AttributeError, TypeError) as exc:
        raise SystemExit(f"Invalid candidate: {exc}") from exc
    print(f"{len(data['artifacts'])} candidate records match cache; no execution approvals")
