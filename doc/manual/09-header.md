# CMPL header

## CMPL Header elements

A CMPL header is intended to define CMPL options, solver options and display options for the specific CMPL model. An additional intention of the CMPL header is to specify external data files which are to be connected to the CMPL model. The elements of the CMPL header are not part of the CMPL model and are processed before the CMPL model is interpreted.

The elements of CMPL header correspond to the command line options that can be used in the call to CMPL. Exceptions are only those command line options that must already be evaluated before the CMPL file is read and therefore cannot be used in CMPL header.

Each line for CMPL header starts with % as the first non-whitespace character. This is followed by the name of the command line option (without the -, which introduces a command line option in the command line). This is followed by the arguments of the command line option, separated by whitespace.

Alternatively, the line can begin with `%arg`. In this case, command line options and their arguments can be specified as on the command line itself (i.e. with - in front of the name of the command line option). Several command line options can then also be on one line.

There are the following minor differences in syntax between specifying options directly on the command line or in the CMPL header:

- CMPL comments can also be used in CMPL header lines as desired.
- In the CMPL header, only double quotes can be used to enclose arguments that contain whitespaces. Double quotes contained therein must be escaped with \. On the command line, however, the operating system-specific rules apply.
- Except for `%arg`, a value is also considered an argument if it begins with -. With `%arg`, on the other hand, a new command line option is started with it, so that several command line options can be in one CMPL header line. If the value is enclosed in double quotes, it is also considered an argument with `%arg`.

Important uses of CMPL headers include specifying options for the solver and for the result display:

- `%solver solverName`: Specifies the solver
- `%opt solverName solverOpt [solverOptVal]`: Specifies an option for a solver
- `%display var|con=name[*][,name1[*]]`: Sets variable name(s) or constraint name(s) that are to be displayed in one of the solution reports. Different names are to be separated by spaces.
  
  If name is combined with the asterix * then all variables or constraints with names that start with name are selected.
- `%display nonZeros`: Only variables and constraints with nonzero activities are shown in the solution report.
- `%display ignoreCons`: Ignores constraints in the solution report. Only variables are shown in the solution report.
- `%display ignoreVars`: Ignores variables in the solution report. Only constraints are shown in the solution report.
- `%display solutionPool`: Gurobi and Cplex are able to generate and store multiple solutions to a mixed integer programming (MIP) problem. With the display option solutionPool feasible integer solutions found during a MIP optimisation can be shown in the solution report. It is recommended to control the behaviour of the solution pool by setting the particular Gurobi or Cplex solver options.

Examples:

```text
%solver glpk
```

GLPK is used as the solver.

```text
%solutionAscii
```

CMPL writes the optimisation results in an ASCII file.

```cmpl
%arg -solver cbc ↵
         -url http://194.95.44.187:8008
```

CBC is to be executed on a CMPLServer located at 194.95.44.187.

```cmpl
%opt cbc ratio=0.1
```

If CBS is the invokes solver then a MipGap of 10% is used.

```cmpl
%opt glpk nopresol
```

If GLPK is used then the pre-solver is switched off.

```cmpl
%display var=x
```

Only the variable x is to be displayed in the solution report.

```cmpl
%display con=x*,y*
```

All constraints with names that start with x or y are shown in the solution report.

## Include

The command line option include can be used to specify a CMPL file to be included. It is particularly useful to use this as a CMPL header, as the specified CMPL file is inserted at this point.

- `%include fileName`: Includes the specified CMPL file (relative to the directory in which the current CMPL file is located).
  
  If the file name contains spaces, then it must be enclosed in double quotes.
  
  If the file name contains a directory specification, then / has to be used as separator (independently of the operation system).

The following CMPL file parameters.cmpl is used for the definition of a couple of parameters:

```cmpl
par:
    %include parameters.cmpl

var:
    x[defset(c)]: real[0..];

obj:
    c^T * x -> max;
con:
    A * x <= b;
```

Using include CMPL generates the following model:

$$
\begin{matrix} {1\cdot{x_{1} + 2}\cdot{x_{2} + 3}\cdot x_{3}\rightarrow\mathit{\max}!} \\ {s.t.} \\ {5.6\cdot{x_{1} + 7.7}\cdot{x_{2} + 10.5}\cdot x_{3}\leq 15} \\ {9.8\cdot{x_{1} + 4.2}\cdot{x_{2} + 11.1}\cdot x_{3}\leq 20} \\ {x_{j}\geq 0;{j = 1}(1)3} \end{matrix}
$$

- `c := ( 1, 2, 3 );`, `b := ( 15, 20 );`, `A := ( ( 5.6, 7.7, 10.5 ),`, `( 9.8, 4.2, 11.1 ) );`: parameters.cmpl
