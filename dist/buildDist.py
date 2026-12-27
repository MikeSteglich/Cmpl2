#!/usr/bin/env python3
#
# Baut eine CMPL-Distribution fuer das Betriebssystem, auf dem das Skript
# laeuft (Windows, Linux oder macOS):
#
#   1. cmpl aus src/ kompilieren (in einer Kopie unter dist/build, damit
#      Objekte und bin/cmpl des Arbeitsstands unberuehrt bleiben)
#   2. HiGHS als statisches Binary von github.com/ERGO-Code/HiGHS holen
#   3. SCIP als Binary mit seinen Bibliotheken von github.com/scipopt/scip holen
#   4. cmplStarter mit Nuitka zu einem eigenstaendigen Binary bauen
#   5. die IDE Cmpl Studio (Projekt CmplIde, Flutter) bauen
#   6. alles zusammenstellen, testen und als Archiv nach dist/out packen
#
# Ein Cross-Build ist nicht moeglich (Flutter und Nuitka bauen nur fuer das
# eigene System), fuer drei Plattformen laeuft das Skript also dreimal.
#
# Aufruf:  python3 dist/buildDist.py [Optionen]      (Optionen: --help)
#
# Voraussetzungen siehe dist/README.md.

import argparse
import hashlib
import io
import os
import platform
import re
import shutil
import stat
import subprocess
import sys
import tarfile
import time
import urllib.request
import zipfile
from pathlib import Path

DISTDIR = Path(__file__).resolve().parent
CMPLDIR = DISTDIR.parent
PROJECTS = CMPLDIR.parent
RESOURCES = DISTDIR / "resources"

HIGHS_VERSION = "1.15.1"
HIGHS_URL = "https://github.com/ERGO-Code/HiGHS/releases/download/v{ver}/highs-{ver}-{asset}"
# macOS: HiGHS built from its sources - the binaries of the release need the macOS they were built on (26)
HIGHS_SOURCE_URL = "https://github.com/ERGO-Code/HiGHS/archive/refs/tags/v{ver}.tar.gz"
SCIP_VERSION = "10.1.0"
SCIP_URL = "https://github.com/scipopt/scip/releases/download/v{ver}/scipoptsuite-{ver}-{asset}"
# licenses of programs of the suite that are not part of the distribution
SCIP_NOT_SHIPPED = {"gcg", "ug", "highs"}
IDE_NAME = "Cmpl Studio"                              # Programmname der IDE (Projekt CmplIde, Dart-Paket cmpl_ide)
MACOS_MIN = "14.0"                                    # as numpy in the computing core of LogisticsLab
PYCMPL_REPO = "https://github.com/MikeSteglich/pyCmpl.git"
PYCMPL_DEFAULT = "v3.1.0"

# Dateien aus Cmpl2/bin, die unveraendert in die Distribution gehen
BIN_FILES = ["modules.opt", "solversel.opt", "cmplstd.cmpl", "gurobiCmpl.py"]

# Visual C++ Runtime, die eine Flutter-Windows-App braucht, aber nicht mitbringt
VC_RUNTIME = ["msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll"]

SMOKE_MODEL = """\
variables:
    x[1..2]: integer[0..];
objectives:
    profit: 3*x[1] + 2*x[2] -> max;
constraints:
    x[1] + x[2] <= 4;
    x[1] + 3*x[2] <= 6;
    x[1] <= 3;
"""

# quadratisch: prueft auch den MPS-Export (QCMATRIX) und Ipopt
SMOKE_MODEL_QP = """\
variables:
    x: real[0..10];
    y: real[0..10];
objectives:
    f: x + y -> max;
constraints:
    c1: x^2 + y^2 <= 8;
"""


class BuildError(Exception):
    pass


# ---------------------------------------------------------------- Hilfen

def log(msg):
    print("\n==> " + msg, flush=True)


def run(cmd, cwd=None, env=None, capture=False):
    print("    $ " + " ".join(str(c) for c in cmd), flush=True)
    try:
        res = subprocess.run([str(c) for c in cmd], cwd=cwd, env=env, text=True,
                             stdout=subprocess.PIPE if capture else None,
                             stderr=subprocess.STDOUT if capture else None)
    except FileNotFoundError:
        raise BuildError(f"Programm nicht gefunden: {cmd[0]}")
    if res.returncode != 0:
        if capture:
            print(res.stdout)
        raise BuildError(f"Fehlgeschlagen ({res.returncode}): {' '.join(str(c) for c in cmd)}")
    return res.stdout if capture else None


def which(*names):
    for n in names:
        p = shutil.which(n)
        if p:
            return p
    return None


def make_executable(path):
    path.chmod(path.stat().st_mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)


def download(url, cache):
    """Laedt url in die Datei cache; ein abgebrochener Download hinterlaesst dort nichts."""
    cache.parent.mkdir(parents=True, exist_ok=True)
    tmp = cache.with_name(cache.name + ".part")
    try:
        with urllib.request.urlopen(url) as r, open(tmp, "wb") as f:
            shutil.copyfileobj(r, f)
    except OSError as e:
        raise BuildError(f"Download fehlgeschlagen: {url}: {e}")
    tmp.rename(cache)


def copy_tree(src, dst):
    shutil.copytree(src, dst, symlinks=True, dirs_exist_ok=True)


class Target:
    """Betriebssystem und Architektur, fuer die gebaut wird (= das eigene)."""

    def __init__(self):
        s = platform.system()
        self.os = {"Darwin": "macos", "Windows": "windows", "Linux": "linux"}.get(s)
        if not self.os:
            raise BuildError(f"Nicht unterstuetztes System: {s}")
        m = platform.machine().lower()
        self.arch = {"amd64": "x86_64", "x64": "x86_64", "aarch64": "arm64"}.get(m, m)
        self.exe = ".exe" if self.is_win else ""

    is_win = property(lambda self: self.os == "windows")
    is_mac = property(lambda self: self.os == "macos")
    is_linux = property(lambda self: self.os == "linux")

    def __str__(self):
        return f"{self.os}-{self.arch}"


def cmpl_version():
    hh = (CMPLDIR / "src/Control/MainControl.hh").read_text(errors="replace")
    m = re.search(r'#define\s+CMPL_VERSION\s+"([^"]+)"', hh)
    return m.group(1) if m else "unknown"


def ide_version(args):
    """Cmpl Studio hat eine eigene Versionsnummer, unabhaengig von cmpl."""
    m = re.search(r"^version:\s*([0-9.]+)", (Path(args.ide_src) / "pubspec.yaml").read_text(), re.M)
    if not m:
        raise BuildError(f"keine Version in {args.ide_src}/pubspec.yaml")
    return m.group(1)


# ---------------------------------------------------------------- 1. cmpl

def build_cmpl(t, work, args):
    log("cmpl kompilieren")
    src = work / "src"
    if args.clean and src.exists():
        shutil.rmtree(src)
    # Kopie ohne Objekte; copy2 behaelt die Zeitstempel, so dass ein
    # erneuter Lauf inkrementell baut
    shutil.copytree(CMPLDIR / "src", src, dirs_exist_ok=True,
                    ignore=shutil.ignore_patterns("*.o", "*.d", ".DS_Store", "build"))

    make = which("make", "mingw32-make") if t.is_win else which("make")
    if not make:
        raise BuildError("make nicht gefunden" + (" (MSYS2/MinGW installieren)" if t.is_win else ""))

    cxx = os.environ.get("CXX") or ("clang++" if t.is_mac else "g++")
    cxxflags = "-std=c++14 -O2 -DSTANDALONE -DPROTO -DCHDIR -w"
    libs = ""
    cmakeflags = ""                                      # library for Excel files, src/XlsData
    if t.is_mac:
        cmakeflags = "-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0"
        cxxflags += " -mmacosx-version-min=11.0"
        libs = "-mmacosx-version-min=11.0"
    elif t.is_linux:
        libs = "-static-libstdc++ -static-libgcc"
    elif t.is_win:
        libs = "-static"

    out = work / "cmpl-bin" / "cmpl"
    out.parent.mkdir(parents=True, exist_ok=True)
    run([make, "-C", src, f"-j{args.jobs}", f"CXX={cxx}", f"CXXFLAGS={cxxflags}",
         f"LIBS={libs}", f"CMAKEFLAGS={cmakeflags}", f"OUTPUT={out.as_posix()}"])

    binary = out.with_name("cmpl" + t.exe)
    if not binary.exists():
        raise BuildError(f"cmpl-Binary nicht entstanden: {binary}")
    if not t.is_win:
        run(["strip", binary] if t.is_linux else ["strip", "-x", binary])
    return binary


# ---------------------------------------------------------------- 2. HiGHS

def highs_asset(t):
    if t.is_mac:
        return "arm-apple-static-mit.tar.gz"          # universal: arm64 + x86_64
    a = {"x86_64": "x86_64", "arm64": "aarch64"}.get(t.arch)
    if not a:
        raise BuildError(f"Kein HiGHS-Binary fuer {t}, bitte --highs angeben")
    if t.is_linux:
        return f"{a}-linux-gnu-static-mit.tar.gz"
    return f"{a}-windows-static-mit.zip"


def fetch_highs(t, work, args):
    """Liefert das Verzeichnis mit highs(.exe) und den Lizenzdateien."""
    dest = work / "highs"
    if dest.exists():
        shutil.rmtree(dest)
    dest.mkdir(parents=True)

    if args.highs:
        log(f"HiGHS aus {args.highs}")
        src = Path(args.highs)
        shutil.copy2(src, dest / ("highs" + t.exe))
        for f in ("LICENSE.txt", "README.md", "AUTHORS"):
            if (src.parent / f).exists():
                shutil.copy2(src.parent / f, dest / f)
        return dest

    if t.is_mac:
        return build_highs_mac(dest, args.highs_version)

    asset = highs_asset(t)
    url = HIGHS_URL.format(ver=args.highs_version, asset=asset)
    cache = DISTDIR / "cache" / f"highs-{args.highs_version}-{asset}"
    if not cache.exists():
        log(f"HiGHS {args.highs_version} laden: {url}")
        download(url, cache)
    else:
        log(f"HiGHS {args.highs_version} aus dem Cache: {cache.name}")

    # nur die benoetigten Dateien auspacken (keine Pfade aus dem Archiv uebernehmen)
    wanted = {f"bin/highs{t.exe}": "highs" + t.exe,
              "share/doc/HIGHS/LICENSE.txt": "LICENSE.txt",
              "share/doc/HIGHS/README.md": "README.md",
              "share/doc/HIGHS/AUTHORS": "AUTHORS"}
    found = set()
    if asset.endswith(".zip"):
        with zipfile.ZipFile(cache) as z:
            for name in z.namelist():
                key = name.lstrip("./")
                if key in wanted:
                    (dest / wanted[key]).write_bytes(z.read(name))
                    found.add(key)
    else:
        with tarfile.open(cache) as tf:
            for m in tf.getmembers():
                key = m.name.lstrip("./")
                if key in wanted and m.isfile():
                    (dest / wanted[key]).write_bytes(tf.extractfile(m).read())
                    found.add(key)
    if f"bin/highs{t.exe}" not in found:
        raise BuildError(f"bin/highs{t.exe} nicht in {cache.name}")
    if not t.is_win:
        make_executable(dest / "highs")
    return dest


def build_highs_mac(dest, version):
    """macOS: HiGHS from its sources with cmake - universal (arm64 + x86_64), static, for macOS MACOS_MIN and newer;
    the result in dist/cache (built once per version)."""
    cache = DISTDIR / "cache" / f"highs-{version}-macos{MACOS_MIN}-universal"
    if not (cache / "highs").exists():
        if shutil.which("cmake") is None:
            raise BuildError("cmake fehlt (HiGHS fuer macOS aus den Quellen) - z. B. brew install cmake")
        log(f"HiGHS {version} aus den Quellen bauen (macOS ab {MACOS_MIN}, arm64 + x86_64)")
        archive = DISTDIR / "cache" / f"highs-{version}-source.tar.gz"
        if not archive.exists():
            download(HIGHS_SOURCE_URL.format(ver=version), archive)
        work = cache.with_name(cache.name + ".work")
        if work.exists():
            shutil.rmtree(work)
        work.mkdir(parents=True)
        with tarfile.open(archive) as tf:
            tf.extractall(work, filter="data")
        src = next(p for p in work.iterdir() if p.is_dir())
        build = work / "build"
        run(["cmake", "-S", src, "-B", build, "-DCMAKE_BUILD_TYPE=Release", "-DBUILD_SHARED_LIBS=OFF",
             "-DBUILD_TESTING=OFF", f"-DCMAKE_OSX_DEPLOYMENT_TARGET={MACOS_MIN}",
             "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64"])
        run(["cmake", "--build", build, "--target", "highs-bin", "--parallel", str(os.cpu_count() or 4)])
        # the program (target highs-bin, output name highs) - the target highs is the library
        binary = next((p for p in build.rglob("highs") if p.is_file() and os.access(p, os.X_OK)), None)
        if binary is None:
            raise BuildError("highs-Binary nicht entstanden")
        cache.mkdir(parents=True, exist_ok=True)
        shutil.copy2(binary, cache / "highs")
        run(["strip", "-x", cache / "highs"])
        for f in ("LICENSE.txt", "THIRD_PARTY_NOTICES.md", "README.md", "AUTHORS"):
            if (src / f).exists():
                shutil.copy2(src / f, cache / f)
        shutil.rmtree(work)
    else:
        log(f"HiGHS {version} (macOS ab {MACOS_MIN}) aus dem Cache: {cache.name}")
    for f in cache.iterdir():
        shutil.copy2(f, dest / f.name)
    make_executable(dest / "highs")
    return dest


# ---------------------------------------------------------------- 3. SCIP

def scip_asset(t):
    asset = {"macos-arm64": "macos13-arm64.tgz",      # ab macOS 13, nur Apple Silicon
             "linux-x86_64": "glibc2_28-amd64.tgz",
             "linux-arm64": "glibc2_28-aarch64.tgz",
             "windows-x86_64": "win-x64.zip"}.get(str(t))
    if not asset:
        raise BuildError(f"Kein SCIP-Binary fuer {t}, bitte --scip oder --no-scip angeben")
    return asset


def scip_needed_libs(exe, libs):
    """Namen der Bibliotheken aus libs (Name -> Inhalt oder Ziel eines Symlinks), die exe direkt oder indirekt
    laedt. Gesucht werden die Namen in den Binaries, das geht fuer Mach-O, ELF und PE gleich."""
    needed, todo = set(), [exe]
    while todo:
        data = todo.pop().lower()
        for name, content in libs.items():
            if name not in needed and name.lower().encode() in data:
                needed.add(name)
                # Symlink: sein Ziel wird ueber den Namen gefunden
                todo.append(content.encode() if isinstance(content, str) else content)
    return needed


def scip_read_archive(cache):
    """Dateien des Pakets ohne das oberste Verzeichnis: Pfad -> Inhalt, bei Symlinks -> Ziel (str)."""
    def wanted(p):
        return len(p) > 1 and (p[0] in ("bin", "lib", "lib64") and len(p) == 2 and not p[1].endswith((".a", ".lib"))
                               or p[:2] == ["share", "licenses"])
    files = {}
    if cache.suffix == ".zip":
        with zipfile.ZipFile(cache) as z:
            for i in z.infolist():
                p = i.filename.split("/")[1:]
                if not i.is_dir() and wanted(p):
                    files["/".join(p)] = z.read(i)
    else:
        with tarfile.open(cache) as tf:
            for m in tf:
                p = m.name.split("/")[1:]
                if not wanted(p):
                    continue
                if m.isfile():
                    files["/".join(p)] = tf.extractfile(m).read()
                elif m.issym():
                    files["/".join(p)] = m.linkname
    if any(".." in f.split("/") or "\\" in f for f in files):
        raise BuildError(f"Unerwartete Pfade in {cache.name}")
    return files


def scip_read_conda(version):
    """macOS mit Intel-Prozessor: Dateien aus den Paketen von conda-forge in resources/scip-macos-x86_64.txt, wie
    scip_read_archive. Lizenzen liegen dort je Paket (info/licenses)."""
    packages = [line.split() for line in (RESOURCES / "scip-macos-x86_64.txt").read_text().splitlines()
                if line.strip() and not line.startswith("#")]
    if not packages[0][0].split("/")[-1].startswith(f"scip-{version}-"):
        raise BuildError(f"resources/scip-macos-x86_64.txt ist nicht fuer SCIP {version}")
    if shutil.which("zstd") is None:
        raise BuildError("zstd fehlt (Pakete von conda-forge) - z. B. brew install zstd")
    files, origin, licenses = {}, {}, {}
    for url, sha in packages:
        cache = DISTDIR / "cache" / url.split("/")[-1]
        if not cache.exists():
            download(url, cache)
        if hashlib.sha256(cache.read_bytes()).hexdigest() != sha:
            cache.unlink()
            raise BuildError(f"Pruefsumme falsch: {cache.name}")
        package = cache.name.rsplit("-", 2)[0]
        with zipfile.ZipFile(cache) as z:
            for part in z.namelist():
                if not part.endswith(".tar.zst"):
                    continue
                data = subprocess.run(["zstd", "-dc"], input=z.read(part), stdout=subprocess.PIPE, check=True).stdout
                with tarfile.open(fileobj=io.BytesIO(data)) as tf:
                    for m in tf:
                        p = m.name.split("/")
                        if p[:2] == ["info", "licenses"] and m.isfile():
                            licenses.setdefault(package, {})["/".join(p[2:])] = tf.extractfile(m).read()
                        elif len(p) == 2 and (m.name == "bin/scip" or p[0] == "lib" and p[1].endswith(".dylib")):
                            if m.isfile():
                                files[m.name] = tf.extractfile(m).read()
                            elif m.issym():
                                files[m.name] = m.linkname
                            origin[m.name] = package
    if any(".." in f.split("/") for f in [*files, *(n for l in licenses.values() for n in l)]):
        raise BuildError("Unerwartete Pfade in den Paketen von conda-forge")
    return files, origin, licenses


def fetch_scip(t, work, args):
    """Liefert das Verzeichnis mit bin/scip(.exe), den benoetigten Bibliotheken und den Lizenzen. Die Aufteilung
    des Pakets bleibt, weil scip seine Bibliotheken relativ zum Programm sucht (../lib, ../lib64, Windows: bin)."""
    dest = work / "scip"
    if dest.exists():
        shutil.rmtree(dest)

    if args.scip:
        log(f"SCIP aus {args.scip}")
        if not (Path(args.scip) / "bin" / ("scip" + t.exe)).exists():
            raise BuildError(f"bin/scip{t.exe} nicht in {args.scip}")
        copy_tree(args.scip, dest)
        return dest

    version = args.scip_version
    conda = str(t) == "macos-x86_64"
    if conda:
        log(f"SCIP {version} von conda-forge")
        cache = RESOURCES / "scip-macos-x86_64.txt"
        files, origin, licenses = scip_read_conda(version)
    else:
        asset = scip_asset(t)
        url = SCIP_URL.format(ver=version, asset=asset)
        cache = DISTDIR / "cache" / f"scipoptsuite-{version}-{asset}"
        if not cache.exists():
            log(f"SCIP {version} laden: {url}")
            download(url, cache)
        else:
            log(f"SCIP {version} aus dem Cache: {cache.name}")
        files = scip_read_archive(cache)
    exe = f"bin/scip{t.exe}"
    if exe not in files:
        raise BuildError(f"{exe} nicht in {cache.name}")
    libs = {f.split("/")[1]: f for f in files if re.search(r"\.dylib$|\.dll$|\.so(\.|$)", f)}
    needed = scip_needed_libs(files[exe], {n: files[f] for n, f in libs.items()})

    out = {exe: files[exe]}
    out.update((libs[n], files[libs[n]]) for n in needed)
    for f, content in files.items():
        if f.startswith("share/licenses/") and f.split("/")[2] not in SCIP_NOT_SHIPPED:
            out["licenses/" + f.split("/", 2)[2]] = content
    if conda:
        for package in sorted({origin[f] for f in out}):
            if not licenses.get(package):
                print(f"    WARNUNG: kein Lizenztext im Paket {package} - genannt in NOTICE.txt")
            out.update((f"licenses/{package}/{f}", content) for f, content in licenses.get(package, {}).items())
    for f, content in out.items():
        path = dest / f
        path.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(content, str):
            if "/" in content:
                raise BuildError(f"Unerwarteter Symlink in {cache.name}: {f} -> {content}")
            path.symlink_to(content)
        else:
            path.write_bytes(content)
    if t.is_win:
        copy_vc_runtime(dest / "bin", "SCIP")
    else:
        make_executable(dest / exe)
    notice = (RESOURCES / "scip-NOTICE.txt").read_text()
    if conda:
        a = "unchanged, from the binary package of the release:\n\n    https://github.com/scipopt/scip/releases/tag/v@VERSION@\n"
        if a not in notice:
            raise BuildError("scip-NOTICE.txt passt nicht zu conda-forge")
        urls = [line.split()[0] for line in cache.read_text().splitlines() if line.startswith("https://")]
        used = {origin[f] for f in out if f in origin}
        notice = notice.replace(a, "from the packages of conda-forge (https://conda-forge.org), where the recipes name the\n"
                                "sources of each package:\n\n" + "".join(
                                    f"    {u}\n" for u in urls if u.split("/")[-1].rsplit("-", 2)[0] in used)) \
            .replace("tgz at the address above", "tgz of the release at https://github.com/scipopt/scip/releases")
    (dest / "NOTICE.txt").write_text(notice.replace("@VERSION@", version))
    print(f"    {exe} mit {len(needed)} Bibliotheken")
    return dest


# ---------------------------------------------------------------- 4. pyCmpl + cmplStarter

def stage_pycmpl(work, args):
    """Legt pyCmpl/lib3/pyCmpl und pyCmpl/lib3/cmplServer an."""
    lib3 = work / "pyCmpl" / "lib3"
    if lib3.exists():
        shutil.rmtree(lib3)
    target = lib3 / "pyCmpl"
    target.mkdir(parents=True)

    spec = args.pycmpl
    if Path(spec).is_dir():
        src = Path(spec) / "pyCmpl"
        try:
            desc = subprocess.run(["git", "-C", spec, "describe", "--tags", "--always", "--dirty"],
                                  capture_output=True, text=True).stdout.strip() or "?"
        except FileNotFoundError:
            desc = "?"
        version = f"lokal: {Path(spec).resolve()} ({desc})"
        log(f"pyCmpl {version}")
    else:
        log(f"pyCmpl {spec} aus {PYCMPL_REPO}")
        clone = work / "pyCmpl-src"
        if clone.exists():
            shutil.rmtree(clone)
        run(["git", "clone", "-q", "--depth", "1", "--branch", spec, PYCMPL_REPO, clone])
        src = clone / "pyCmpl"
        version = spec

    if not (src / "Cmpl.py").exists():
        raise BuildError(f"Keine pyCmpl-Quellen gefunden: {src}")
    for f in src.glob("*.py"):
        shutil.copy2(f, target / f.name)
    (target / "PYCMPL_VERSION").write_text(version + "\n")

    if args.no_server:
        return work / "pyCmpl"
    server = Path(args.cmplserver)
    if not (server / "cmplServerHandler.py").exists():
        raise BuildError(f"cmplServer-Quellen nicht gefunden: {server} (--cmplserver)")
    (lib3 / "cmplServer").mkdir()
    for f in server.glob("*.py"):
        shutil.copy2(f, lib3 / "cmplServer" / f.name)
    return work / "pyCmpl"


def nuitka_build(t, work, pycmpl, args, name, script, packages):
    """Kompiliert script mit Nuitka zu <name>.dist/<name>[.exe]."""
    log(f"{name} mit Nuitka bauen")
    py = args.nuitka_python
    try:
        run([py, "-m", "nuitka", "--version"], capture=True)
    except BuildError:
        raise BuildError(f"Nuitka laeuft nicht mit {py} - bitte --nuitka-python setzen "
                         "(z.B. conda create -n nuitka python nuitka xlwings)")

    out = work / "nuitka" / name
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    # Dateiname bleibt (cmplServerHandler.py heisst nicht wie das Paket
    # cmplServer, das es importiert), nur das Binary bekommt den neuen Namen
    src = out / Path(script).name
    shutil.copy2(script, src)

    env = dict(os.environ, PYTHONPATH=str(pycmpl / "lib3"))
    if t.is_mac:
        # install_name_tool/codesign von Xcode, nicht die aus Anaconda
        env["PATH"] = "/usr/bin:/bin:/usr/sbin:/sbin"

    run([py, "-m", "nuitka", "--standalone", "--assume-yes-for-downloads",
         *[f"--include-package={p}" for p in packages],
         "--nofollow-import-to=pandas", "--nofollow-import-to=numpy",
         "--nofollow-import-to=PIL", "--nofollow-import-to=matplotlib",
         "--nofollow-import-to=tkinter", "--nofollow-import-to=pytest",
         f"--output-dir={out}", f"--output-filename={name}", "--remove-output",
         "--company-name=TH Wildau", "--product-name=CMPL",
         f"--product-version={cmpl_version()}",
         src], env=env)

    dist = out / f"{src.stem}.dist"
    if src.stem != name and dist.exists():
        dist = dist.rename(out / f"{name}.dist")
    if not (dist / (name + t.exe)).exists():
        raise BuildError(f"Nuitka hat kein {name}{t.exe} erzeugt")
    return dist


def build_starter(t, work, pycmpl, args):
    return nuitka_build(t, work, pycmpl, args, "cmplStarter",
                        RESOURCES / "cmplStarter.py", ["pyCmpl"])


def build_server(t, work, pycmpl, args):
    return nuitka_build(t, work, pycmpl, args, "cmplServer",
                        pycmpl / "lib3/cmplServer/cmplServerHandler.py",
                        ["pyCmpl", "cmplServer"])


# ---------------------------------------------------------------- 5. Cmpl Studio (CmplIde)

def build_ide(t, args):
    """Liefert das gebaute IDE-Bundle (.app bzw. Verzeichnis mit cmpl_ide[.exe])."""
    if args.ide_bundle:
        log(f"{IDE_NAME} aus {args.ide_bundle}")
        return Path(args.ide_bundle)

    ide = Path(args.ide_src)
    if not (ide / "pubspec.yaml").exists():
        raise BuildError(f"CmplIde-Quellen nicht gefunden: {ide} (--ide-src oder --no-ide)")
    flutter = args.flutter or which("flutter")
    if not flutter:
        raise BuildError("flutter nicht gefunden (--flutter)")

    log(f"{IDE_NAME} bauen ({ide})")
    env = dict(os.environ)
    # Die Xcode-Phase "Bundle CMPL Runtime" wuerde sonst die Laufzeit aus
    # pyCmplBin einbetten - das uebernimmt hier assemble()
    env["CMPL_BUNDLER"] = str(DISTDIR / "no-bundler")
    if args.clean:
        run([flutter, "clean"], cwd=ide, env=env)
    run([flutter, "pub", "get"], cwd=ide, env=env)
    run([flutter, "build", t.os, "--release", f"--build-name={ide_version(args)}"], cwd=ide, env=env)

    if t.is_mac:
        # nicht die erstbeste .app: im Build-Verzeichnis kann noch eine mit einem frueheren Namen liegen
        app = ide / f"build/macos/Build/Products/Release/{IDE_NAME}.app"
        if not app.is_dir():
            raise BuildError(f"Nach flutter build macos nicht gefunden: {app}")
        return app
    arch = "arm64" if t.arch == "arm64" else "x64"
    bundle = (ide / f"build/windows/{arch}/runner/Release") if t.is_win \
        else (ide / f"build/linux/{arch}/release/bundle")
    if not bundle.is_dir():
        raise BuildError(f"IDE-Bundle nicht gefunden: {bundle}")
    return bundle


# ---------------------------------------------------------------- 6. Zusammenstellen

def assemble_runtime(t, root, cmpl_bin, highs, scip, pycmpl, starter, server, args):
    """CMPL-Laufzeit: cmpl- und cmplServer-Startskript, bin/, Thirdparty/Highs, Thirdparty/Scip, pyCmpl/, doc/."""
    bin_ = root / "bin"
    bin_.mkdir(parents=True)

    shutil.copy2(cmpl_bin, bin_ / cmpl_bin.name)
    shutil.copy2(RESOURCES / f"cmpl.opt.{t.os}", bin_ / "cmpl.opt")
    for f in BIN_FILES:
        shutil.copy2(CMPLDIR / "bin" / f, bin_ / f)

    # auf dem CmplServer nur die Solver anbieten, die auch dabei sind
    opt = (CMPLDIR / "bin/cmplServer.opt").read_text()
    opt = re.sub(r"(?m)^solvers\s*=.*$", "solvers = highs scip" if scip else "solvers = highs", opt)
    (bin_ / "cmplServer.opt").write_text(opt)

    if t.is_win:
        for f in ("cmpl.bat",) if args.no_server else ("cmpl.bat", "cmplServer.bat"):
            shutil.copy2(RESOURCES / f, root / f)
        shutil.copy2(RESOURCES / "gurobiCmpl.bat", bin_ / "gurobiCmpl.bat")
    else:
        for src, dst in ((RESOURCES / "cmpl", root / "cmpl"),
                         *([] if args.no_server else [(RESOURCES / "cmplServer", root / "cmplServer")]),
                         (CMPLDIR / "bin/gurobiCmpl", bin_ / "gurobiCmpl"),
                         (RESOURCES / "manual", bin_ / "manual"),
                         *([(RESOURCES / "cmplShell", bin_ / "cmplShell")] if t.is_mac else [])):
            shutil.copy2(src, dst)
            make_executable(dst)

    # ohne Nuitka-Build laufen cmplStarter und cmplServer aus den Quellen (mit Python)
    if starter:
        copy_tree(starter, bin_ / "cmplStarter.dist")
    else:
        shutil.copy2(RESOURCES / "cmplStarter.py", bin_ / "cmplStarter.py")
    if server:
        copy_tree(server, bin_ / "cmplServer.dist")

    copy_tree(highs, root / "Thirdparty" / "Highs")
    if scip:
        copy_tree(scip, root / "Thirdparty" / "Scip")
    copy_tree(pycmpl, root / "pyCmpl")

    if args.manual:
        (root / "doc").mkdir()
        shutil.copy2(args.manual, root / "doc" / "CMPL.pdf")


def assemble_core(t, stage, cmpl_bin, highs):
    """Nur der CMPL-Kern, wie ihn pyCmpl ueber CMPLHOME braucht:
    bin/cmpl + *.opt + cmplstd.cmpl und Thirdparty/Highs - ohne Startskripte,
    cmplStarter, cmplServer, pyCmpl, IDE und SCIP."""
    log(f"CMPL-Kern zusammenstellen: {stage}")
    if stage.exists():
        shutil.rmtree(stage)
    bin_ = stage / "bin"
    bin_.mkdir(parents=True)
    shutil.copy2(cmpl_bin, bin_ / cmpl_bin.name)
    shutil.copy2(RESOURCES / f"cmpl.opt.{t.os}", bin_ / "cmpl.opt")
    for f in ("modules.opt", "solversel.opt", "cmplstd.cmpl"):
        shutil.copy2(CMPLDIR / "bin" / f, bin_ / f)
    copy_tree(highs, stage / "Thirdparty" / "Highs")
    for f in ("LICENSE", "AUTHORS"):
        shutil.copy2(CMPLDIR / f, stage / f)


def smoke_test_core(t, stage, work):
    log("Test: Modell direkt mit bin/cmpl und HiGHS loesen")
    tdir = work / "smoketest"
    if tdir.exists():
        shutil.rmtree(tdir)
    tdir.mkdir()
    (tdir / "smoke.cmpl").write_text(SMOKE_MODEL)
    out = run([stage / "bin" / ("cmpl" + t.exe), "smoke.cmpl", "-solver", "highs"], cwd=tdir, capture=True)
    check_smoke_result(out, "CMPL-Kern")


def add_docs(dest):
    for f in ("README.md", "LICENSE", "AUTHORS"):
        shutil.copy2(CMPLDIR / f, dest / f)


def copy_vc_runtime(dest, what):
    sysdir = Path(os.environ.get("SystemRoot", r"C:\Windows")) / "System32"
    for dll in VC_RUNTIME:
        if (sysdir / dll).exists():
            shutil.copy2(sysdir / dll, dest / dll)
        else:
            print(f"    WARNUNG: {dll} nicht gefunden - {what} braucht dann das VC++ Redistributable")


def is_macho(path):
    try:
        with open(path, "rb") as f:
            magic = f.read(4)
    except OSError:
        return False
    return magic in (b"\xcf\xfa\xed\xfe", b"\xce\xfa\xed\xfe", b"\xca\xfe\xba\xbe",
                     b"\xfe\xed\xfa\xcf", b"\xfe\xed\xfa\xce")


def codesign_file(opts, identity, f):
    # codesign meldet gelegentlich "internal error in Code Signing subsystem" - ein zweiter Versuch klappt
    for attempt in range(3):
        try:
            return run(["codesign", *opts, "--sign", identity, f], capture=True)
        except BuildError:
            if attempt == 2:
                raise


def codesign_app(app, args):
    identity = args.sign or os.environ.get("CMPL_CODESIGN_IDENTITY") or "-"
    log(f"App signieren (Identitaet: {identity})")
    opts = ["--force"]
    if identity != "-":
        opts += ["--options", "runtime", "--timestamp"]
    run(["xattr", "-cr", app])

    # von innen nach aussen: erst die eingebetteten Binaries der Laufzeit ...
    runtime = app / "Contents/Resources/cmpl"
    inner = opts if identity == "-" else opts + ["--entitlements", RESOURCES / "entitlements.plist"]
    for f in sorted(runtime.rglob("*")):
        if f.is_file() and not f.is_symlink() and is_macho(f):
            codesign_file(inner, identity, f)

    # ... die Frameworks von Flutter und den Plugins: mit Hardened Runtime laedt die App nur Bibliotheken
    # derselben Identitaet, die Notarisierung verlangt sie auch fuer jede einzelne ...
    frameworks = app / "Contents/Frameworks"
    for f in sorted(frameworks.glob("*.framework")) + sorted(frameworks.glob("*.dylib")):
        codesign_file(opts, identity, f)

    # ... dann das Bundle selbst, mit den Entitlements der IDE
    ent = Path(args.ide_src) / "macos/Runner/Release.entitlements"
    if ent.exists():
        opts += ["--entitlements", ent]
    codesign_file(opts, identity, app)
    run(["codesign", "--verify", "--deep", "--strict", app])


def signing_identity(args):
    return args.sign or os.environ.get("CMPL_CODESIGN_IDENTITY")


def codesign_all(stage, identity):
    """Ohne App: jede Mach-O-Datei (cmpl, highs, scip, cmplStarter, cmplServer, *.so, *.dylib) mit
    Hardened Runtime und Zeitstempel signieren - Voraussetzung fuer die Notarisierung."""
    log(f"Signieren (Identitaet: {identity})")
    run(["xattr", "-cr", stage])
    opts = ["--force", "--options", "runtime", "--timestamp",
            "--entitlements", RESOURCES / "entitlements.plist"]
    files = [f for f in sorted(stage.rglob("*")) if f.is_file() and not f.is_symlink() and is_macho(f)]
    for f in files:
        codesign_file(opts, identity, f)
    print(f"    {len(files)} Dateien signiert")


def notarize(path, profile):
    """Schickt path (.zip, .dmg) an den Notarisierungsdienst von Apple und wartet auf das Ergebnis."""
    log(f"Notarisieren: {path.name} (Profil {profile})")
    out = run(["xcrun", "notarytool", "submit", path, "--keychain-profile", profile, "--wait"], capture=True)
    print("    " + "\n    ".join(out.strip().splitlines()[-4:]))
    if not re.search(r"status:\s*Accepted", out):
        m = re.search(r"id:\s*([0-9a-f-]{36})", out)
        details = ""
        if m:
            details = subprocess.run(["xcrun", "notarytool", "log", m.group(1), "--keychain-profile", profile],
                                     capture_output=True, text=True).stdout
        raise BuildError(f"Notarisierung abgelehnt: {path.name}\n{out}\n{details}")


def staple(path):
    """Heftet das Ticket an (.app, .dmg) - Gatekeeper braucht dann kein Netz."""
    run(["xcrun", "stapler", "staple", path], capture=True)
    run(["xcrun", "stapler", "validate", path], capture=True)
    print(f"    Ticket angeheftet: {path.name}")


def notarize_app(app, work, profile):
    """Die App einzeln notarisieren und das Ticket an die .app heften - so laeuft sie auch nach dem
    Kopieren aus dem .dmg ohne Online-Pruefung."""
    tmp = work / f"{app.stem}-notarize.zip"
    if tmp.exists():
        tmp.unlink()
    run(["ditto", "-c", "-k", "--sequesterRsrc", "--keepParent", app, tmp])
    notarize(tmp, profile)
    staple(app)
    tmp.unlink()


def make_dmg(source, dmg, volname, identity, work):
    """Disk-Image (LZMA, ab macOS 10.15), signiert mit identity. source ist die App - dann liegt im Image nur sie
    neben einem Verweis auf /Applications, zum Hineinziehen - oder das Verzeichnis der Distribution."""
    src = source
    if source.suffix == ".app":
        src = work / "dmg"
        if src.exists():
            shutil.rmtree(src)
        src.mkdir(parents=True)
        run(["ditto", source, src / source.name])
        (src / "Applications").symlink_to("/Applications")
    # hdiutil meldet gelegentlich "Resource busy" (GitHub: Spotlight oder XProtect halten die Dateien kurz fest)
    for attempt in range(1, 6):
        dmg.unlink(missing_ok=True)
        try:
            run(["hdiutil", "create", "-volname", volname, "-srcfolder", src, "-ov", "-format", "ULMO", dmg],
                capture=True)
            break
        except BuildError:
            if attempt == 5:
                raise
            time.sleep(attempt * 10)
    if src != source:
        shutil.rmtree(src)
    if identity and identity != "-":
        codesign_file(["--force", "--timestamp"], identity, dmg)
    return dmg


def assemble(t, stage, cmpl_bin, highs, scip, pycmpl, starter, server, ide, args):
    log(f"Distribution zusammenstellen: {stage}")
    if stage.exists():
        shutil.rmtree(stage)
    stage.mkdir(parents=True)

    if t.is_mac:
        # Laufzeit in die App, damit sie auch nach App Translocation
        # (Start aus Downloads/Quarantaene) vollstaendig ist
        if ide:
            app = stage / ide.name
            run(["ditto", ide, app])
            runtime = app / "Contents/Resources/cmpl"
            if runtime.exists():
                # Rest einer frueheren Einbettung (bundleCmplIntoApp.sh) im Flutter-Build
                shutil.rmtree(runtime)
            assemble_runtime(t, runtime, cmpl_bin, highs, scip, pycmpl, starter, server, args)
            for script in ("cmpl",) if args.no_server else ("cmpl", "cmplServer"):
                launcher = (RESOURCES / "cmpl.macos").read_text() \
                    .replace("@IDE_APP@", app.name).replace("@SCRIPT@", script)
                (stage / script).write_text(launcher)
                make_executable(stage / script)
            # im .dmg liegt nur die App
            licenses = app / "Contents/Resources/licenses"
            licenses.mkdir(exist_ok=True)
            for f in ("LICENSE", "AUTHORS"):
                shutil.copy2(CMPLDIR / f, licenses / f"{f}-CMPL")
            if (Path(args.ide_src) / "LICENSE").exists():
                shutil.copy2(Path(args.ide_src) / "LICENSE", licenses / f"LICENSE-{IDE_NAME.replace(' ', '-')}")
            codesign_app(app, args)
            runtime_root = runtime
        else:
            assemble_runtime(t, stage, cmpl_bin, highs, scip, pycmpl, starter, server, args)
            runtime_root = stage
    else:
        # Windows/Linux: die IDE sucht cmpl(.bat) im Verzeichnis ueber ihrem Programm
        assemble_runtime(t, stage, cmpl_bin, highs, scip, pycmpl, starter, server, args)
        runtime_root = stage
        if ide:
            ide_dir = stage / IDE_NAME
            copy_tree(ide, ide_dir)
            # CMake erlaubt im Namen des Programms kein Leerzeichen, deshalb erst hier umbenennen;
            # Flutter sucht data/ und lib/ neben dem Programm, unabhaengig von dessen Namen
            program = ide_dir / ("cmpl_ide" + t.exe)
            if program.exists():
                program.rename(ide_dir / (IDE_NAME + t.exe))
            elif not (ide_dir / (IDE_NAME + t.exe)).exists():
                raise BuildError(f"Programm der IDE nicht gefunden: {program}")
            if t.is_win:
                copy_vc_runtime(ide_dir, "IDE")

    add_docs(stage)
    if ide and (Path(args.ide_src) / "LICENSE").exists():
        shutil.copy2(Path(args.ide_src) / "LICENSE", stage / f"LICENSE-{IDE_NAME.replace(' ', '-')}")
    for junk in list(stage.rglob(".DS_Store")) + list(stage.rglob("__pycache__")):
        shutil.rmtree(junk) if junk.is_dir() else junk.unlink()
    return runtime_root


# ---------------------------------------------------------------- Test und Archiv

def check_smoke_result(out, what, value=11):
    print("    " + "\n    ".join(out.strip().splitlines()[-8:]))
    if not re.search(rf"Objective value\s+{value}\b", out) or "optimal" not in out.lower():
        raise BuildError(f"Test fehlgeschlagen ({what}): erwartet Zielfunktionswert {value} (optimal)\n" + out)
    print("    ok")


def smoke_test(t, runtime_root, work, port, scip, with_server=True):
    tdir = work / "smoketest"
    if tdir.exists():
        shutil.rmtree(tdir)
    tdir.mkdir()
    (tdir / "smoke.cmpl").write_text(SMOKE_MODEL)
    cmpl = [runtime_root / "cmpl.bat"] if t.is_win else ["/bin/bash", runtime_root / "cmpl"]

    log("Test: Modell ueber das cmpl-Startskript mit HiGHS loesen")
    out = run(cmpl + ["smoke.cmpl", "-solver", "highs"], cwd=tdir, capture=True)
    check_smoke_result(out, "lokal")
    if scip:
        log("Test: lineares und quadratisches Modell mit SCIP loesen")
        out = run(cmpl + ["smoke.cmpl", "-solver", "scip"], cwd=tdir, capture=True)
        check_smoke_result(out, "SCIP")
        (tdir / "smokeqp.cmpl").write_text(SMOKE_MODEL_QP)
        out = run(cmpl + ["smokeqp.cmpl", "-solver", "scip"], cwd=tdir, capture=True)
        check_smoke_result(out, "SCIP, quadratisch", 4)
        out = run(cmpl + ["smokeqp.cmpl"], cwd=tdir, capture=True)
        check_smoke_result(out, "quadratisch ohne -solver", 4)
        if not re.search(r"Solver name\s+SCIP\b", out):
            raise BuildError("Test fehlgeschlagen: SCIP wird fuer ein quadratisches Modell nicht gewaehlt\n" + out)

    log("Test: Daten aus einer Excel-Datei lesen und die Loesung hineinschreiben")
    for f in ("15_Excel.cmpl", "15_Excel.xdat", "15a_Excel-Ergebnis.cmpl", "15a_Excel-Ergebnis.xdat"):
        shutil.copy2(CMPLDIR / "test" / f, tdir / f)
    shutil.copy2(CMPLDIR / "test/15_Excel.orig.xlsx", tdir / "15_Excel.xlsx")
    out = run(cmpl + ["15_Excel.cmpl", "-solver", "highs"], cwd=tdir, capture=True)
    check_smoke_result(out, "Excel", 1020)
    out = run(cmpl + ["15a_Excel-Ergebnis.cmpl", "-silent"], cwd=tdir, capture=True)
    if "S2 D1 45" not in out or "OPTIMAL" not in out:
        raise BuildError("Test fehlgeschlagen: Loesung steht nicht in der Excel-Datei\n" + out)
    print("    ok")

    if not with_server:
        return
    # Server direkt starten (das Startskript laesst ihn unter Windows im
    # Vordergrund laufen), Modell mit -url loesen, Server wieder stoppen
    log(f"Test: CmplServer auf Port {port} starten und Modell mit -url loesen")
    server = runtime_root / "bin/cmplServer.dist" / ("cmplServer" + t.exe)
    if server.exists():
        server_cmd = [server]
    else:
        server_cmd = [sys.executable, runtime_root / "pyCmpl/lib3/cmplServer/cmplServerHandler.py"]
    env = dict(os.environ, CMPLHOME=str(runtime_root) + os.sep,
               PYTHONPATH=str(runtime_root / "pyCmpl/lib3"))
    proc = subprocess.Popen([str(c) for c in server_cmd + ["-start", str(port)]], env=env,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    try:
        url = f"http://127.0.0.1:{port}"
        for _ in range(30):
            if proc.poll() is not None:
                raise BuildError("CmplServer hat sich beendet:\n" + proc.stdout.read())
            st = subprocess.run([str(c) for c in server_cmd + ["-status", str(port)]], env=env,
                                capture_output=True, text=True).stdout
            if "is running" in st:
                break
            subprocess.run([sys.executable, "-c", "import time; time.sleep(1)"])
        else:
            raise BuildError("CmplServer meldet sich nicht")
        # -solver ausdruecklich: vor pyCmpl 3.0.0 ging sonst immer cbc an den Server
        out = run(cmpl + ["smoke.cmpl", "-url", url, "-solver", "highs"], cwd=tdir, capture=True)
        check_smoke_result(out, "CmplServer")
        if scip:
            out = run(cmpl + ["smoke.cmpl", "-url", url, "-solver", "scip"], cwd=tdir, capture=True)
            check_smoke_result(out, "CmplServer, SCIP")
    finally:
        subprocess.run([str(c) for c in server_cmd + ["-stop", str(port)]], env=env,
                       capture_output=True)
        try:
            proc.wait(timeout=15)
        except subprocess.TimeoutExpired:
            proc.kill()


def pack(t, stage, name, args):
    outdir = DISTDIR / "out"
    outdir.mkdir(exist_ok=True)
    log("Archiv packen")
    archives = []
    if t.is_linux:
        archive = outdir / f"{name}.tar.gz"
        with tarfile.open(archive, "w:gz") as tf:
            tf.add(stage, arcname=stage.name)
        archives.append(archive)
    elif t.is_mac:
        # ditto erhaelt Rechte, Symlinks und Signaturen; an ein Zip laesst sich kein Ticket
        # heften - Gatekeeper prueft dann online, die Notarisierung des .dmg gilt auch fuer den Inhalt
        archive = outdir / f"{name}.zip"
        if archive.exists():
            archive.unlink()
        run(["ditto", "-c", "-k", "--sequesterRsrc", "--keepParent", stage, archive])
        archives.append(archive)
        if args.dmg:
            app = stage / f"{IDE_NAME}.app"
            dmg = make_dmg(app if app.exists() else stage, outdir / f"{name}.dmg",
                           IDE_NAME if app.exists() else stage.name, signing_identity(args), DISTDIR / "build" / str(t))
            if args.notarize:
                notarize(dmg, args.notarize)
                staple(dmg)
            archives.append(dmg)
    else:
        archives.append(Path(shutil.make_archive(str(outdir / name), "zip", stage.parent, stage.name)))
    for a in archives:
        print(f"    {a}  ({a.stat().st_size / 1e6:.1f} MB)")
    return archives


# ---------------------------------------------------------------- main

def main():
    ap = argparse.ArgumentParser(
        description="Baut die CMPL-Distribution (cmpl, HiGHS, SCIP, cmplStarter, Cmpl Studio) "
                    "fuer das aktuelle Betriebssystem.")
    ap.add_argument("--core", action="store_true",
                    help="nur den CMPL-Kern bauen (bin/cmpl, *.opt, Thirdparty/Highs) - fuer "
                         "Anwendungen, die pyCmpl mit CMPLHOME nutzen, z.B. pyLogisticsLab")
    ap.add_argument("--stage", metavar="DIR",
                    help="Verzeichnis, in dem die Distribution zusammengestellt wird "
                         "(Default: dist/build/<os>-<arch>/Cmpl2 bzw. .../cmpl-core)")
    ap.add_argument("--clean", action="store_true",
                    help="alles neu bauen (cmpl-Objekte, flutter clean)")
    ap.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 2,
                    help="parallele Compiler-Jobs (Default: Anzahl CPUs)")
    ap.add_argument("--highs-version", default=HIGHS_VERSION,
                    help=f"HiGHS-Release von GitHub (Default: {HIGHS_VERSION})")
    ap.add_argument("--highs", metavar="BINARY",
                    help="eigenes highs-Binary statt Download")
    ap.add_argument("--scip-version", default=SCIP_VERSION,
                    help=f"SCIP-Release von GitHub (Default: {SCIP_VERSION})")
    ap.add_argument("--scip", metavar="DIR",
                    help="eigenes SCIP statt Download: Verzeichnis mit bin/scip und den Bibliotheken")
    ap.add_argument("--no-scip", action="store_true", help="Distribution ohne SCIP")
    ap.add_argument("--pycmpl", default=PYCMPL_DEFAULT, metavar="TAG|DIR",
                    help=f"pyCmpl: Git-Tag aus {PYCMPL_REPO} oder lokales Repository "
                         f"(Default: {PYCMPL_DEFAULT})")
    ap.add_argument("--cmplserver", default=str(PROJECTS / "pyCmplBin/pyCmpl/lib3/cmplServer"),
                    metavar="DIR", help="cmplServer-Quellen (Default: %(default)s)")
    ap.add_argument("--no-server", action="store_true", help="Distribution ohne cmplServer")
    ap.add_argument("--test-port", type=int, default=8123,
                    help="Port fuer den CmplServer-Test (Default: %(default)s)")
    ap.add_argument("--nuitka-python", default=os.environ.get("NUITKA_PYTHON", sys.executable),
                    metavar="PYTHON", help="Python mit Nuitka (Default: $NUITKA_PYTHON oder dieses Python)")
    ap.add_argument("--no-starter", action="store_true",
                    help="cmplStarter und cmplServer nicht kompilieren, nur die Python-Quellen "
                         "beilegen (braucht dann Python)")
    ap.add_argument("--ide-src", default=str(PROJECTS / "CmplIde"), metavar="DIR",
                    help="Flutter-Projekt von Cmpl Studio (Default: %(default)s)")
    ap.add_argument("--ide-bundle", metavar="PATH",
                    help="schon gebaute IDE (.app bzw. Release-/bundle-Verzeichnis) verwenden")
    ap.add_argument("--no-ide", action="store_true", help="Distribution ohne IDE")
    ap.add_argument("--flutter", metavar="FLUTTER", help="flutter-Programm (Default: aus PATH)")
    ap.add_argument("--manual", metavar="PDF", help="Handbuch als doc/CMPL.pdf beilegen")
    ap.add_argument("--sign", metavar="IDENTITY",
                    help="macOS: Signatur-Identitaet, z.B. 'Developer ID Application: ...' (Default: "
                         "$CMPL_CODESIGN_IDENTITY; die App wird sonst ad hoc signiert, ohne App wird nicht signiert)")
    ap.add_argument("--dmg", action="store_true", help="macOS: zusaetzlich ein .dmg (signiert mit --sign)")
    ap.add_argument("--notarize", metavar="PROFILE",
                    help="macOS: App und .dmg mit notarytool notarisieren und die Tickets anheften "
                         "(Keychain-Profil von notarytool store-credentials, braucht --sign, setzt --dmg)")
    ap.add_argument("--no-test", action="store_true", help="Test-Modell nicht loesen")
    ap.add_argument("--no-archive", action="store_true", help="nur dist/build/.../Cmpl2 anlegen")
    args = ap.parse_args()
    if args.notarize:
        if not signing_identity(args) or signing_identity(args) == "-":
            ap.error("--notarize braucht --sign (Developer ID)")
        args.dmg = True

    t = Target()
    version = cmpl_version()
    work = DISTDIR / "build" / str(t)
    print(f"CMPL {version} - {'Kern' if args.core else 'Distribution'} fuer {t}")
    work.mkdir(parents=True, exist_ok=True)

    cmpl_bin = build_cmpl(t, work, args)
    highs = fetch_highs(t, work, args)

    if args.core:
        stage = Path(args.stage).resolve() if args.stage else work / "cmpl-core"
        assemble_core(t, stage, cmpl_bin, highs)
        if t.is_mac and signing_identity(args):
            codesign_all(stage, signing_identity(args))
        if not args.no_test:
            smoke_test_core(t, stage, work)
        if not args.no_archive:
            pack(t, stage, f"Cmpl-core-{version}-{t}", args)
        log(f"Fertig: {stage}")
        return

    stage = Path(args.stage).resolve() if args.stage else work / "Cmpl2"
    # mit IDE heisst das Paket nach ihr und traegt ihre Version
    name = f"Cmpl-{version}-{t}" if args.no_ide else f"{IDE_NAME.replace(' ', '-')}-{ide_version(args)}-{t}"
    scip = None if args.no_scip else fetch_scip(t, work, args)
    pycmpl = stage_pycmpl(work, args)
    starter = None if args.no_starter else build_starter(t, work, pycmpl, args)
    server = None if args.no_starter or args.no_server else build_server(t, work, pycmpl, args)
    ide = None if args.no_ide else build_ide(t, args)

    runtime_root = assemble(t, stage, cmpl_bin, highs, scip, pycmpl, starter, server, ide, args)
    if t.is_mac and not ide and signing_identity(args):
        codesign_all(stage, signing_identity(args))      # mit App signiert codesign_app in assemble()
    if not args.no_test:
        smoke_test(t, runtime_root, work, args.test_port, scip, not args.no_server)
    if t.is_mac and ide and args.notarize:
        notarize_app(stage / ide.name, work, args.notarize)
    if not args.no_archive:
        pack(t, stage, name, args)
    log(f"Fertig: {stage}")


if __name__ == "__main__":
    try:
        main()
    except BuildError as e:
        print(f"\nFEHLER: {e}", file=sys.stderr)
        sys.exit(1)
    except KeyboardInterrupt:
        sys.exit(130)
