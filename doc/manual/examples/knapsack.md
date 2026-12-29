# The knapsack problem

Given a set of items with specified weights and values, the problem is to find a combination of items that fills a knapsack (container, room, ...) to maximize the value of the knapsack subject to its restricted capacity or to minimize the weight of items in the knapsack subject to a predefined minimum value.

In this example there are 10 boxes, which can be sold on the market at a defined price.

```text
box number
```

price

[€/box]

weight

[pounds]

```text
1
```

100

10

```text
2
```

80

5

```text
3
```

50

8

```text
4
```

150

11

```text
5
```

55

12

```text
6
```

20

4

```text
7
```

40

6

```text
8
```

50

9

```text
9
```

200

10

```text
10
```

100

11

- What is the optimal combination of boxes if you are seeking to maximize the total sales and are able to carry a maximum of 60 pounds?
- What is the optimal combination of boxes if you are seeking to minimize the weight of the transported boxes bearing in mind that the minimum total sales must be at least €600?

Model 1: maximize the total sales

The mathematical model can be formulated as follows:

$$
\begin{matrix} \left. {{{{{{{{{{100 \cdot x_{1}} + {80 \cdot x_{2}}} + {50 \cdot x_{3}}} + {150 \cdot x_{4}}} + {55 \cdot x_{5}}} + {20 \cdot x_{6}}} + {40 \cdot x_{7}}} + {50 \cdot x_{8}}} + {200 \cdot x_{9}}} + {100 \cdot x_{10}}}\rightarrow\max! \right. \\ {s.t.} \\ {{{{{{{{{{{10 \cdot x_{1}} + {5 \cdot x_{2}}} + {8 \cdot x_{3}}} + {11 \cdot x_{4}}} + {12 \cdot x_{5}}} + {4 \cdot x_{6}}} + {6 \cdot x_{7}}} + {9 \cdot x_{8}}} + {10 \cdot x_{9}}} + {11 \cdot x_{10}}} \leq 60} \\ {{x_{j} \in \left\{ 0,1 \right\}};{j = 1}(1)10} \end{matrix}
$$

The basic data is saved in the CMPL file `knapsack-data.cdat`:

```text
%boxes set < 1..10 >

#weight of the boxes
%w[boxes] < 10 5 8 11 12 4 6 9 10 11 >

#price per box
%p[boxes] <100 80 50 150 55 20 40 50 200 100 >

#max capacity
%maxWeight <60>

#min sales
%minSales <600>
```

A simple CMPL model `knapsack-max.cmpl` can be formulated as follows:

```cmpl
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

```text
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

Model 2: minimize the weight

The mathematical model can be formulated as follows:

$$
\begin{matrix} \left. {{{{{{{{{{10 \cdot x_{1}} + {5 \cdot x_{2}}} + {8 \cdot x_{3}}} + {11 \cdot x_{4}}} + {12 \cdot x_{5}}} + {4 \cdot x_{6}}} + {6 \cdot x_{7}}} + {9 \cdot x_{8}}} + {10 \cdot x_{9}}} + {11 \cdot x_{10}}}\rightarrow\min! \right. \\ {s.t.} \\ {{{{{{{{{{{100 \cdot x_{1}} + {80 \cdot x_{2}}} + {50 \cdot x_{3}}} + {150 \cdot x_{4}}} + {55 \cdot x_{5}}} + {20 \cdot x_{6}}} + {40 \cdot x_{7}}} + {50 \cdot x_{8}}} + {200 \cdot x_{9}}} + {100 \cdot x_{10}}} \geq 600} \\ {{x_{j} \in \left\{ 0,1 \right\}};{j = 1}(1)10} \end{matrix}
$$

A simple CMPL model `knapsack-min-basic.cmpl` can be formulated as follows:

```cmpl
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

```text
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
