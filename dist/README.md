# CMPL-Distribution bauen

`buildDist.py` baut eine vollstaendige CMPL-Distribution fuer das System, auf dem es laeuft:

1. **cmpl** aus `src/` kompilieren (in einer Kopie unter `dist/build/`, der Arbeitsstand mit `bin/cmpl` bleibt unberuehrt)
2. **HiGHS** als statisches Binary vom [HiGHS-Release](https://github.com/ERGO-Code/HiGHS/releases) laden (Cache in `dist/cache/`)
3. **SCIP** als Binary mit seinen Bibliotheken vom [SCIP-Release](https://github.com/scipopt/scip/releases) laden (Cache in `dist/cache/`)
4. **cmplStarter** und **cmplServer** mit Nuitka zu eigenstaendigen Binaries kompilieren, damit kein Python mitgeliefert werden muss
5. die IDE **Cmpl Studio** (Projekt CmplIde, Flutter) bauen
6. alles zusammenstellen, testen und nach `dist/out/` packen. Der Test loest ein Modell lokal mit HiGHS und SCIP und ueber einen kurz gestarteten CmplServer (`-url`, Port `--test-port`, Default 8123), dazu ein quadratisches Modell mit SCIP.

Flutter und Nuitka koennen nicht cross-compilieren. Fuer Windows, Linux und macOS laeuft das Skript also jeweils auf dem entsprechenden System.

```bash
python3 dist/buildDist.py                  # alles
python3 dist/buildDist.py --clean          # alles neu bauen
python3 dist/buildDist.py --no-ide         # nur die CMPL-Laufzeit
python3 dist/buildDist.py --no-scip        # ohne SCIP
python3 dist/buildDist.py --core           # nur der CMPL-Kern: bin/cmpl, *.opt, Thirdparty/Highs
python3 dist/buildDist.py --help           # alle Optionen
```

Ergebnis: `dist/out/Cmpl-Studio-<version>-<os>-<arch>.zip` (Linux: `.tar.gz`, mit `--no-ide`: `Cmpl-<version>-…`), ausgepackt unter `dist/build/<os>-<arch>/Cmpl2/`. Die Version ist die von Cmpl Studio (`pubspec.yaml`), mit `--no-ide` die von cmpl.

Der **Kern** (`--core`) ist fuer Anwendungen gedacht, die pyCmpl mit `CMPLHOME` nutzen, z.B. pyLogisticsLab. Er enthaelt als Solver nur HiGHS und weder Startskripte noch cmplStarter, cmplServer, pyCmpl oder IDE, und Nuitka und Flutter werden dafuer nicht gebraucht. Mit `--stage DIR` wird er direkt in ein anderes Verzeichnis gelegt.

## Voraussetzungen

| | alle Systeme | Windows | Linux | macOS |
|---|---|---|---|---|
| cmpl | `make`, C++17-Compiler, `cmake`, `git` (Excel-Dateien, der erste Lauf laedt OpenXLSX) | MSYS2 mit MinGW-w64 (`g++`, `make`, `cmake` im PATH) | `g++`, `make`, `cmake` | Xcode Command Line Tools, `cmake` |
| cmplStarter, cmplServer | Python mit `nuitka` (und `xlwings` fuer CmplXlsData) | | | |
| Cmpl Studio | Flutter, IDE-Quellen unter `../CmplIde` | Visual Studio mit C++-Workload | GTK-3-Entwicklungspakete, `clang`, `cmake`, `ninja` | Xcode |
| sonst | `git` (pyCmpl-Tag klonen), Internet (Download von HiGHS und SCIP) | | | |

Das Python fuer Nuitka wird mit `--nuitka-python` oder `$NUITKA_PYTHON` gesetzt, sonst nimmt das Skript das Python, mit dem es gestartet wurde. Auf dem Mac z.B.:

```bash
/opt/anaconda3/envs/nuitka/bin/python dist/buildDist.py
```

## Inhalt der Distribution

```
Cmpl2/                         Windows / Linux
  cmpl | cmpl.bat              Startskript (setzt CMPLHOME, ruft cmplStarter)
  cmplServer | cmplServer.bat  CmplServer starten/stoppen: -start, -startInGrid, -startScheduler, -stop, -status
  bin/
    cmpl[.exe]                 statisch gelinkt (libstdc++/libgcc bzw. -static unter MinGW)
    cmplStarter.dist/          Nuitka-Build
    cmplServer.dist/           Nuitka-Build
    cmpl.opt                   Solverpfade, relativ zu bin/
    cmplServer.opt             Port, maxProblems ... (solvers = highs scip)
    modules.opt solversel.opt cmplstd.cmpl gurobiCmpl* manual
  Thirdparty/Highs/            highs[.exe] + Lizenz (MIT)
  Thirdparty/Scip/             bin/scip[.exe], Bibliotheken, NOTICE.txt und licenses/
                               (Windows: inkl. VC++-Runtime-DLLs)
  pyCmpl/lib3/                 pyCmpl und cmplServer (Quellen)
  Cmpl Studio/                 Cmpl Studio[.exe] mit Flutter-Bibliotheken
                               (Windows: inkl. VC++-Runtime-DLLs)
  doc/CMPL.pdf                 nur mit --manual
  README.md LICENSE AUTHORS
```

Der CmplServer laeuft unter Unix mit `cmplServer -start [<port>]` im Hintergrund, unter Windows mit `cmplServer.bat -start [<port>]` im Vordergrund. Gestoppt wird er mit `-stop`. Logs und Problemdateien liegen in `~/CmplServer`. Geloest wird auf einem Server mit der CMPL-Option `-url http://<host>:<port>`, die IDE hat dafuer keine eigene Aktion mehr.

Die IDE sucht `cmpl` bzw. `cmpl.bat` im Verzeichnis ueber ihrem Programm, also in `Cmpl2/`.

Unter **macOS** liegt die ganze Laufzeit in der App (`Cmpl Studio.app/Contents/Resources/cmpl/`). So funktioniert sie auch nach App Translocation, also wenn sie direkt aus dem Download-Ordner gestartet wird. `Cmpl2/cmpl` und `Cmpl2/cmplServer` sind kleine Wrapper fuer die Kommandozeile. `bin/cmplShell` gibt es nur hier, die IDE oeffnet damit die CmplShell im Terminal. Nach dem Einbetten wird die App neu signiert: ohne weitere Angabe ad hoc, mit `--sign "Developer ID Application: ..."` oder `$CMPL_CODESIGN_IDENTITY` mit einer Identitaet (dann mit Hardened Runtime).

### macOS: Signieren, Notarisieren, `.dmg`

```bash
xcrun notarytool store-credentials cmpl --apple-id ... --team-id ...      # einmalig
python3 dist/buildDist.py --sign "Developer ID Application: ... (TEAMID)" --notarize cmpl
```

- **Signieren mit App:** Die App mit ihrer eingebetteten Laufzeit wird signiert, ohne Angabe ad hoc.
- **Signieren ohne App** (`--no-ide`, `--core`): Signiert wird nur mit `--sign`. Dann bekommt jede Mach-O-Datei eine Signatur (cmpl, highs, scip, cmplStarter, cmplServer und ihre `*.so` und `*.dylib`), mit Hardened Runtime, Zeitstempel und `resources/entitlements.plist`. Der Test läuft danach mit den signierten Dateien.
- **`--notarize`:**
  1. Die App wird notarisiert und bekommt das Ticket angeheftet (`stapler staple`), so läuft sie auch nach dem Kopieren aus dem `.dmg` ohne Netz.
  2. Danach entsteht `Cmpl-Studio-….dmg` mit der App und einem Verweis auf `/Applications` zum Hineinziehen, die Lizenzen liegen in der App. Es wird signiert, notarisiert und bekommt ebenfalls das Ticket.
  3. Bei einer Ablehnung zeigt das Tool das Protokoll von `notarytool log`.
- **Zip:** Ein Zip bekommt kein Ticket, Gatekeeper prüft dann online.
- **`--dmg` ohne `--notarize`:** baut nur das Image. Die Skripte für die Kommandozeile (`cmpl`) liegen nur im Zip.

## Quellen und Optionen

| | Default | Option |
|---|---|---|
| HiGHS | Release 1.15.1, Variante `static-mit`; macOS: aus den Quellen mit cmake gebaut (Universal Binary, ab macOS 14 – die Release-Binaries verlangen macOS 26), Ergebnis in `dist/cache` | `--highs-version`, `--highs BINARY` |
| SCIP | Release 10.1.0 (`scipoptsuite-…`), unveraendert, nur `scip` und die Bibliotheken, die es laedt | `--scip-version`, `--scip DIR` (mit `bin/scip`), `--no-scip` |
| pyCmpl | Tag `v3.1.0` aus github.com/MikeSteglich/pyCmpl | `--pycmpl TAG` oder `--pycmpl ../pyCmpl` (lokal) |
| cmplServer | `../pyCmplBin/pyCmpl/lib3/cmplServer` | `--cmplserver DIR` |
| Cmpl Studio | `../CmplIde` | `--ide-src DIR`, `--ide-bundle PATH`, `--no-ide` |
| Handbuch | keins | `--manual CMPL.pdf` |

### SCIP

| | Paket | Voraussetzung | Groesse (ausgepackt) |
|---|---|---|---|
| macOS (Apple Silicon) | `macos13-arm64` | ab macOS 13 | 25 MB |
| macOS (Intel) | Pakete von conda-forge (`resources/scip-macos-x86_64.txt`), das Release hat keines | ab macOS 11 | |
| Linux | `glibc2_28-amd64`, `glibc2_28-aarch64` | ab glibc 2.28 (z. B. Debian 10, RHEL 8, Ubuntu 18.10) | 70 MB, 39 MB |
| Windows | `win-x64` | x64 | 157 MB |

**Automatische Auswahl:** Ohne `-solver` nimmt CMPL fuer Modelle mit Produkten von Variablen (quadratische Zielfunktion oder Nebenbedingungen, auch mit binaeren Variablen) SCIP, sonst HiGHS. Fehlt SCIP, oder ist `-var-prod-linear` mit einem Wert ab 1 angegeben, werden die Produkte wie bisher linearisiert und mit HiGHS geloest. Die Regel steht am Anfang von `bin/solversel.opt` und laesst sich dort aendern oder entfernen.

Fuer Windows auf ARM gibt es kein Paket. Dort braucht das Skript `--scip DIR` mit einem selbst gebauten SCIP oder `--no-scip`.

**Signatur (macOS):** Die Binaries des Release sind nur ad hoc signiert und werden deshalb wie die anderen mit der Identitaet von `--sign` signiert.

**Lizenzen:** SCIP, SoPlex und PaPILO stehen unter Apache 2.0, Ipopt unter EPL 2.0, ZIMPL, GMP und MPFR unter LGPL 3. CMPL startet SCIP als eigenes Programm. `NOTICE.txt` nennt alle Bestandteile und die Quellen, die Lizenztexte des Pakets liegen in `licenses/`. Im Windows-Paket nutzt Ipopt Laufzeitbibliotheken von Intel (oneMKL, Fortran, OpenMP), deren Lizenztext dem Paket fehlt.

Die Startskripte und `cmpl.opt`-Vorlagen fuer die Distribution liegen in `dist/resources/`.
