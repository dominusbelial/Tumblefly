# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the player guides and incoming README links without a network."""
import argparse
import re
import subprocess
from functools import lru_cache
from pathlib import Path
from urllib.parse import unquote, urlsplit

README = Path("README.md")
GUIDES = {README, Path("docs/MANUAL.md"), Path("docs/TUTORIAL.md"), Path("docs/PORTING.md")}


def catalogue(update):
    begin = "<!-- BEGIN generated presets -->\n"
    end = "<!-- END generated presets -->"
    text = README.read_text()
    if text.count(begin) != 1 or text.count(end) != 1 or text.index(begin) >= text.index(end):
        raise SystemExit("README.md needs one pair of generated preset markers")
    generated = subprocess.check_output(["build/readme-presets"], text=True)
    expected = text[:text.index(begin) + len(begin)] + generated + text[text.index(end):]
    if update:
        README.write_text(expected)
    elif text != expected:
        raise SystemExit("README.md preset catalogue differs from the engine. Run make readme-update")
    print("Preset catalogue matches the engine.")


def markdown(path):
    # The guides use ATX headings, inline links and fenced code examples.
    return re.sub(r"^```.*?^```[ \t]*$", "", path.read_text(), flags=re.M | re.S)


@lru_cache(None)
def anchors(path):
    text = markdown(path)
    ids = set(re.findall(r'<a (?:id|name)="([^"]+)"', text))
    for heading in re.findall(r"^#{1,6} +(.+)$", text, re.M):
        base = re.sub(r"[^\w -]", "", heading.lower()).replace(" ", "-")
        slug = base
        i = 0
        while slug in ids:
            i += 1
            slug = f"{base}-{i}"
        ids.add(slug)
    return ids


def check_links():
    files = set(GUIDES)
    for root in ("docs", "app", "tools"):
        files.update(Path(root).rglob("*.md"))
    links = fragments = 0
    errors = []
    for source in sorted(files):
        for href in re.findall(r"\]\(([^)\s]+)\)", markdown(source)):
            url = urlsplit(href)
            if url.scheme or url.netloc:
                continue
            path = source.parent / unquote(url.path) if url.path else source
            # Historical reports also link to untracked build artifacts.
            if source not in GUIDES and path.resolve() != README.resolve():
                continue
            links += 1
            if not path.is_file():
                errors.append(f"{source} missing file {href}")
            elif url.fragment:
                fragments += 1
                if unquote(url.fragment) not in anchors(path):
                    errors.append(f"{source} missing anchor {href}")
    table = README.read_text().partition("\n## Songs\n")[2].partition("\n## ")[0]
    songs = re.findall(r"^\| .*?\]\(([^)]+\.tfly)\)", table, re.M)
    expected = [str(p) for root in ("app/songs", "tests/fixtures") for p in Path(root).glob("*.tfly")]
    if sorted(songs) != sorted(expected):
        errors.append("List every built-in song and test fixture exactly once in the README song table")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"Checked {links} local links including {fragments} anchors and {len(songs)} song files.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--update", action="store_true")
    catalogue(parser.parse_args().update)
    check_links()
