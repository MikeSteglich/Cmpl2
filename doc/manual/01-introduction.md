# Introduction

## About CMPL

CMPL (Coliop|Coin Mathematical Programming Language) is a mathematical programming language and a system for mathematical programming and optimisation. It solves linear, quadratic and general nonlinear optimisation problems with real, integer and binary decision variables.

The syntax of CMPL is similar to the original mathematical model but also includes elements of modern programming languages. CMPL is intended to combine the clarity of mathematical models with the flexibility of programming languages.

CMPL runs HiGHS, SCIP, CBC, GLPK, Gurobi or CPLEX to solve a model. HiGHS and SCIP are part of every package. Other solvers can be used by exporting a model as an MPS or AMPL nl file.

These programs belong to CMPL:

- **CMPL** itself, a command line program for Windows, macOS and Linux
- **Cmpl Studio**, an application for editing and solving CMPL models. It is available for Windows, macOS and Linux and as a web application.
- **pyCMPL**, the application programming interface for Python. It has [its own manual](https://github.com/MikeSteglich/pyCmpl/blob/devCmpl3/doc/manual/README.md).
- **CmplServer**, a server on which models can be solved remotely, see [CMPL server](14-server.md)

CMPL is open-source software under the GPL version 3, pyCMPL under the LGPL version 3. Cmpl Studio and CmplServer are licensed under the AGPL version 3.

This manual describes CMPL 3. [Changes from CMPL 2](c-changes.md) lists the differences from the previous version.

## Installation

CMPL, Cmpl Studio and pyCMPL are separate packages. Each of them contains everything that is needed to solve a model, including HiGHS and SCIP, so only the package you want to work with has to be installed.

| Package | For | Files |
|---|---|---|
| Cmpl Studio | working with models in an application | `CmplStudio-…` |
| CMPL | the command line and scripts | `Cmpl-…` |
| pyCMPL | Python applications | installed with `pip` |

The packages for macOS need macOS 14 or later. There is one for Macs with Apple silicon (`arm64`) and one for Macs with an Intel processor (`x86_64`).

### Cmpl Studio

- **Windows:** Unpack the ZIP file into any folder and start `Cmpl Studio.exe` in the folder `CmplStudio\Cmpl Studio`. At the first start, Windows may show a warning because the program is not known to it. Select "More info" and "Run anyway".
- **macOS:** Open the disk image and drag Cmpl Studio into the `Applications` folder.
- **Linux:** Unpack the tar.gz file into any folder and start `Cmpl Studio` in the folder `CmplStudio/Cmpl Studio`. GTK 3 and at least the C library of Ubuntu 22.04 (glibc 2.35) are required.

### CMPL for the command line

Unpack the file into any folder. An installation is not necessary. The new folder `Cmpl` contains the script `cmpl` (Windows: `cmpl.bat`), which solves a model:

```text
cmpl model.cmpl
```

To use the command in every folder, make it known to the system:

- **Windows:** Add the folder `Cmpl` to the environment variable `Path` (search for "environment variables" in the Windows settings) and open a new terminal.
- **macOS and Linux:** Create a link in a folder that is searched for programs, for example if CMPL is in the home folder:

  ```text
  sudo mkdir -p /usr/local/bin
  sudo ln -s ~/Cmpl/cmpl /usr/local/bin/cmpl
  ```

On Windows, names of files and folders can contain characters of other languages from Windows 10, version 1903, on.

### pyCMPL

pyCMPL is installed with `pip`, see the [manual of pyCMPL](https://github.com/MikeSteglich/pyCmpl/blob/devCmpl3/doc/manual/01-introduction.md#installation).

### Cmpl Studio in the browser

The web version of Cmpl Studio needs no installation, only the address of a [CMPL server](14-server.md) and an API key. The models are always solved on this server with HiGHS or SCIP. The files stay on your own computer. Chrome and Edge can save directly into the opened files. In Safari and Firefox, saving downloads the changed files. There, it is best to work with a CMPL bundle (`.cmplz`), a single file with the model and all its data.

### Version

On the command line, the command

```text
cmpl -v
```

shows the version. The code in parentheses identifies the exact state of the source code from which CMPL was built. Please include it when you report a problem.

## A first model

A company produces two products. A unit of the first product contributes 30 € to the profit and a unit of the second one 20 €. The products use the time of a machine and the working time of the staff:

| | Product 1 | Product 2 | available [h] |
|---|---:|---:|---:|
| machine [h/unit] | 2 | 1 | 100 |
| staff [h/unit] | 1 | 1 | 80 |

Which quantities maximise the profit contribution? The mathematical model is

$$
\begin{aligned}
& 30 \cdot x_1 + 20 \cdot x_2 && \rightarrow \max! \\
& \text{s.t.} \\
& 2 \cdot x_1 + x_2 && \leq 100 \\
& x_1 + x_2 && \leq 80 \\
& x_1, x_2 && \geq 0
\end{aligned}
$$

A CMPL file is a plain text file with the extension `.cmpl`. It should be saved as UTF-8, the usual encoding of current editors. This is necessary if it contains characters such as ä, é or ł. Save the following model as `first.cmpl`:

```cmpl file=first.cmpl objective=1800
par:
    c := (30, 20);            # profit contribution per unit

var:
    x[1..2]: real[0..];       # production quantities

obj:
    profit: c^T * x -> max;

con:
    machine: 2*x[1] + x[2] <= 100;
    staff:     x[1] + x[2] <= 80;
```

The model consists of sections for parameters (`par`), decision variables (`var`), objective functions (`obj`) and constraints (`con`). The parameters contain the data of the problem. `c^T * x` is the scalar product of the vectors `c` and `x`. The names in front of the colons, such as `profit` and `machine`, appear in the solution report.

In the folder of the file, solve the model with

```text
cmpl first.cmpl
```

In Cmpl Studio, open the file and run it. CMPL shows messages of the solver and then the solution report:

```text output=first.cmpl
---------------------------------------------------------------------------------------------------------
Problem              first.cmpl
Nr. of variables     2
Nr. of constraints   2
Objective name       profit
Solver name          HIGHS
Display variables    (all)
Display constraints  (all)
---------------------------------------------------------------------------------------------------------

Objective status     OPTIMAL
Objective value      1800 (max!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[1]                    C                  20                   0                 inf                   0
x[2]                    C                  60                   0                 inf                   0
---------------------------------------------------------------------------------------------------------

Constraints
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
machine                 L                 100                -inf                 100                  10
staff                   L                  80                -inf                  80                  10
---------------------------------------------------------------------------------------------------------
```

It is optimal to produce 20 units of the first and 60 units of the second product, with a profit contribution of 1800 €. The column `Activity` contains the values of the variables and of the left-hand sides of the constraints. Both capacities are fully used. The marginal of the constraint `machine` is its shadow price: one additional machine hour increases the profit contribution by 10 €. [Reports and file formats](15-reports.md) describes the report in detail.

## How to read this manual

- [Structure of a model](02-model-structure.md) to [Quadratic and nonlinear models](08-nonlinear.md) describe the language.
- [CMPL header](09-header.md) to [CmplXlsData](11-xlsdata.md) describe how options are set and how data are read from text files and Excel files.
- [Command line](12-command-line.md) to [Reports and file formats](15-reports.md) describe the use of the program.
- [Examples](16-examples.md) contains complete models for typical problems.
- The [Language reference](a-reference.md) and the [Command line options](b-options.md) are intended for looking things up.
