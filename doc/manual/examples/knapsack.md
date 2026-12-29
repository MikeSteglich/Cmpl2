# The knapsack problem

Given a set of items with specified weights and values, the problem is to find a combination of items that fills a knapsack (container, room, ...) to maximise the value of the knapsack subject to its restricted capacity or to minimise the weight of items in the knapsack subject to a predefined minimum value.

In this example there are 10 boxes, which can be sold on the market at a defined price.

| Box | Price [€/box] | Weight [pounds] |
|---:|---:|---:|
| 1 | 100 | 10 |
| 2 | 80 | 5 |
| 3 | 50 | 8 |
| 4 | 150 | 11 |
| 5 | 55 | 12 |
| 6 | 20 | 4 |
| 7 | 40 | 6 |
| 8 | 50 | 9 |
| 9 | 200 | 10 |
| 10 | 100 | 11 |

- What is the optimal combination of boxes if you are seeking to maximise the total sales and are able to carry a maximum of 60 pounds?
- What is the optimal combination of boxes if you are seeking to minimise the weight of the transported boxes bearing in mind that the minimum total sales must be at least €600?

## Model 1: maximise the total sales

The mathematical model can be formulated as follows:

$$
\begin{aligned}
& 100 x_1 + 80 x_2 + 50 x_3 + 150 x_4 + 55 x_5 + 20 x_6 + 40 x_7 + 50 x_8 + 200 x_9 + 100 x_{10} && \rightarrow \max! \\
& \text{s.t.} \\
& 10 x_1 + 5 x_2 + 8 x_3 + 11 x_4 + 12 x_5 + 4 x_6 + 6 x_7 + 9 x_8 + 10 x_9 + 11 x_{10} && \leq 60 \\
& x_{j} && \in \{0,1\}; \quad j = 1(1)10
\end{aligned}
$$

The data are saved in the CmplData file `knapsack-data.cdat`:

```cdat file=knapsack-data.cdat
boxes set < 1..10 >

#weight of the boxes
w[boxes] < 10 5 8 11 12 4 6 9 10 11 >

#price per box
p[boxes] < 100 80 50 150 55 20 40 50 200 100 >

#max capacity
maxWeight < 60 >

#min sales
minSales < 600 >
```

A simple CMPL model `knapsack-max.cmpl` can be formulated as follows:

```cmpl file=knapsack-max.cmpl objective=700
%data knapsack-data.cdat
#show only activities unequal to zero in the solution
%display nonZeros

var:
    x[boxes] : binary;
obj:
    sales: p^T * x ->max;
con:
    weight: w^T * x <= maxWeight;
```

CMPL command:

```text
cmpl knapsack-max.cmpl
```

Solution:

```text output=knapsack-max.cmpl
---------------------------------------------------------------------------------------------------------
Problem              knapsack-max.cmpl
Nr. of variables     10
Nr. of constraints   1
Objective name       sales
Solver name          HIGHS
Display variables    nonzero variables (all)
Display constraints  nonzero constraints (all)
---------------------------------------------------------------------------------------------------------

Objective status     INTEGER OPTIMAL
Objective value      700 (max!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[1]                    B                   1                   0                   1                   -
x[2]                    B                   1                   0                   1                   -
x[3]                    B                   1                   0                   1                   -
x[4]                    B                   1                   0                   1                   -
x[6]                    B                   1                   0                   1                   -
x[9]                    B                   1                   0                   1                   -
x[10]                   B                   1                   0                   1                   -
---------------------------------------------------------------------------------------------------------

Constraints
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
weight                  L                  59                -inf                  60                   -
---------------------------------------------------------------------------------------------------------
```

## Model 2: minimise the weight

The mathematical model can be formulated as follows:

$$
\begin{aligned}
& 10 x_1 + 5 x_2 + 8 x_3 + 11 x_4 + 12 x_5 + 4 x_6 + 6 x_7 + 9 x_8 + 10 x_9 + 11 x_{10} && \rightarrow \min! \\
& \text{s.t.} \\
& 100 x_1 + 80 x_2 + 50 x_3 + 150 x_4 + 55 x_5 + 20 x_6 + 40 x_7 + 50 x_8 + 200 x_9 + 100 x_{10} && \geq 600 \\
& x_{j} && \in \{0,1\}; \quad j = 1(1)10
\end{aligned}
$$

A simple CMPL model `knapsack-min.cmpl` can be formulated as follows:

```cmpl file=knapsack-min.cmpl objective=47
%data knapsack-data.cdat
#show only activities unequal to zero in the solution
%display nonZeros

var:
    x[boxes] : binary;
obj:
    weight: w^T * x ->min;
con:
    sales: p^T * x >= minSales;
```

CMPL command:

```text
cmpl  knapsack-min.cmpl
```

Solution:

```text output=knapsack-min.cmpl
---------------------------------------------------------------------------------------------------------
Problem              knapsack-min.cmpl
Nr. of variables     10
Nr. of constraints   1
Objective name       weight
Solver name          HIGHS
Display variables    nonzero variables (all)
Display constraints  nonzero constraints (all)
---------------------------------------------------------------------------------------------------------

Objective status     INTEGER OPTIMAL
Objective value      47 (min!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[1]                    B                   1                   0                   1                   -
x[2]                    B                   1                   0                   1                   -
x[4]                    B                   1                   0                   1                   -
x[9]                    B                   1                   0                   1                   -
x[10]                   B                   1                   0                   1                   -
---------------------------------------------------------------------------------------------------------

Constraints
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
sales                   G                 630                 600                 inf                   -
---------------------------------------------------------------------------------------------------------
```
