# CMPL-Distribution bauen

`buildDist.py` baut eine vollstaendige CMPL-Distribution fuer das System, auf dem es laeuft:

1. **cmpl** aus `src/` kompilieren (in einer Kopie unter `dist/build/`, der Arbeitsstand mit `bin/cmpl` bleibt unberuehrt)
2. **HiGHS** als statisches Binary vom [HiGHS-Release](https://github.com/ERGO-Code/HiGHS/releases) laden (Cache in `dist/cache/`)
3. **SCIP** als Binary mit seinen Bibliotheken vom [SCIP-Release](https://github.com/scipopt/scip/releases) laden (Cache in `dist/cache/`)
4. **pyCmpl** beilegen
5. die IDE **Cmpl Studio** (Projekt CmplIde, Flutter) bauen
6. alles zusammenstellen, testen und nach `dist/out/` packen. Der Test loest ein Modell lokal mit HiGHS und SCIP, dazu ein quadratisches Modell mit SCIP.

Flutter kann nicht cross-compilieren. Fuer Windows, Linux und macOS laeuft das Skript also jeweils auf dem entsprechenden System.

```bash
python3 dist/buildDist.py                  # alles
python3 dist/buildDist.py --clean          # alles neu bauen
python3 dist/buildDist.py --no-ide         # nur die CMPL-Laufzeit
python3 dist/buildDist.py --no-scip        # ohne SCIP
python3 dist/buildDist.py --core           # nur der CMPL-Kern: bin/cmpl, *.opt, Thirdparty/Highs
python3 dist/buildDist.py --help           # alle Optionen
```

Ergebnis: `dist/out/Cmpl-Studio-<version>-<os>-<arch>.zip` (Linux: `.tar.gz`, mit `--no-ide`: `Cmpl-<version>-…`), ausgepackt unter `dist/build/<os>-<arch>/Cmpl2/`. Die Version ist die von Cmpl Studio (`pubspec.yaml`), mit `--no-ide` die von cmpl.

Der **Kern** (`--core`) ist fuer Anwendungen gedacht, die pyCmpl mit `CMPLHOME` nutzen, z.B. pyLogisticsLab. Er enthaelt als Solver nur HiGHS und weder Startskript noch pyCmpl oder IDE, und Flutter wird dafuer nicht gebraucht. Mit `--stage DIR` wird er direkt in ein anderes Verzeichnis gelegt.

## Voraussetzungen

| | alle Systeme | Windows | Linux | macOS |
|---|---|---|---|---|
| cmpl | `make`, C++17-Compiler, `cmake`, `git` (Excel-Dateien, der erste Lauf laedt OpenXLSX) | MSYS2 mit MinGW-w64 (`g++`, `make`, `cmake` im PATH) | `g++`, `make`, `cmake` | Xcode Command Line Tools, `cmake` |
| Cmpl Studio | Flutter, IDE-Quellen unter `../CmplIde` | Visual Studio mit C++-Workload | GTK-3-Entwicklungspakete, `clang`, `cmake`, `ninja` | Xcode |
| sonst | `git` (pyCmpl-Tag klonen), Internet (Download von HiGHS und SCIP), fuer die Handbuecher `pandoc` oder `pip install pypandoc_binary` | | | |

## Inhalt der Distribution

```
Cmpl2/                         Windows / Linux
  cmpl | cmpl.bat              Startskript (setzt CMPLHOME)
  bin/
    cmpl[.exe]                 statisch gelinkt (libstdc++/libgcc bzw. -static unter MinGW)
    cmpl.opt                   Solverpfade, relativ zu bin/ (eigene Solver des Nutzers: ~/.cmpl3/solvers)
    modules.opt solversel.opt cmplstd.cmpl manual cmplShell[.bat]
  Thirdparty/Highs/            highs[.exe] + Lizenz (MIT)
  Thirdparty/Scip/             bin/scip[.exe], Bibliotheken, NOTICE.txt und licenses/
                               (Windows: inkl. VC++-Runtime-DLLs)
  pyCmpl/lib3/                 pyCmpl (Quellen)
  Cmpl Studio/                 Cmpl Studio[.exe] mit Flutter-Bibliotheken
                               (Windows: inkl. VC++-Runtime-DLLs)
  doc/                         Handbuecher von CMPL und pyCmpl (HTML)
  README.md LICENSE AUTHORS
```

cmpl liest und schreibt Excel-Dateien selbst und loest mit `-onServer` (Standardserver) oder `-url https://<server>` auf einem CMPL-Server, Python wird fuer beides nicht gebraucht. Fuer den Server ruft cmpl das Programm `curl` auf, das zu macOS und Windows gehoert und auf Linux-Systemen meist installiert ist. Den API-Key nimmt cmpl aus der Umgebungsvariablen `CMPL_API_KEY` oder aus der Datei `~/.cmpl3/servers`, in der ihn `cmpl -url https://<server> -save-key` ablegt. Der erste so gespeicherte Server ist der Standardserver, `cmpl -url https://<server> -default-server` aendert ihn. Der CMPL-Server ist ein eigenes Projekt und nicht Teil der Distribution.

`cmpl -v` zeigt hinter der Versionsnummer den Commit, aus dem es gebaut ist, z.B. `3.0.0 (6ef5ea8)`, mit `+` bei geaenderten Quellen. Vor dem Senden eines Modells prueft cmpl, ob es zum Server passt: `CMPL_MIN_SERVER_VERSION` in `src/Control/MainControl.hh` ist die aelteste cmpl-Version, mit der es auf einem Server zurechtkommt, und der Server nennt die aelteste cmpl-Version, die er annimmt. Beide Werte steigen nur bei unvertraeglichen Aenderungen (siehe `docs/api.md` im Projekt CmplServer), sie wirken nur, wenn dabei auch `CMPL_VERSION` steigt.

Die IDE sucht `cmpl` bzw. `cmpl.bat` im Verzeichnis ueber ihrem Programm, also in `Cmpl2/`.

`bin/cmplShell` (Windows: `bin/cmplShell.bat`) ist auf allen Systemen gleich: Die IDE oeffnet damit ueber „Terminal mit CMPL öffnen“ ein Terminal, in dem `cmpl` und pyCmpl sofort funktionieren. Python gehoert nicht zur Distribution.

Unter **macOS** liegt die ganze Laufzeit in der App (`Cmpl Studio.app/Contents/Resources/cmpl/`). So funktioniert sie auch nach App Translocation, also wenn sie direkt aus dem Download-Ordner gestartet wird. `Cmpl2/cmpl` ist ein kleiner Wrapper fuer die Kommandozeile. Nach dem Einbetten wird die App neu signiert: ohne weitere Angabe ad hoc, mit `--sign "Developer ID Application: ..."` oder `$CMPL_CODESIGN_IDENTITY` mit einer Identitaet (dann mit Hardened Runtime).

### macOS: Signieren, Notarisieren, `.dmg`

```bash
xcrun notarytool store-credentials cmpl --apple-id ... --team-id ...      # einmalig
python3 dist/buildDist.py --sign "Developer ID Application: ... (TEAMID)" --notarize cmpl
```

- **Signieren mit App:** Die App mit ihrer eingebetteten Laufzeit wird signiert, ohne Angabe ad hoc.
- **Signieren ohne App** (`--no-ide`, `--core`): Signiert wird nur mit `--sign`. Dann bekommt jede Mach-O-Datei eine Signatur (cmpl, highs, scip und ihre `*.so` und `*.dylib`), mit Hardened Runtime, Zeitstempel und `resources/entitlements.plist`. Der Test läuft danach mit den signierten Dateien.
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
| pyCmpl | Branch `devCmpl3` (pyCmpl 4 fuer CMPL 3) aus github.com/MikeSteglich/pyCmpl | `--pycmpl TAG` bzw. `--pycmpl BRANCH` oder `--pycmpl ../pyCmpl` (lokal) |
| Cmpl Studio | `../CmplIde` | `--ide-src DIR`, `--ide-bundle PATH`, `--no-ide` |
| Handbuecher | aus `doc/manual` von Cmpl2 und pyCmpl erzeugt | `--manual DIR` (fertige HTML-Dateien), `--no-manual` |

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
