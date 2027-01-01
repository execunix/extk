#!/usr/bin/env python3
# Copyright (C) 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
"""Package the Linux and Windows libec2 sources and their standalone checks."""

import argparse
import hashlib
import json
from pathlib import Path
import re
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo


ROOT = Path(__file__).resolve().parents[1]
# Keep the export explicit. A compiler or a recursive directory scan would
# either miss another platform's files or pick up unrelated GUI dependencies.
COMMON = """excallback exdebug exiconv exlink exmemory exmodule exobject exoverlap explat
            exserial exsocket exstream exthread extimer extools exwatch""".split()
HEADERS = COMMON + "excu2 excompat exconfig exmacro extypes".split()
SOURCES = COMMON + ["explat_posix", "explat_w32", "exwatch_w32"]
TESTS = "core_runtime.cpp watch_common.cpp stream_fixed.cpp stream_storage.cpp watch_alloc.h".split()


def inputs():
    makefile = (ROOT / "libex2/core.mk").read_text(encoding="utf-8")
    if set(re.findall(r"\b(\w+)\.cpp\b", makefile)) != set(SOURCES):
        raise ValueError("Review the SDK source list against libex2/core.mk")
    for name in ("LICENSE", "LICENSE-MIT"):
        yield name, ROOT.parent / name
    for name in ("SDK.md", "SDK.en.md"):
        yield name, ROOT / "libex2" / name
    for name in ("core.mk", "profile.mk"):
        yield "libex2/" + name, ROOT / "libex2" / name
    for modules, suffix in ((HEADERS, ".h"), (SOURCES, ".cpp")):
        for module in modules:
            name = "libex2/excu/" + module + suffix
            yield name, ROOT / name
    for name in ("config.mk", "depend.mk"):
        yield "mkcore/" + name, ROOT / "mkcore" / name
    for name in TESTS:
        yield "appdemo/tests/" + name, ROOT / "appdemo/tests" / name


def write(archive, name, data):
    # Fixed timestamps and modes keep identical exports reproducible.
    info = ZipInfo("libec2/" + name)
    info.create_system = 3
    info.external_attr = 0o100644 << 16
    archive.writestr(info, data, compress_type=ZIP_DEFLATED)


def package(output):
    files = []
    review = {
        "status": "pending review",
        "source_notice": "Keep per-file notices. Core and build rules: MPL-2.0 (LICENSE). Tests: MIT (LICENSE-MIT).",
        "checks": [
            "Review origin, contributor permissions and all notices for the intended distribution.",
            "Verify the MPL source availability and retain the MIT notice with the tests.",
            "Check the actual toolchain, linked libraries and runtime redistribution terms.",
        ],
        "dependencies_to_check": {
            "build": ["GNU Make", "C++17 toolchain and runtime", "lock-free 64-bit atomics"],
            "linux": ["libc", "POSIX threads", "iconv", "Linux kernel APIs"],
            "windows": ["MinGW-w64 POSIX runtime", "Win32 APIs", "Winsock 2"],
        },
        "files": files,
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=output.parent) as tmp:
        staging = Path(tmp) / "core.zip"
        with ZipFile(staging, "w") as archive:
            for name, path in sorted(inputs()):
                if path.is_symlink() or not path.is_file():
                    raise ValueError(f"Missing or indirect SDK input: {name}")
                data = path.read_bytes()
                header = data[:1024].decode("utf-8", "replace")
                files.append({
                    "path": name,
                    "bytes": len(data),
                    "sha256": hashlib.sha256(data).hexdigest(),
                    "spdx": re.findall(r"(?m)^ *[*#] *SPDX-License-Identifier: *(.+)$", header),
                    "attribution": re.findall(r"(?m)^ *[*#] *(Copy(?:right|left) .+)$", header),
                })
                write(archive, name, data)
            write(archive, "REVIEW.json", (json.dumps(review, indent=2) + "\n").encode())
        staging.replace(output)
    print(f"Packaged {len(files)} files and REVIEW.json in {output}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True, help="destination .zip file")
    args = parser.parse_args()
    if args.output.suffix.lower() != ".zip":
        parser.error("--output must name a .zip file")
    try:
        package(args.output)
    except (ValueError, OSError) as error:
        parser.error(str(error))
