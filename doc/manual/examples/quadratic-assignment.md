# Quadratic assignment problem

Assignment problems are special types of linear programming problems which assign assignees to tasks or locations. The goal of this quadratic assignment problem is to find the cheapest assignments of $n$ machines to $n$ locations. The transport costs are influenced by

- the distance $d_{\mathit{jk}}$ between location $j$ and location $k$ and
- the quantity $t_{\mathit{hi}}$ between machine $h$ and machine $i$, which is to be transported.

The assignment of a machine $h$ to a location $j$ can be formulated with the Boolean variables

$$
x_{hj} = \begin{cases} 1, & \text{if machine } h \text{ is assigned to location } j \\ 0, & \text{if not} \end{cases}
$$

The general model can be formulated as follows:

$$
\begin{aligned}
& \sum_{h=1}^{n} \sum_{\substack{i=1 \\ i \neq h}}^{n} \sum_{j=1}^{n} \sum_{\substack{k=1 \\ k \neq j}}^{n} t_{hi} \cdot d_{jk} \cdot x_{hj} \cdot x_{ik} && \rightarrow \min! \\
& \text{s.t.} \\
& \sum_{j=1}^{n} x_{hj} && = 1; \quad h = 1(1)n \\
& \sum_{h=1}^{n} x_{hj} && = 1; \quad j = 1(1)n \\
& x_{hj} && \in \{0,1\}; \quad h = 1(1)n,\; j = 1(1)n
\end{aligned}
$$

Because of the product $x_{\mathit{hj}}\cdot x_{\mathit{ik}}$ in the objective function, this is a quadratic model. CMPL therefore uses SCIP. If the selected solver does not support quadratic models (HiGHS, CBC, GLPK), CMPL transforms the products into an equivalent set of linear constraints.

Consider the following case: There are 5 machines and 5 locations in the given factory. The quantities of goods which are to be transported between the machines are given in the following table. Pairs of machines that are not listed do not exchange goods.

| Machines | 1–2 | 1–3 | 1–5 | 2–3 | 3–4 | 3–5 | 4–5 |
|---|---:|---:|---:|---:|---:|---:|---:|
| Quantity | 10 | 3 | 20 | 15 | 5 | 20 | 35 |

Therefore it makes sense to formulate the objective function with a sum over a 2-tuple set with the name `edges` for the valid combinations between the machines.

$$
\sum_{(h,i) \in edges} \sum_{j=1}^{n} \sum_{\substack{k=1 \\ k \neq j}}^{n} t_{hi} \cdot d_{jk} \cdot x_{hj} \cdot x_{ik} \rightarrow \min!
$$

The distances between the locations are given in the following table:

| from/to | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| 1 | – | 1 | 2 | 3 | 4 |
| 2 | 2 | – | 1 | 2 | 3 |
| 3 | 3 | 1 | – | 1 | 2 |
| 4 | 2 | 3 | 1 | – | 1 |
| 5 | 5 | 3 | 1 | 1 | – |

The CMPL model `quadratic-assignment.cmpl` can be formulated as follows:

```cmpl file=quadratic-assignment.cmpl objective=134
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

The command

```text
cmpl quadratic-assignment.cmpl
```

solves the problem with SCIP:

```text output=quadratic-assignment.cmpl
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

The optimal assignment of the machines to the locations is:

| Machine | 1 | 2 | 3 | 4 | 5 |
|---|---:|---:|---:|---:|---:|
| Location | 4 | 1 | 2 | 5 | 3 |

With `-solver highs`, CMPL linearises the products and HiGHS finds the same solution. The model then has 165 variables and 430 constraints instead of 25 variables and 10 constraints. The additional variables and constraints are not shown in the solution report. `%display generatedElements` shows them.

## Several solutions

It can be interesting to see all integer solutions that a solver finds during the optimisation. Gurobi and CPLEX store them in a solution pool. With the following header lines, all stored solutions are shown in the report, without the constraints:

```cmpl
%solver cplex
%display solutionPool
%display ignoreCons
```

The behaviour of the solution pool should be controlled with the options of the solver, for example `%opt gurobi PoolSolutions=20`.
