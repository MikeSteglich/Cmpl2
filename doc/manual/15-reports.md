# Reports and file formats

## Solution report

The solution report consists of three parts:

- **Information about the problem:** name of the model, number of variables and constraints, name of the objective function, solver and the selected display options
- **Status and objective value.** If there is no solution, the report contains "No solution has been found".
- **Variables and constraints**, as far as they are not hidden by [display options](12-command-line.md#solution-report)

| Column | Variables | Constraints |
|---|---|---|
| Name | Name and indices | Name and indices. Constraints without a name are called `line_1`, `line_2`, ... |
| Type | `C` real, `I` integer, `B` binary | `L` less than or equal, `G` greater than or equal, `E` equal |
| Activity | Value in the solution | Value of the left-hand side |
| Lower bound, Upper bound | Bounds, `inf` and `-inf` if there is none | Bounds of the left-hand side |
| Marginal | Reduced costs | Shadow price |

Marginals only exist for problems without integer and binary variables. Otherwise the column contains a dash.

The report is written to the console, with `-solutionAscii` to a text file and with `-solutionCsv` to a CSV file. The CSV file uses semicolons as separators and dots as decimal separators.

## Solution file

With `-solution [<file>]`, CMPL writes the solution as a JSON document for other programs. The default file name is `<model>.solution.json`.

```json
{
  "format": "CmplSolution",
  "formatVersion": 2,
  "cmplVersion": "3.0.0",
  "cmplBuild": "d92a147",
  "model": {"name": "first.cmpl", "type": "LP", "variables": 2, "constraints": 2},
  "objective": {"name": "profit", "sense": "max"},
  "solver": {"name": "HIGHS", "message": "OPTIMAL"},
  "status": "optimal",
  "display": {"variables": "(all)", "constraints": "(all)"},
  "solutions": [
    {
      "status": "optimal",
      "solverStatus": "OPTIMAL",
      "objectiveValue": 1800,
      "variables": [
        {"name": "x[1]", "symbol": "x", "index": [1], "type": "C", "activity": 20, "lowerBound": 0, "upperBound": null, "marginal": 0},
        {"name": "x[2]", "symbol": "x", "index": [2], "type": "C", "activity": 60, "lowerBound": 0, "upperBound": null, "marginal": 0}
      ],
      "constraints": [
        {"name": "machine", "symbol": "machine", "index": [], "type": "L", "activity": 100, "lowerBound": null, "upperBound": 100, "marginal": 10},
        {"name": "staff", "symbol": "staff", "index": [], "type": "L", "activity": 80, "lowerBound": null, "upperBound": 80, "marginal": 10}
      ]
    }
  ]
}
```

- `status` has one of the values `optimal`, `locallyOptimal`, `feasible`, `infeasible`, `unbounded`, `infeasibleOrUnbounded` and `unknown`. The original text of the solver is in `solver.message`, and for each solution in `solverStatus`.
- `solutions` contains one entry for each solution. It is empty if there is no solution.
- `name` is the same as in the solution report. `symbol` and `index` contain the name and the indices separately, with integers as numbers and strings in their original form.
- `null` means that there is no value: no bound, or no marginal.
- The values are exact. `-solution-digits <n>` limits the number of significant digits.

Programs that read the file should ignore unknown fields. New fields can be added in later versions. `formatVersion` is only increased if existing fields change.

## Message file

With `-cmsg [<file>]`, CMPL writes its errors and warnings as a JSON document. The default file name is `<model>.messages.json`.

```json
{
  "format": "CmplMessages",
  "formatVersion": 2,
  "cmplVersion": "3.0.0",
  "cmplBuild": "d92a147",
  "model": "error.cmpl",
  "status": "error",
  "messages": [
    {
      "type": "error",
      "module": "compile",
      "text": "symbol 'y' is not defined",
      "location": {"file": "error.cmpl", "line": 2, "column": 10, "endLine": 2, "endColumn": 10},
      "locationText": "error.cmpl:2.10, called from: command line:$1"
    }
  ]
}
```

- `status` is `ok`, `warning` or `error`. Without errors and warnings, `messages` is empty.
- `type` is `warning`, `error` or `fatal`.
- If the error is in a data file, `location` refers to the data file. `calledFrom` is then a list with the places in the model that read it.
- `null` in `location` means that the value is not known, for instance the column in a data file.
- `related` contains further locations if a message refers to several places.

## XML files

The XML formats of CMPL 2 are still available with their own options. Their values have 6 significant digits, `-solution-digits <n>` changes this.

| Option | Format | Default file name |
|---|---|---|
| `-solution-xml [<file>]` | CmplSolution | `<model>.csol` |
| `-cmsg-xml [<file>]` | CmplMessages | `<model>.cmsg` |

## Model files

[Export of the model](12-command-line.md#export-of-the-model) lists the formats for models. Decision variables and constraints have the same names in MPS files as in the solution report. In an nl file they only have numbers, `-nl-names` writes the names to two additional files.
