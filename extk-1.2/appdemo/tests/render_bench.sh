#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Native Linux, GNU binutils, glibc. From extk-1.2/appdemo:
# make both CONF_X11=n RELEASE_BUILD=y OUTDIR=/path/to/OUTDIR
# CPU=8 ROUNDS=9 bash tests/render_bench.sh /path/to/OUTDIR /path/to/results
# PROFILE=1 adds isolated operations. SCALAR_BUILD, PACKED_BUILD, OLD_BUILD, PRIOR_BUILD
# can point to other ABI-compatible EXGL builds. Use MACH=a64 or arm on ARM.
set -euo pipefail
mach=${MACH:-x64}
export LC_ALL=C
build=$(cd -- "$1" && pwd)
mkdir -p "$2"
result=$(cd -- "$2" && pwd)
if [[ -n ${EXGL_FONTS:-} ]]; then
    export EXGL_FONTS=$(realpath "$EXGL_FONTS")
else
    export EXGL_FONTS="$build/appdemo_fb0_${mach}_exgl.fonts"
fi
export EXGL_IMAGES=$(realpath -m "${EXGL_IMAGES:-$build/appdemo_fb0_${mach}_exgl.images}")
for var in SCALAR_BUILD PACKED_BUILD OLD_BUILD PRIOR_BUILD; do
    if [[ -n ${!var:-} ]]; then export "$var=$(realpath "${!var}")"; fi
done
cd -- "$(dirname -- "$0")/.."
python3 - "$build" "$result" <<'PY'
import csv, hashlib, math, os, platform, re, subprocess, sys, tempfile
from collections import defaultdict
from pathlib import Path
from statistics import median

build, dest = map(Path, sys.argv[1:])
rounds = int(os.getenv("ROUNDS", "9"))
cpu = os.getenv("CPU")
assert rounds >= 1
mach = os.getenv("MACH", "x64")
assert mach in ("x64", "a64", "arm")
profile = os.getenv("PROFILE") == "1"
builds = {"cairo": build, "exgl": build}
for label in ("old", "prior", "scalar", "packed"):
    if os.getenv(label.upper() + "_BUILD"):
        builds[label] = Path(os.environ[label.upper() + "_BUILD"]).resolve()
variants = list(builds)
fonts = Path(os.environ["EXGL_FONTS"])
cases = ("full", "button", "title", "toy", "image")

if profile:
    cases += ("copy", "over75", "over128", "over37", "over173", "over229", "varying",
              "mixed", "mixed173", "scroll", "direct", "surface", "gray", "zoom")

def run(args):
    return subprocess.check_output(args, text=True)

def csvout(name, header, rows):
    with (dest / (name + ".csv")).open("w", newline="") as f:
        w = csv.writer(f)
        w.writerow(header.split(","))
        w.writerows(rows)

def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

times, memory, alloc, sizes, repair = [], [], [], [], []
config = [platform.platform(), run(["g++", "--version"]).splitlines()[0],
          f"cpu={cpu or 'unbound'} rounds={rounds} canvas=800x480",
          "APPDEMO_BG_ALPHA=" + os.getenv("APPDEMO_BG_ALPHA", ""),
          "PIXMAN_DISABLE=" + os.getenv("PIXMAN_DISABLE", "")]
with tempfile.TemporaryDirectory() as temp:
    bench = Path(temp)
    for v in variants:
        root = builds[v]
        suffix = "_fb0_" + mach + ("_exgl" if v != "cairo" else "")
        obj = root / ("appdemo" + suffix) / "src"
        exe = root / ("appdemo" + suffix + "_a.bin")
        core = root / ("libex2_fb0_" + mach + ".a")
        # Preserve the app's globals and compiled callbacks. Replace just main.
        renamed = bench / (v + ".o")
        run(["objcopy", "--redefine-sym", "main=appdemo_original_main", obj / "appdemo.o", renamed])
        objs = [renamed] + sorted(p for p in obj.rglob("*.o") if p.name != "appdemo.o")
        if v == "cairo": objs.append(obj.parent / "appcommon/appgl.o")
        stamp = obj.parent / ".cxx-profile"
        settings = stamp.read_text().split() if stamp.exists() else ["y", "y"]
        rtti, exceptions, *_ = settings
        codecs = settings[5:] if v == "cairo" else settings[5:-1]
        for mode in ("time", "audit"):
            extra = ["-DCONF_CAIRO=1"] if v == "cairo" else []
            if rtti == "n": extra.append("-fno-rtti")
            if exceptions == "n": extra.append("-fno-exceptions")
            for name, enabled in zip(("GIF", "TIFF"), codecs):
                if enabled == "n": extra.append("-DEX_NO_" + name)
            if mach in ("a64", "arm"):
                extra.append("-DSTDCPP_EABI")
            if profile:
                extra.append("-DRENDER_PROFILE")
            if mode == "audit":
                extra.append("-DRENDER_COUNT")
            libs = [] if v != "cairo" else ["-lcairo", "-lfreetype"]
            run(["g++", "-std=c++17", "-Wall", "-O2", "-D_DEBUG", "-DDPRINT",
                 "-DEX2DEMO", "-I../libex2/excu", "-I../libex2/exgl", "-I../libex2/extk", "-Isrc", *extra, "tests/render_bench.cpp",
                 *objs, core, "-rdynamic", "-lpng16", "-ljpeg", "-lz", "-lpthread", "-lm",
                 *libs, "-o", bench / (v + "-" + mode)])
        stripped = bench / (v + ".stripped")
        run(["strip", "-s", "-o", stripped, exe])
        secs = run(["size", exe]).splitlines()[-1].split()[:3]
        libs = re.findall(r"Shared library: \[(.*?)\]", run(["readelf", "-d", exe]))
        if v != "cairo":
            assert not any(("cairo" in x or "freetype" in x) for x in libs)
            assets = [fonts]
        else:
            assets = [Path("res/font") / (face + ".ttf") for face in
                      ("NanumGothic", "NanumGothicBold", "NanumSquareB", "NanumSquareEB")]
        images = [Path("res/img/S01090.bmp"), Path("res/img/S01051.PNG")]
        if v != "cairo" and len(settings) >= 6 and settings[-1] == "y":
            images = [Path(os.environ["EXGL_IMAGES"])]
        sizes.append([v, core.stat().st_size, exe.stat().st_size, stripped.stat().st_size, *secs,
                      sum(p.stat().st_size for p in assets), sum(p.stat().st_size for p in images), " ".join(libs)])
        for path in [exe, core, *assets, *images]:
            config.append(f"{digest(path)}  {v}/{path.name}")
    for p in map(Path, ("tests/render_bench.cpp", "tests/render_bench.sh", "tests/render_alloc.h",
                        "res/img/S01090.bmp", "res/img/S01051.PNG")):
        config.append(f"{digest(p)}  {p.name}")
    (dest / "conditions.txt").write_text("\n".join(config) + "\n")
    csvout("size", "variant,archive,elf,stripped,text,data,bss,font_files,image_files,needed", sizes)

    def trial(v, mode, r):
        cmd = ["taskset", "-c", cpu] if cpu else []
        cmd.append(bench / (v + "-" + mode))
        if r == 1:
            cmd.append(dest / (v + ".argb"))
        for line in run(cmd).splitlines():
            kind, *fields = line.split(",")
            if kind == "time":
                times.append([v, r, fields[0], int(fields[1]), int(fields[2])])
            elif kind == "mem":
                memory.append([v, r, fields[0], *map(int, fields[1:])])
            elif kind == "alloc":
                alloc.append([v, fields[0], *map(int, fields[1:])])
            elif kind == "repair":
                repair.append([v, int(fields[0])])
    for v in variants:
        trial(v, "audit", 0)
    csvout("alloc", "variant,case,frames,alloc_calls,free_calls,requested_bytes", alloc)
    assert len(alloc) == (1 + len(cases)) * len(variants)
    for r in range(1, rounds + 1):
        start = (r-1) % len(variants)
        for v in variants[start:] + variants[:start]:
            trial(v, "time", r)

csvout("times", "variant,round,case,frame,ns", times)
csvout("memory", "variant,round,phase,rss_kib,pss_kib,private_kib", memory)
csvout("repair", "variant,max_delta", repair)
assert len(repair) == len(variants)
assert len(memory) == len(variants) * rounds * 3
by_case = defaultdict(list)
for v, r, kind, _, ns in times:
    by_case[v, kind, r].append(ns)

summary = []
for kind in cases:
    for v in variants:
        medians, tails = [], []
        for r in range(1, rounds + 1):
            ns = sorted(by_case[v, kind, r])
            assert len(ns) == 96 and min(ns) > 0
            medians.append(median(ns))
            tails.append(ns[math.ceil(.95 * len(ns)) - 1])
        summary.append([kind, v, rounds, len(ns), median(medians) / 1e3,
                        median(tails) / 1e3, round(1e9 / median(medians), 2)])
csvout("summary", "case,variant,rounds,frames_per_round,p50_us,p95_us,draws_per_sec", summary)
print((dest / "summary.csv").read_text().strip())

a, b = [(dest / (v + ".argb")).read_bytes() for v in ("cairo", "exgl")]
for v in variants[2:]:
    if (dest / (v + ".argb")).read_bytes() != b:
        sys.exit("EXGL output mismatch: " + v)
assert len(a) == len(b) == 800 * 480 * 4
if profile:
    hashes = []
    for kind in ("over173", "mixed173", "direct", "surface", "gray", "zoom"):
        ref = (dest / ("exgl.argb." + kind)).read_bytes()
        assert len(ref) == len(b)
        for v in variants:
            path = dest / (v + ".argb." + kind)
            if kind in ("direct", "surface") and path.read_bytes() != (dest / "exgl.argb.direct").read_bytes():
                sys.exit(f"Direct/surface OVER mismatch: {v} {kind}")
            if (v != "cairo" or kind in ("gray", "zoom")) and path.read_bytes() != ref:
                sys.exit(f"{kind} output mismatch: {v}")
            hashes.append([kind, v, digest(path)])
    csvout("alpha_pixels", "case,variant,sha256", hashes)
# Little-endian ARGB32, compare individual B/G/R channels and alpha separately.
regions = {"full": (0, 0, 800, 480), "title": (0, 0, 800, 36),
           "button": (28, 92, 112, 36), "toy": (160, 188, 480, 80),
           "image_only": (160, 80, 480, 108)}
quality = []
for label, (x, y, w, h) in regions.items():
    total = large = unequal = alpha = worst = 0
    for j in range(y, y+h):
        for i in range((j * 800 + x)*4, (j * 800 + x + w)*4, 4):
            db, dg, dr = [abs(a[i+k] - b[i+k]) for k in range(3)]
            delta = max(db, dg, dr)
            worst = max(worst, delta)
            large += delta > 8
            unequal += delta > 0
            alpha += a[i+3] != b[i+3]
            total += db + dg + dr
    quality.append([label, w*h, unequal, large, alpha, round(total/(3*w*h), 4), worst])
csvout("quality", "region,pixels,rgb_unequal,rgb_max_gt8,alpha_unequal,rgb_mae_255,rgb_max", quality)
if any(delta > 1 for _, delta in repair):
    sys.exit("Partial draw differs from a complete repaint. See repair.csv.")
if any(row[3:] != [0, 0, 0] for row in alloc if row[0] != "cairo"):
    sys.exit("Unexpected EXGL heap traffic during rendering. See alloc.csv.")
print("Results:", dest)
PY
