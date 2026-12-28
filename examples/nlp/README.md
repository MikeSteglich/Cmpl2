# Beispiele für nichtlineare Optimierung mit CMPL

Alle Modelle werden mit `cmpl <datei>.cmpl` gerechnet. CMPL erkennt sie als nichtlinear oder quadratisch und wählt SCIP selbst aus. Nötig ist ein CMPL ab dem Stand `7b2377a` (23.12.2026), ältere Versionen kennen allgemeine nichtlineare Ausdrücke nicht.

| Modell | Thema | Nichtlinear durch | Zielwert | Geprüft mit |
|---|---|---|---|---|
| `01_Minimalkostenkombination` | drei Faktoren, Cobb-Douglas | Potenzen mit gebrochenem Exponenten | 4120,09 | Formel |
| `02_Preisplanung` | gewinnmaximale Preise bei knapper Kapazität | `exp` | 7593,62 | Optimalitätsbedingung |
| `03_Losgroessen` | Losgrößen mit gemeinsamem Lager | Division durch eine Variable | 2933,71 | Optimalitätsbedingung |
| `04_Portfolio` | Markowitz-Portfolio | quadratische Zielfunktion | 66,5324 | SciPy |
| `05_Standortplanung` | Zentrallager mit Schutzgebiet | `sqrt`, nicht konvexer Bereich | 5136,38 | Rastersuche |
| `06_Transport_Degression` | Transport mit Mengendegression | konkave Kosten, nicht konvex | 419,256 | alle 102 Basislösungen |
| `07_Zuverlaessigkeit` | Redundanzplanung | ganzzahlige Variablen im Exponenten | 0,98041 | alle Kombinationen |
| `08_Mischung_Pooling` | Pooling-Problem nach Haverly | Produkte von Variablen, nicht konvex | 400 | LP für jeden Schwefelgehalt (Raster) |
| `09_Gutenberg_Intensitaet` | Gutenberg-Produktionsfunktion, optimale Intensität | quadratische Verbrauchsfunktionen | 6 | Formel |
| `10_Gutenberg_Anpassung` | zeitliche und intensitätsmäßige Anpassung | Intensität mal Einsatzzeit | 8400 | Formel und Rastersuche |
| `11_P_Median_Grosskreis` | kontinuierliches p-Median-Problem mit 15 Orten, p = 2 | Großkreisentfernung mit `sin`, `cos`, `sqrt`, dazu Binärvariablen | 79929,9 | alle 16383 Aufteilungen der Orte |

## Rechnen mit Gurobi

Mit `-solver gurobi` löst CMPL diese Modelle auch mit Gurobi, allgemeine nichtlineare Modelle ab Version 14 von Gurobi.

- Gurobi hört auf, sobald höchstens 0,01 % zum bewiesenen Optimum fehlen. Mit `%opt gurobi MIPGap=0` rechnet es genauer.
- Mit `%opt gurobi OptimalityTarget=1` sucht Gurobi nur ein lokales Optimum. CMPL meldet dann „locally optimal solution“, wenn Gurobi die Lösung nicht als global optimal erkennt. Das geht nicht mit ganzzahligen Variablen und nicht mit `abs`.
- Bei `x^y` mit Variablen in Basis und Exponent muss `x` positiv sein.

## Hinweise zum Modellieren

- **Schranken angeben:** Endliche Unter- und Obergrenzen für die Variablen helfen SCIP. Bei Division, `ln` und ähnlichen Funktionen müssen sie unzulässige Werte ausschließen, zum Beispiel `real[1..5000]` statt `real[0..]`.
- **Werte sinnvoll skalieren:** SCIP rechnet mit einer Toleranz von etwa 0,000001. Sehr kleine Zielwerte werden dadurch ungenau, siehe `04_Portfolio`.
- **Lange Rechenzeit:** Mit `%opt scip limits/gap=0.00001` hört SCIP auf, sobald das Optimum bis auf 0,001 % nachgewiesen ist, siehe `03_Losgroessen`. Das Gleichheitszeichen ist nötig, mit einem Leerzeichen wird die Angabe nicht übernommen. CMPL meldet dann „gap limit reached“ statt „optimal solution found“.
- **Zusätzliche Ungleichungen:** In `11_P_Median_Grosskreis` ändern die Dreiecksungleichungen das Optimum nicht. Mit ihnen ist SCIP nach wenigen Sekunden fertig, ohne sie blieb nach 50 Sekunden eine große Lücke.
- **Winkel- und Hyperbelfunktionen:** Nicht jede Funktion, die CMPL kennt, kann SCIP lösen. `asin`, `acos` und `atan` werden mit einer Fehlermeldung abgelehnt. Mit Gurobi sind sie möglich.
