# Command line

## Running CMPL

A model is solved with

```text
cmpl <model>.cmpl [<options>]
```

The solution report is written to the console. Options start with `-`. Most of them can also be set in the model itself, see [CMPL header](09-header.md). File names without a folder refer to the current folder.

This chapter describes the options that are most often used. `cmpl -help` shows all options, they are also listed in [Command line options](b-options.md).

If an option is preceded by `-no-`, it is switched off, for example `-no-warn-unused`.

## Input

| Option | Meaning |
|---|---|
| `-i <file>` | CMPL file. It can also be specified as the first argument without `-i`. |
| `-include <file>` | Reads a further CMPL file |
| `-data "<file> : <elements>"` | Reads sets and parameters from a [CmplData](10-cmpldata.md) file |
| `-xlsdata "<file> : <elements>"` | Reads sets and parameters from an Excel file, see [CmplXlsData](11-xlsdata.md) |
| `-check-only` | Checks only the syntax of the model. The model is neither executed nor solved. |

## Solver

| Option | Meaning |
|---|---|
| `-solver <solver>` | Solver to be used: `highs`, `scip`, `cbc`, `glpk`, `gurobi` or `cplex` |
| `-opt <solver> <option>=<value>` | Sets an option of the solver |
| `-solver-threads <n>` | Number of threads used by HiGHS or SCIP |
| `-obj <name>` | Objective function to be used if the model contains several (default: the first one) |
| `-int-relax` | Integer and binary variables are used as real variables |
| `-big-M <number>` | Large number used for the linearisation of logical constraints if variables have no bounds, see [Bounds and big M](07-extensions.md#bounds-and-big-m) |
| `-strict-dist <number>` | Minimal distance for `>` and `<` in logical constraints (default 0.0001), see [Strict comparisons](07-extensions.md#strict-comparisons) |
| `-var-prod-linear <level>` | Linearisation of products of variables, see [Products of decision variables](08-nonlinear.md#products-of-decision-variables) |

[Solvers](13-solvers.md) describes these options in detail.

## Solution report

| Option | Meaning |
|---|---|
| `-solutionAscii [<file>]` | Writes the report to a text file (default `<model>.sol`) instead of the console |
| `-solutionCsv [<file>]` | Writes the report to a CSV file (default `<model>.csv`) instead of the console |
| `-solution [<file>]` | Writes the solution to a JSON file for other programs, see [Reports and file formats](15-reports.md) |
| `-display nonZeros` | Shows only variables and constraints with an activity not equal to zero |
| `-display ignoreVars` | Shows no variables |
| `-display ignoreCons` | Shows no constraints |
| `-display var=<name>[*]` | Shows only the variables with this name |
| `-display con=<name>[*]` | Shows only the constraints with this name |
| `-display generatedElements` | Also shows the variables and constraints that CMPL has added to the model |
| `-display solutionPool` | Shows all solutions stored by Gurobi or CPLEX |

## Server

| Option | Meaning |
|---|---|
| `-onServer` | Solves the model on the default server |
| `-url <server>` | Solves the model on this server. Not allowed in the header of the model. |
| `-save-key` | Together with `-url`: asks for the API key and stores it |
| `-default-server` | Shows the default server, or changes it together with `-url` |

See [CMPL server](14-server.md).

## Export of the model

With one of these options, CMPL writes the generated model to a file and does not solve it. If the model contains several objective functions, `-obj <name>` selects one of them. Numbers are written without loss of precision; only MPS with fixed columns is limited to 12 characters for each number.

| Option | Format | Default file name |
|---|---|---|
| `-fm [<file>]` | Free-MPS | `<model>.mps` |
| `-m [<file>]` | MPS with fixed columns | `<model>.mps` |
| `-nl [<file>]` | AMPL nl, also for nonlinear models | `<model>.nl` |
| `-nl-names` | Together with `-nl`: names of the variables and constraints | `<model>.col`, `<model>.row` |
| `-mps-nl [<file>]` | Free-MPS with nonlinear expressions, only for Gurobi from version 14 | `<model>.mps` |
| `-matrix [<file>]` | Coefficients as a readable matrix | `<model>.mat` |

## Messages

| Option | Meaning |
|---|---|
| `-v` | Shows the version |
| `-h [<module>]` | Shows the main options or the options of a module |
| `-help` | Shows all options |
| `-silent` | Suppresses the messages of CMPL |
| `-e [<file>]` | Writes error messages to a file |
| `-cmsg [<file>]` | Writes errors and warnings to a JSON file for other programs, see [Reports and file formats](15-reports.md) |

## Execution of the CMPL code

| Option | Meaning |
|---|---|
| `-threads <n>` | Maximum number of threads that CMPL uses for iterations. This is an experimental feature, see [Multithreading](05-code-blocks.md#multithreading). |
| `-ordered` | Executes all iterations in the order of their sets |

## Files of CMPL

- The folder `.cmpl3` in the home folder of the user contains the settings of the user. It has the file `solvers` for the [solvers installed by the user](13-solvers.md#using-your-own-solvers) and the file `servers` for the [servers](14-server.md#the-file-servers).
- While a model is solved, CMPL uses a temporary folder which is removed afterwards. Several models can be solved at the same time in the same folder.
