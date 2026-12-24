"""Create a versioned OTTO source or Windows ZIP from an explicit file list."""
import argparse
import re
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parent.parent
VERSION = re.search(r"project\(OTTO VERSION ([\d.]+)", (ROOT / "CMakeLists.txt").read_text())[1]
DOCS = ["README.md", "BUILD.md", "HANDOFF.md"]
SOURCES = [".gitignore", ".clang-format", "CMakeLists.txt", "CMakePresets.json"]
SUFFIXES = {".hpp", ".h", ".cpp", ".py", ".sh", ".ps1", ".cmake", ".md", ".yml"}


def package(executable):
    out = ROOT / "artifacts"
    out.mkdir(exist_ok=True)
    paths = [ROOT / p for p in DOCS] + sorted((ROOT / "Notices").glob("*.txt"))
    if len(paths) != len(DOCS) + 3:
        raise SystemExit("Expected the three bundled dependency notices")
    if executable:
        if executable.name != "OTTO.exe" or not executable.is_file():
            raise SystemExit("Pass a built OTTO.exe to --windows")
        dest = out / f"OTTO-Windows-x64-{VERSION}.zip"
    else:
        dest = out / f"OTTO-Source-{VERSION}.zip"
        paths += [ROOT / p for p in SOURCES]
        for directory in ("src", "include", "cmake", "tests", "scripts", "ports/esp_idf", "ports/esp_idf/main"):
            folder = ROOT / directory
            files = folder.glob("*") if directory.startswith("ports/") else folder.rglob("*")
            paths += sorted(p for p in files if p.is_file() and
                            (p.suffix in SUFFIXES or p.name in {"CMakeLists.txt", "sdkconfig.defaults"}))
    with ZipFile(dest, "w", ZIP_DEFLATED, compresslevel=9) as archive:
        for path in paths:
            archive.write(path, path.relative_to(ROOT))
        if executable:
            archive.write(executable, "OTTO.exe")
    with ZipFile(dest) as archive:
        if archive.testzip() is not None:
            raise SystemExit("ZIP verification failed")
        print(f"{dest.name} contains {len(archive.namelist())} verified files")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--windows", type=Path, metavar="OTTO.exe")
    package(parser.parse_args().windows)
