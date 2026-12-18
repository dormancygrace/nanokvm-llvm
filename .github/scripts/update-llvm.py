"""Update the LLVM archive pins from stable GitHub release metadata on stdin."""

import json
from pathlib import Path
import re
import sys


def version_tuple(version):
    return tuple(map(int, version.split(".")))


def main():
    release = json.load(sys.stdin)
    if release["draft"] or release["prerelease"]:
        return
    tag = re.fullmatch(r"llvmorg-([0-9]+\.[0-9]+\.[0-9]+)", release["tag_name"])
    if not tag:
        sys.exit(f"Unexpected LLVM release tag: {release['tag_name']!r}")

    fetch = Path("build/fetch")
    fetch_text = fetch.read_text()
    pin = re.search(r"/releases/download/llvmorg-([0-9]+\.[0-9]+\.[0-9]+)/", fetch_text)
    if not pin:
        sys.exit("LLVM version pin missing in build/fetch")
    current = pin[1]
    candidate = tag[1]
    if version_tuple(candidate) <= version_tuple(current):
        return

    digests = {asset["name"]: asset.get("digest") for asset in release["assets"]}
    updated_fetch = fetch_text
    for archive in ("llvm-project-{}.src.tar.xz", "LLVM-{}-Linux-X64.tar.xz"):
        name = archive.format(candidate)
        digest = digests.get(name)
        if not digest or not re.fullmatch(r"sha256:[0-9a-f]{64}", digest):
            sys.exit(f"Missing SHA-256 for {name} in {tag[0]}")
        pin_line = rf"^get {re.escape(archive.format(current))} [0-9a-f]{{64}}$"
        updated_fetch, count = re.subn(pin_line, f"get {name} {digest[7:]}", updated_fetch, flags=re.M)
        if count != 1:
            sys.exit(f"Expected one pin for {archive.format(current)} in build/fetch")

    # The extraction command also names the SDK archive.
    extract = f"tar xf LLVM-{current}-Linux-X64.tar.xz"
    if updated_fetch.count(extract) != 1:
        sys.exit("LLVM extraction command missing in build/fetch")
    updated_fetch = updated_fetch.replace(extract, extract.replace(current, candidate))
    changes = {fetch: updated_fetch.replace(f"llvmorg-{current}/", f"llvmorg-{candidate}/")}
    source_sha = digests[f"llvm-project-{candidate}.src.tar.xz"][7:]
    for filename in ("build/build", "build/package"):
        path = Path(filename)
        text = path.read_text()
        if current not in text:
            sys.exit(f"LLVM version pin missing in {filename}")
        if filename == "build/build":
            # Keep the standalone build's source verification in sync with fetch.
            text, count = re.subn(
                r'^echo "[0-9a-f]{64}  \$src"', f'echo "{source_sha}  $src"', text, flags=re.M
            )
            if count != 1:
                sys.exit("Expected one source checksum in build/build")
        changes[path] = text.replace(current, candidate)
    readme = Path("README.md")
    intro, section, rest = readme.read_text().partition("## Code generation")
    if not section or current not in intro:
        sys.exit("LLVM version missing in the README build instructions")
    changes[readme] = intro.replace(current, candidate) + section + rest

    for path, text in changes.items():
        path.write_text(text)
    print(candidate)


if __name__ == "__main__":
    main()
