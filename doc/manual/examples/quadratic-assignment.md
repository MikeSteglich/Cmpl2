# Quadratic assignment problem

Assignment problems are special types of linear programming problems which assign assignees to tasks or locations. The goal of this quadratic assignment problem is to find the cheapest assignments of `n` machines to `n` locations. The transport costs are influenced by

- the distance $d_{\mathit{jk}}$between location `j` and location `k` and
- the quantity $t_{\mathit{hi}}$ between machine `h` and machine `i`, which is to be transported.

The assignment of a machine `h` to a location `j` can be formulated with the Boolean variables

$$
x_{\mathit{hj}} = \left\{ \begin{array}{ll} 1 & {,\text{if machine}h\text{is assigned to location}j} \\ 0 & {,\text{if not}} \end{array} \right\}
$$

The general model can be formulated as follows:

$$
\begin{array}{l} {{\sum\limits_{h = 1}^{n}{\sum\limits_{{i = 1}i\neq h}^{n}{\sum\limits_{j = 1}^{n}{\sum\limits_{{k = 1}k\neq j}^{n}{t_{\mathit{hi}}\cdot d_{\mathit{jk}}\cdot x_{\mathit{hj}}\cdot x_{\mathit{ik}}}}}}}\rightarrow\mathit{\min}!} \\ {s.t.} \\ {{{\sum\limits_{j = 1}^{n}x_{\mathit{hj}}} = 1};{h = 1}(1)n} \\ {{{\sum\limits_{h = 1}^{n}x_{\mathit{hj}}} = 1};{j = 1}(1)n} \\ {x_{\mathit{hj}}\in\left\{ 0,1 \right\};{h = 1}(1)n,{j = 1}(1)n} \end{array}
$$

Because of the product $x_{\mathit{hj}}\cdot x_{\mathit{ik}}$in the objective function the model is quadratic programming problem (QP). If the solver called does not support QP (CBC, GLPK), then the products of these variables are equivalently transformation into a set of inequations by CMPL. If the solver supports quadratic optimisation (Cplex, Gurobi, Scip), then the linearisation is switched off automatically and the QP algorithm is used.

Consider the following case: There are 5 machines and 5 locations in the given factory. The quantities of goods which are to be transported between the machines are indicated in the figure below.

As shown in the picture below the machines are not fully connected. Therefore it makes sense to formulate the objective function with a sum over a 2-tuple set with the name edges for the valid combinations between the machines.

$$
\sum\limits_{{({h,i})}\in\mathit{edges}}^{n}{\sum\limits_{j = 1}^{n}{\sum\limits_{{k = 1}k\neq j}^{n}{t_{\mathit{hi}}\cdot d_{\mathit{jk}}\cdot x_{\mathit{hj}}\cdot x_{\mathit{ik}}\rightarrow\mathit{\min}!}}}
$$

The distances between the locations are given in the following table:

| from/to | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| 1 | M | 1 | 2 | 3 | 4 |
| 2 | 2 | M | 1 | 2 | 3 |
| 3 | 3 | 1 | M | 1 | 2 |
| 4 | 2 | 3 | 1 | M | 1 |
| 5 | 5 | 3 | 2 | 1 | M |

The CMPL model `quadratic-assignment.cmpl` can be formulated as follows:

```cmpl
%display nonZeros

par:
    n:=5;
    d[,]:= (     ( 0, 1, 2, 3, 4),
                 ( 2, 0, 1, 2, 3),
                 ( 3, 1, 0, 1, 2),
                 ( 2, 3, 1, 0, 1),
                 ( 5, 3, 1, 1, 0) );

    edges := set ( [1,2] , [1,3], [1,5], [2,3] , [3,4] , [3,5] , [4,5]);
    t[edges] := (10,3,20,15,5,20,35);

var:
    x[1..n,1..n]: binary;

obj:
    costs: sum{  [h,i] in edges, j in 1..n,  k in 1..n , k<>j:
            t[h,i]*d[j,k]*x[h,j]*x[i,k] } ->min;


con:
    location { h in 1..n: sum{ j in 1..n: x[h,j] } = 1; }
    machine { j in 1..n: sum{  h in 1..n: x[h,j] } = 1; }
```

If this problem CMPL was run with HiGHS

```text
Cmpl quadratic-assignment.cmpl
```

then the following solution are found.

```text
---------------------------------------------------------------------------------------------------------
Problem              quadratic-assignment.cmpl
Nr. of variables     165
Nr. of constraints   430
Objective name       costs
Solver name          HIGHS
Display variables    nonzero variables (all)
Display constraints  nonzero constraints (all)
---------------------------------------------------------------------------------------------------------

Objective status     INTEGER OPTIMAL
Objective value      134 (min!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[1,4]                  B                   1                   0                   1                   -
x[2,1]                  B                   1                   0                   1                   -
x[3,2]                  B                   1                   0                   1                   -
x[4,5]                  B                   1                   0                   1                   -
x[5,3]                  B                   1                   0                   1                   -
---------------------------------------------------------------------------------------------------------

Constraints
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
location[1]             E                   1                   1                   1                   -
location[2]             E                   1                   1                   1                   -
location[3]             E                   1                   1                   1                   -
location[4]             E                   1                   1                   1                   -
location[5]             E                   1                   1                   1                   -
machine[1]              E                   1                   1                   1                   -
machine[2]              E                   1                   1                   1                   -
machine[3]              E                   1                   1                   1                   -
machine[4]              E                   1                   1                   1                   -
machine[5]              E                   1                   1                   1                   -
---------------------------------------------------------------------------------------------------------
```

The optimal assignments of machines to locations are given in the table below:

|  |  | locations |  |  |  |  |
|---|---|---|---|---|---|---|
|  |  | 1 | 2 | 3 | 4 | 5 |
| machines | 1 |  |  |  | x |  |
| 2 | x |  |  |  |  |  |
| 3 |  | x |  |  |  |  |
| 4 |  |  |  |  | x |  |
| 5 |  |  | x |  |  |  |

The problem size is 430 constraints and 165 variables including all auxiliary variables and constraints which are not shown in the solution by default.

If CMPL is run with Scip or Cplex

```text
%solver scip
```

then a problem with only 10 constraints and 25 variables are generated and the same solution is found much faster:

```text
---------------------------------------------------------------------------------------------------------
Problem              quadratic-assignment.cmpl
Nr. of variables     25
Nr. of constraints   10
Objective name       costs
Solver name          SCIP
Display variables    nonzero variables (all)
Display constraints  nonzero constraints (all)
---------------------------------------------------------------------------------------------------------

Objective status     optimal solution found
Objective value      134 (min!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[1,4]                  B                   1                   0                   1                   -
x[2,1]                  B                   1                   0                   1                   -
x[3,2]                  B                   1                   0                   1                   -
x[4,5]                  B                   1                   0                   1                   -
x[5,3]                  B                   1                   0                   1                   -
---------------------------------------------------------------------------------------------------------

Constraints
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
location[1]             E                   1                   1                   1                   -
location[2]             E                   1                   1                   1                   -
location[3]             E                   1                   1                   1                   -
location[4]             E                   1                   1                   1                   -
location[5]             E                   1                   1                   1                   -
machine[1]              E                   1                   1                   1                   -
machine[2]              E                   1                   1                   1                   -
machine[3]              E                   1                   1                   1                   -
machine[4]              E                   1                   1                   1                   -
machine[5]              E                   1                   1                   1                   -
---------------------------------------------------------------------------------------------------------
```
