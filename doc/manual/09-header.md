# CMPL header

## Elements of the header

The CMPL header defines CMPL options, solver options and display options for a specific model, and names the external data files which are to be connected to the model. The elements of the header are not part of the model itself and are processed before the model is interpreted.

Each header line starts with `%` as the first character that is not a whitespace. It is followed by the name of a command line option without the leading `-`, and by the arguments of the option, separated by whitespace.

Alternatively, the line can begin with `%arg`. In this case, options and their arguments are specified as on the command line, i.e. with `-` in front of the name of the option. One line can then contain several options.

The elements of the header correspond to the [command line options](12-command-line.md). These rules apply in addition:

- CMPL comments can be used in header lines.
- Only double quotes can be used to enclose arguments that contain whitespace. Double quotes contained therein must be escaped with `\`.
- Except for `%arg`, a value is also considered an argument if it begins with `-`. With `%arg`, it starts a new option, unless it is enclosed in double quotes.
- Options that have to be evaluated before the CMPL file is read cannot be used in the header.
- Options that write files can only write into the folder of the model and its subfolders. On the command line, any folder can be used.
- `-url` is not allowed in the header. The server on which a model is solved can only be chosen on the command line.
- `-solver` on the command line takes precedence over `%solver` in the header. A model can therefore be solved with another solver without changing it.

The most important uses are options for the solver and for the solution report:

| Header line | Meaning |
|---|---|
| `%solver <solver>` | Specifies the solver, see [Solvers](13-solvers.md) |
| `%opt <solver> <option>=<value>` | Specifies an option for a solver. It is only used if this solver is invoked. |
| `%display var=<name>[*][,<name>[*] ...]` | Shows only the variables with these names in the solution report. With an asterisk, all variables with names that start with `<name>` are selected. |
| `%display con=<name>[*][,<name>[*] ...]` | The same for constraints |
| `%display nonZeros` | Shows only variables and constraints with an activity not equal to zero |
| `%display ignoreVars` | Shows no variables |
| `%display ignoreCons` | Shows no constraints |
| `%display solutionPool` | Shows all solutions that Gurobi or CPLEX have stored for an integer problem. The behaviour of the solution pool should be controlled with the options of these solvers. |

Examples:

```cmpl
%solver scip
```

SCIP is used as the solver.

```cmpl
%opt cbc ratio=0.1
%opt glpk nopresol
```

If CBC is the invoked solver, then a MIP gap of 10 % is used. If GLPK is used, then its presolver is switched off.

```cmpl
%arg -solver highs -solutionCsv
```

HiGHS is used as the solver, and the solution report is written as a CSV file.

```cmpl
%display var=x
```

Only the variable `x` is shown in the solution report.

```cmpl
%display con=x*,y*
```

All constraints with names that start with `x` or `y` are shown in the solution report.

## Include

The option `include` specifies a CMPL file whose content is inserted at this point.

- `%include fileName`: Includes the specified CMPL file. A relative name refers to the folder in which the current CMPL file is located.
  
  If the file name contains spaces, then it must be enclosed in double quotes.
  
  If the file name contains a folder, then `/` has to be used as separator, independently of the operating system.

The following file `parameters.cmpl` defines a couple of parameters:

```cmpl file=parameters.cmpl
c := ( 1, 2, 3 );
b := ( 15, 20 );

A := (( 5.6, 7.7, 10.5 ),
      ( 9.8, 4.2, 11.1 ));
```

It is included in the `par` section of the model:

```cmpl file=include.cmpl objective=4.285714285714286
par:
    %include parameters.cmpl

var:
    x[defset(c)]: real[0..];

obj:
    c^T * x -> max;

con:
    A * x <= b;
```

CMPL then generates the following model:

$$
\begin{aligned}
& 1 \cdot x_1 + 2 \cdot x_2 + 3 \cdot x_3 && \rightarrow \max! \\
& \text{s.t.} \\
& 5.6 \cdot x_1 + 7.7 \cdot x_2 + 10.5 \cdot x_3 && \leq 15 \\
& 9.8 \cdot x_1 + 4.2 \cdot x_2 + 11.1 \cdot x_3 && \leq 20 \\
& x_j && \geq 0; \quad j \in \{1,2,3\}
\end{aligned}
$$
