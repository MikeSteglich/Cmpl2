# Solvers

## Overview

| Solver | Name in CMPL | Part of the CMPL package | Linear, integer | Quadratic | General nonlinear |
|---|---|---|---|---|---|
| HiGHS | `highs` | yes | yes | after linearisation | no |
| SCIP | `scip` | yes | yes | yes | yes |
| CBC | `cbc` | no | yes | after linearisation | no |
| GLPK | `glpk` | no | yes | after linearisation | no |
| Gurobi | `gurobi` | no | yes | yes | from version 14 |
| CPLEX | `cplex` | no | yes | yes | no |

If no solver is specified, CMPL uses HiGHS for linear models and SCIP for quadratic and general nonlinear models. A specific solver is selected on the command line

```text
cmpl <model>.cmpl -solver scip
```

or in the header of the model:

```text
%solver scip
```

Options of a solver are set with `%opt` in the header or with `-opt` on the command line. They are only used if this solver is invoked. A model can therefore contain options for several solvers.

```text
%opt highs time_limit=60
%opt scip limits/time=60
```

`-solver-threads <n>` sets the number of threads for HiGHS and SCIP. With more than one thread, HiGHS uses its parallel search and SCIP its concurrent solving.

## Using your own solvers

CBC, GLPK, Gurobi and CPLEX have to be installed separately. The file `solvers` in the folder `.cmpl3` of the home folder tells CMPL where to find their programs. On Windows it is `%USERPROFILE%\.cmpl3\solvers`, on macOS and Linux `~/.cmpl3/solvers`. In Cmpl Studio, the solvers can be set in the settings.

The file contains one line per solver:

```text
# solver   program
CBC        /opt/cbc/bin/cbc
GLPK       /usr/bin/glpsol
CPLEX      /Applications/CPLEX_Studio2211/cplex/bin/arm64_osx/cplex
GUROBI     ~/gurobi/bin/gurobi_cl
```

- The path has to be absolute or start with `~/`. Paths with spaces are not enclosed in quotes.
- If there are several lines for a solver, the last one is used.
- The file can also name another version of HiGHS or SCIP. It takes precedence over the solvers of the CMPL package.
- If the environment variable `CMPL_SOLVERS` is set, CMPL reads the file named there instead.

Gurobi on macOS and Linux is found without this file if `/usr/local/bin/gurobi_cl` exists, as is usual after its installation.

## HiGHS

HiGHS is an open-source solver for linear, integer and quadratic optimisation. It is the default solver of CMPL. CMPL uses it for linear and integer problems. By default, CMPL sets a relative MIP gap of 0.00001 and uses up to 4 threads.

The options are described at <https://ergo-code.github.io/HiGHS/dev/options/definitions/>.

```text
%opt highs mip_rel_gap=0.01
```

## SCIP

SCIP is an open-source solver for integer and nonlinear optimisation, developed at the Zuse Institute Berlin and other institutions. It is used automatically for quadratic and general nonlinear models, see [Quadratic and nonlinear models](08-nonlinear.md).

SCIP does not provide marginals. The names of the options contain slashes, and the equals sign between name and value is required. The options are described at <https://scipopt.org/doc/html/PARAMETERS.php>.

```text
%opt scip limits/gap=0.01
```

## CBC

CBC (COIN-OR branch and cut) is an open-source solver for linear and integer optimisation, see <https://github.com/coin-or/Cbc>.

```text
%opt cbc ratio=0.01
```

## GLPK

GLPK (GNU Linear Programming Kit) is an open-source package for linear and integer optimisation, see <https://www.gnu.org/software/glpk/>. CMPL uses its program `glpsol` and passes its options.

```text
%opt glpk nopresol
```

## Gurobi

Gurobi is a commercial solver for linear, quadratic and, from version 14, general nonlinear problems, see <https://www.gurobi.com>. CMPL uses its program `gurobi_cl`. Python is not required.

All parameters of Gurobi can be used, except those which name the files that CMPL uses itself, such as `ResultFile` and `LogFile`.

```text
%opt gurobi MIPGap=0.01
```

Gurobi does not provide marginals for models with quadratic constraints. If Gurobi has found several solutions of an integer problem, `%display solutionPool` shows all of them.

## CPLEX

CPLEX is a commercial solver by IBM for linear and quadratic problems, see <https://www.ibm.com/products/ilog-cplex-optimization-studio>. CMPL uses the interactive optimizer `cplex`. Options have the names of the interactive optimizer, the parts of the name are separated by slashes.

```text
%opt cplex mip/tolerances/mipgap=0.01
```

`%display solutionPool` shows all solutions that are stored in the solution pool.

## Other solvers

Solvers that are not supported directly can read a file exported by CMPL, see [Export of the model](12-command-line.md#export-of-the-model). Free-MPS files are read by practically all solvers for linear problems. AMPL nl files are also read by many solvers for nonlinear problems.
