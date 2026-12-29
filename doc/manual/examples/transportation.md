# The standard transport problem

A transport problem is a special kind of linear programming problem which seeks to minimize the total shipping costs of transporting goods from several supply locations (origins or sources) to several demand locations (destinations).

The following example is taken from (Anderson et.al. 2011, p. 261ff). This problem involves the transportation of a product from three plants to four distribution centres. Foster Generators operates plants in Cleveland, Ohio; Bedford, Indiana; and York, Pennsylvania. The supplies are defined by the production capacities over the next three-month planning period for one particular type of generator.

The company distributes its generators through four regional distribution centres located in Boston, Chicago, St. Louis, and Lexington. It is to decide how much of its products should be shipped from each plant to each distribution centre. The objective is to minimize the transportation costs.

The problem can be formulated in the form of the general linear programme below

$$
\begin{matrix} {{\sum\limits_{i = 1}^{m}{\sum\limits_{j = 1}^{n}c_{\mathit{ij}}}} \cdot x_{\mathit{ij}}} & {\rightarrow\text{min!}} \\ {s.t.} & \\ {{\sum\limits_{j = 1}^{n}x_{\mathit{ij}}} = s_{i}} & {;{i = 1}{(1)}m} \\ {{\sum\limits_{i = 1}^{m}x_{\mathit{ij}}} = d_{j}} & {;{j = 1}{(1)}n} \\ {x_{\mathit{ij}} \geq 0} & {;{i = 1}{(1)}m,{j = 1}{(1)}n} \end{matrix}
$$

$$
\begin{matrix} x_{\mathit{ij}} & {{- \text{number of units shipped from plant}}i\text{to center}j} \\ c_{\mathit{ij}} & {{- \text{cost per unit of shipping from plant}}i\text{to center}j} \\ s_{i} & {{- \text{supply in units at plant}}i} \\ d_{j} & {{- \text{demand in units at desitination}}j} \end{matrix}
$$

The CMPL model `transportation.cmpl` can be formulated or by using an additional cmplData file `transportation.cdat` as follows:

```text
%plants set < 1..3 >
%centres set < 1..4 >

%s[plants] <  5000 6000 2500 >
%d[centres] < 6000 4000 2000 1500 >

%c[plants, centres]  <    3 2 7 6
                                        7 5 2 3
                                        2 5 4 5 >
```

```cmpl
%data transportation.cdat
%display nonZeros

var:
    x[plants,centers]: integer;

obj:
    costs: sum{i in plants, j in centers : c[i,j] * x[i,j] } ->min;

con:
    supplies {i in plants  : sum{j in centers: x[i,j]} = s[i]; }
    demands  {j in centers : sum{i in plants : x[i,j]} =  d[j]; }
```

CMPL command:

```text
cmpl  transportation.cmpl
```

Solution:

```text
---------------------------------------------------------------------------------------------------------
Problem              transportation.cmpl
Nr. of variables     12
Nr. of constraints   7
Objective name       costs
Solver name          HIGHS
Display variables    nonzero variables (all)
Display constraints  nonzero constraints (all)
---------------------------------------------------------------------------------------------------------

Objective status     INTEGER OPTIMAL
Objective value      39500 (min!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[1,1]                  I                3500                   0                 inf                   -
x[1,2]                  I                1500                   0                 inf                   -
x[2,2]                  I                2500                   0                 inf                   -
x[2,3]                  I                2000                   0                 inf                   -
x[2,4]                  I                1500                   0                 inf                   -
x[3,1]                  I                2500                   0                 inf                   -
---------------------------------------------------------------------------------------------------------

Constraints
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
supplies[1]             E                5000                5000                5000                   -
supplies[2]             E                6000                6000                6000                   -
supplies[3]             E                2500                2500                2500                   -
demands[1]              E                6000                6000                6000                   -
demands[2]              E                4000                4000                4000                   -
demands[3]              E                2000                2000                2000                   -
demands[4]              E                1500                1500                1500                   -
---------------------------------------------------------------------------------------------------------
```
