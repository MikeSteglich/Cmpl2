# Transportation problem using a 2-tuple set

In the case that not all of the connections are possible for technological or commercial reasons then the [standard transport problem](transportation.md) has to be modified. It is also assumed that the total demand is greater than the supplies.

The mathematical model is based on the 2-tuple set `edges` that contains only the valid connections between the plants and the centres.

$$
\begin{aligned}
& \sum_{(i,j) \in edges} c_{ij} \cdot x_{ij} && \rightarrow \min! \\
& \text{s.t.} \\
& \sum_{(k,j) \in edges,\; k=i} x_{kj} && = s_{i}; \quad i = 1(1)m \\
& \sum_{(i,l) \in edges,\; l=j} x_{il} && \leq d_{j}; \quad j = 1(1)n \\
& x_{ij} && \geq 0; \quad (i,j) \in edges
\end{aligned}
$$

The sets and parameters are specified in `transportation-tuple.cdat`

```cdat file=transportation-tuple.cdat
edges set[2] < 1 1  1 2  1 4
               2 2  2 3  2 4
               3 1  3 3 >

plants set < 1..3 >
centres set < 1..4 >

s[plants] < 5000 6000 2500 >
d[centres] < 6000 4000 2000 2500 >

c[edges] < 3 2 6 5 2 3 2 4 >
```

that is connected to the CMPL model `transportation-tuple.cmpl`:

```cmpl file=transportation-tuple.cmpl objective=36500
%data : plants set, centres set, edges set[2], c[edges] , s[plants] , d[centres]
%display nonZeros

var:
     x[edges]: real;
obj:
     costs: sum{ [i,j] in edges : c[i,j]*x[i,j] } ->min;
con:
     supplies {i in plants : sum{j in edges *> [i,*] : x[i,j]} = s[i];}
     demands  {j in centres: sum{i in edges *> [*,j] : x[i,j]} <= d[j];}
```

The two constraints use a set pattern matching to generate the 1-tuple sets used for the sum-loops. An alternative formulation can be used as follows:

```cmpl
supplies {i in plants : sum{j in centres, [i,j] in edges : x[i,j]} = s[i];}
demands  {j in centres: sum{i in plants, [i,j] in edges: x[i,j]} <= d[j];}
```

In this case, the sum-loops iterate over the entire set of the centres or plants, but it is checked whether the index tuple `[i,j]` exists in the 2-tuple set `edges`.

Solution:

```text output=transportation-tuple.cmpl
---------------------------------------------------------------------------------------------------------
Problem              transportation-tuple.cmpl
Nr. of variables     8
Nr. of constraints   7
Objective name       costs
Solver name          HIGHS
Display variables    nonzero variables (all)
Display constraints  nonzero constraints (all)
---------------------------------------------------------------------------------------------------------

Objective status     OPTIMAL
Objective value      36500 (min!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[1,1]                  C                2500                   0                 inf                   0
x[1,2]                  C                2500                   0                 inf                   0
x[2,2]                  C                1500                   0                 inf                   0
x[2,3]                  C                2000                   0                 inf                   0
x[2,4]                  C                2500                   0                 inf                   0
x[3,1]                  C                2500                   0                 inf                   0
---------------------------------------------------------------------------------------------------------

Constraints
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
supplies[1]             E                5000                5000                5000                   3
supplies[2]             E                6000                6000                6000                   6
supplies[3]             E                2500                2500                2500                   2
demands[1]              L                5000                -inf                6000                   0
demands[2]              L                4000                -inf                4000                  -1
demands[3]              L                2000                -inf                2000                  -4
demands[4]              L                2500                -inf                2500                  -3
---------------------------------------------------------------------------------------------------------
```
