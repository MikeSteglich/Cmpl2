# CMPL

CMPL (<Coliop|Coin> Mathematical Programming Language) is a mathematical programming language and a system for mathematical programming and optimisation of linear, quadratic and nonlinear optimisation problems.
The CMPL syntax is similar in formulation to the original mathematical model but also includes syntactic elements from modern programming languages. CMPL is intended to combine the clarity of mathematical models with the flexibility of programming languages.
CMPL executes HiGHS, SCIP, CBC, GLPK, Gurobi or CPLEX directly to solve the generated model instance. HiGHS as the standard solver and SCIP for quadratic and nonlinear models are part of the package. Because it is also possible to transform the mathematical problem into MPS or AMPL nl files, alternative solvers can be used.
CMPL is an open-source project licensed under GPL. It is written in C++ and is available for Windows, macOS and Linux.

# Packages

There are three separate packages. Each of them contains CMPL, HiGHS and SCIP, so only the one you want to work with has to be installed.

| Package | For | Source code |
|---|---|---|
| **CMPL** | the command line and scripts | this repository |
| **Cmpl Studio** | working with models in an application, also in the browser | https://github.com/MikeSteglich/CmplIde |
| **pyCMPL** | Python applications, installed with `pip` | https://github.com/MikeSteglich/pyCmpl |

Models can also be solved on a server: https://github.com/MikeSteglich/CmplServer

# Installation of CMPL

Unpack the file for your system into any folder, an installation is not required:

| System | File |
|---|---|
| Windows | `Cmpl-windows-x86_64.zip` |
| Linux | `Cmpl-linux-x86_64.tar.gz` |
| macOS 14 or later, Apple silicon | `Cmpl-macos-arm64.zip` |
| macOS 14 or later, Intel | `Cmpl-macos-x86_64.zip` |

The folder `Cmpl` contains the script `cmpl` (Windows: `cmpl.bat`). `cmpl model.cmpl` solves a model, `cmpl -help` shows all options. To use the command in every folder, add `Cmpl` to the `Path` on Windows. On macOS and Linux, create a link:

```
sudo mkdir -p /usr/local/bin
sudo ln -s ~/Cmpl/cmpl /usr/local/bin/cmpl
```

The manual is in `doc/cmpl-manual.html` of the package, its source is in [doc/manual](doc/manual/README.md). [dist/README.md](dist/README.md) describes how the packages are built.

# Support

Please use the GitHub functionalities to post issues and bugs at https://github.com/coin-or/Cmpl/issues or for general discussions at https://github.com/coin-or/Cmpl/discussions.

# Authors 

### CMPL

Thomas Schleiff - Halle(Saale), Germany

Mike Steglich - Technical University of Applied Sciences Wildau, Germany
