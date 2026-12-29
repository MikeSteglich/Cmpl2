# Structure of a model

## General structure of a CMPL model

The structure of a CMPL model follows the standard model of linear programming (LP), which is defined by a linear objective function and linear constraints. [Quadratic and nonlinear models](08-nonlinear.md) have the same structure.

$$
\begin{aligned}
& c^{T} \cdot x && \rightarrow \max! \\
& \text{s.t.} \\
& A \cdot x && \leq b \\
& x && \geq 0
\end{aligned}
$$

In such a model, four different types of objects can be distinguished:

- `variables`, `var`: Decision variables (columns within the linear programming model)
- `objectives`, `obj`: Objective functions (neutral rows within the linear programming model)
- `constraints`, `con`: Constraints (restricted rows within the linear programming model)
- `parameters`, `par`: Given values within the model

A CMPL model consists of definitions of objects of these four types. The model can be divided into sections, each introduced by the name of the object type, and containing the associated definitions. For example, a simple CMPL model can have the following structure:

```cmpl
par:
    // definition of the parameters
var:
    // definition of the variables
obj:
    // definition of the objective(s)
con:
    // definition of the constraints
```

A model can contain several objective functions. The first one is used, unless the option [`-obj <name>`](12-command-line.md#solver) selects another one.

A typical LP problem is the production mix problem. The aim is to find an optimal quantity for the products, depending on given capacities. The objective function is defined by the profit contributions per unit `c` and the variable quantity of the products `x`. The constraints consist of the use of the capacities and the ranges for the decision variables. The use of the capacities is given by the product of the coefficient matrix `A` and the vector of the decision variables `x` and restricted by the vector of the available capacities `b`.

A simple example

$$
\begin{aligned}
& 1 \cdot x_1 + 2 \cdot x_2 + 3 \cdot x_3 && \rightarrow \max! \\
& \text{s.t.} \\
& 5.6 \cdot x_1 + 7.7 \cdot x_2 + 10.5 \cdot x_3 && \leq 15 \\
& 9.8 \cdot x_1 + 4.2 \cdot x_2 + 11.1 \cdot x_3 && \leq 20 \\
& x_n && \geq 0; \quad n \in \{1,2,3\}
\end{aligned}
$$

can be formulated in CMPL as follows:

```cmpl file=production-mix-lp.cmpl objective=4.285714285714286
par:
   c := ( 1, 2, 3 );
   b := ( 15, 20 );

   A := (( 5.6, 7.7, 10.5 ),
         ( 9.8, 4.2, 11.1 ));

var:
   x[defset(c)]: real;

obj:
   profit: c^T * x -> max;

con:
   A * x <= b;
   x >= 0;
```

## Statements and expressions

A CMPL model consists of statements. Each statement is completed with a semicolon. The essential statement is the definition or assignment. A symbol on the left-hand side is assigned the value of the expression on the right-hand side. If the symbol on the left-hand side has not yet been defined, it is thereby defined as well. If the assignment is in a section for an object type, the expression on the right-hand side is converted into an object of this type.

The two most important operators are:

- `:=`: Assignment (assigns the value of the right-hand side expression to the CMPL symbol on the left-hand side)
- `:`: Only allowed for the definition of a decision variable (representing a column in the LP problem matrix), an objective or a constraint (representing a row in the LP problem matrix). The name of the symbol on the left-hand side is used as the name for the column or row in the LP problem matrix represented by the value on the right-hand side. The symbol is assigned an object which can be a decision variable, objective or constraint.

In the example, the following statement defines on the right-hand side a vector with three elements. In addition, a symbol `c` is defined to which the vector is assigned.

```cmpl
par:
    c := ( 1, 2, 3 );
```

A vector with two elements is assigned to a newly defined symbol `b`.

```cmpl
    b := ( 15, 20 );
```

Then a matrix with 2x3 elements is defined on the right-hand side and assigned to the newly defined symbol `A`.

```cmpl
   A := (( 5.6, 7.7, 10.5 ),
         ( 9.8, 4.2, 11.1 ));
```

In the variables section, a vector `x` of decision variables with the type `real` is defined.

```cmpl
var:
   x[defset(c)]: real;
```

The left-hand side defines a vector of variables with the name `x`. The function call `defset(c)` ensures that this vector uses the same indices as the vector `c`. The expression on the right-hand side is the data type `real`. Since the statement is in the `var` section, this expression is converted into a decision variable with data type `real`. Such a decision variable is created and assigned for every element of the vector `x`. The columns in the LP problem matrix for these decision variables are labelled `x[1]`, `x[2]` and `x[3]`.

In the following, the objective function with the name `profit` is defined.

```cmpl
obj:
   profit: c^T * x -> max;
```

The right-hand side (after the colon) is a formula expression, created from symbols defined before and the objective sense `max`. Because the statement is in the `obj` section, this expression is converted into an objective function of the LP problem and assigned to the symbol `profit`. Moreover, the row of this objective function in the LP problem matrix is also labelled `profit`.

The constraints are defined in the constraints section.

```cmpl
con:
   A * x <= b;
   x >= 0;
```

These statements consist of right-hand sides only. Because they are in the `con` section, the formula expression is converted into constraints of the LP problem. Since there is no left-hand side, no symbol or row name is defined. Therefore, the rows are given a default name.

The usual operators can be used in expressions. If the operands are vectors or matrices, a matrix operation is performed. Important operators are:

Arithmetical:

- `+`: Sign or addition, also string concatenation
- `-`: Sign or subtraction
- `*`: Multiplication. If a number is multiplied by a symbol, the operator can be omitted, e.g. `2x` is identical to `2*x`.
- `/`: Division
- `^`: To the power of

Transpose:

- `^T`: Transpose vector or matrix (mainly used in matrix multiplication)

Comparison:

- `=`: Equal to
- `>=`: Greater than or equal
- `<=`: Less than or equal to
- `<>`: Unequal
- `>`: Greater than
- `<`: Less than

Construction operators:

- `( ... )`:
  - Array construction from elements (comma separated) or
  - Function call with the constructed array as parameter or
  - Arithmetical bracketing in expressions
- `[ ... ]`:
  - Tuple construction from elements or
  - Indexing operation using the constructed tuple as index or
  - Parameter for construction of a restricted type
- `..`:
  - Interval construction between lower and upper bound
  - If used in a context where a set is expected, then the interval is converted to a set.

In addition, a CMPL model can contain comments at any point:

- `//`, `#`: Comment up to end of line
- `/* ...  */`: Comment between `/*` and `*/`
