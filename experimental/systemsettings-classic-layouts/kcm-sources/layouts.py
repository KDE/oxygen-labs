# SPDX-License-Identifier: GPL-2.0-or-later
"""Build a resource manifest shared by the standalone app and KCM Stack."""
import csv
import hashlib
from pathlib import Path
import sys
import xml.etree.ElementTree as ET


def write_manifest(destination, *, watch=False):
    root = Path(__file__).resolve().parent
    edited = False
    # Use the original qrc paths so imports, subpages and assets keep working.
    tree = ET.Element("RCC")
    section = ET.SubElement(tree, "qresource", prefix="/")
    with (root / "modules.tsv").open() as stream:
        for row in csv.DictReader(stream, delimiter="\t"):
            if row["component"] == "Qt Widgets":
                continue
            folder = root / row["directory"] / "ui"
            if not (folder / "main.qml").is_file():
                raise SystemExit(f"Missing layout in {folder}")
            for path in sorted(folder.rglob("*")):
                if path.is_file() and path.suffix in {".qml", ".js", ".mjs", ".svg", ".png", ".jpg", ".webp", ".json"}:
                    alias = f'kcm/{row["module"]}/{path.relative_to(folder)}'
                    ET.SubElement(section, "file", alias=alias).text = str(path)

    for path in sorted((root / "templates").iterdir()):
        if path.suffix in {".qml", ".txt"}:
            ET.SubElement(section, "file", alias="oxygen/forms/" + path.name).text = str(path)

    # Compiled framework QML can hide changes to shared templates.
    with (root / "baseline/shared-layouts.tsv").open() as stream:
        for alias, file, original in csv.reader(stream, delimiter="\t"):
            path = root / file
            if hashlib.sha256(path.read_bytes()).hexdigest() != original:
                edited = True
                print(f"Using edited shared layout {file}", file=sys.stderr)
            ET.SubElement(section, "file", alias=alias).text = str(path)
    ET.ElementTree(tree).write(destination, encoding="utf-8")
    if watch:
        # A new subpage has no entry in the old resource file. Tell CMake
        # which directories to check for additions on incremental builds.
        folders = {Path(asset.text).parent for asset in section}
        print(";".join(str(folder / "*") for folder in sorted(folders)))
    return edited


if __name__ == "__main__":
    write_manifest(Path(sys.argv[1]), watch="--watch" in sys.argv)
