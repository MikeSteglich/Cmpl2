# Generic travelling salesman problem

The asymmetric travelling salesman problem is well known and often described. In the following CMPL model the (x,y) coordinates of the cities are defined by random numbers and the distances are calculated by the Euclidian distance of the (x,y) coordinates and disturbed by smaller random numbers to generated an asymmetric distance matrix. To reproduce the solution, a rand seed is set. The CMPL model `tsp.cmpl` can be formulated as follows:

```cmpl
%display nonZeros

par:
    seed:=srand(100);
    M:=10000;

    nrOfCities:=10;
    cities:=1..nrOfCities;

    {i in cities:
          xp[i]:=rand(100);
          yp[i]:=rand(100);
    }

    {i in cities, j in cities:
        {i==j:
                dist[i,j]:=M; |
        default:
                dist[i,j]:= sqrt( (xp[i]-xp[j])^2 + (yp[i]-yp[j])^2 );
                dist[j,i]:= dist[i,j]+rand(10)-rand(10);
        }
    }
var:
    x[cities,cities]: binary;
    u[cities]: real[1..];

obj:
    sum{i in cities, j in cities: dist[i,j]* x[i,j]} ->min;

con:
    in_edges_ {j in cities:  sum{i in cities: x[i,j]}=1; }
    out_edges_ {i in cities:  sum{j in cities: x[i,j]}=1; }

    {i in 2..nrOfCities, j in 2..nrOfCities, i<>j:
        subTourCon[i,j]: u[i] - u[j] + nrOfCities * x[i,j] <= nrOfCities-1;
    }
```

CMPL command:

```text
cmpl  tsp.cmpl
```

Solution:

```text
---------------------------------------------------------------------------------------------------------
Problem              tsp.cmpl
Nr. of variables     109
Nr. of constraints   92
Objective name       line_1
Solver name          HIGHS
Display variables    nonzero variables (all)
Display constraints  nonzero constraints (all)
---------------------------------------------------------------------------------------------------------

Objective status     INTEGER OPTIMAL
Objective value      321.319 (min!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
u[2]                    C                   9                   1                 inf                   -
u[3]                    C                   3                   1                 inf                   -
u[4]                    C                   1                   1                 inf                   -
u[5]                    C                   6                   1                 inf                   -
u[6]                    C                   4                   1                 inf                   -
u[7]                    C                   8                   1                 inf                   -
u[8]                    C                   7                   1                 inf                   -
u[9]                    C                   5                   1                 inf                   -
u[10]                   C                   2                   1                 inf                   -
x[1,4]                  B                   1                   0                   1                   -
x[2,1]                  B                   1                   0                   1                   -
x[3,6]                  B                   1                   0                   1                   -
x[4,10]                 B                   1                   0                   1                   -
x[5,8]                  B                   1                   0                   1                   -
x[6,9]                  B                   1                   0                   1                   -
x[7,2]                  B                   1                   0                   1                   -
x[8,7]                  B                   1                   0                   1                   -
x[9,5]                  B                   1                   0                   1                   -
x[10,3]                 B                   1                   0                   1                   -
---------------------------------------------------------------------------------------------------------

Constraints
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
in_edges_[1]            E                   1                   1                   1                   -
in_edges_[2]            E                   1                   1                   1                   -
in_edges_[3]            E                   1                   1                   1                   -
in_edges_[4]            E                   1                   1                   1                   -
in_edges_[5]            E                   1                   1                   1                   -
in_edges_[6]            E                   1                   1                   1                   -
in_edges_[7]            E                   1                   1                   1                   -
in_edges_[8]            E                   1                   1                   1                   -
in_edges_[9]            E                   1                   1                   1                   -
in_edges_[10]           E                   1                   1                   1                   -
out_edges_[1]           E                   1                   1                   1                   -
out_edges_[2]           E                   1                   1                   1                   -
out_edges_[3]           E                   1                   1                   1                   -
out_edges_[4]           E                   1                   1                   1                   -
out_edges_[5]           E                   1                   1                   1                   -
out_edges_[6]           E                   1                   1                   1                   -
out_edges_[7]           E                   1                   1                   1                   -
out_edges_[8]           E                   1                   1                   1                   -
out_edges_[9]           E                   1                   1                   1                   -
out_edges_[10]          E                   1                   1                   1                   -
subTourCon[2,3]         L                   6                -inf                   9                   -
subTourCon[2,4]         L                   8                -inf                   9                   -
subTourCon[2,5]         L                   3                -inf                   9                   -
subTourCon[2,6]         L                   5                -inf                   9                   -
subTourCon[2,7]         L                   1                -inf                   9                   -
subTourCon[2,8]         L                   2                -inf                   9                   -
subTourCon[2,9]         L                   4                -inf                   9                   -
subTourCon[2,10]        L                   7                -inf                   9                   -
subTourCon[3,2]         L                  -6                -inf                   9                   -
subTourCon[3,4]         L                   2                -inf                   9                   -
subTourCon[3,5]         L                  -3                -inf                   9                   -
subTourCon[3,6]         L                   9                -inf                   9                   -
subTourCon[3,7]         L                  -5                -inf                   9                   -
subTourCon[3,8]         L                  -4                -inf                   9                   -
subTourCon[3,9]         L                  -2                -inf                   9                   -
subTourCon[3,10]        L                   1                -inf                   9                   -
subTourCon[4,2]         L                  -8                -inf                   9                   -
subTourCon[4,3]         L                  -2                -inf                   9                   -
subTourCon[4,5]         L                  -5                -inf                   9                   -
subTourCon[4,6]         L                  -3                -inf                   9                   -
subTourCon[4,7]         L                  -7                -inf                   9                   -
subTourCon[4,8]         L                  -6                -inf                   9                   -
subTourCon[4,9]         L                  -4                -inf                   9                   -
subTourCon[4,10]        L                   9                -inf                   9                   -
subTourCon[5,2]         L                  -3                -inf                   9                   -
subTourCon[5,3]         L                   3                -inf                   9                   -
subTourCon[5,4]         L                   5                -inf                   9                   -
subTourCon[5,6]         L                   2                -inf                   9                   -
subTourCon[5,7]         L                  -2                -inf                   9                   -
subTourCon[5,8]         L                   9                -inf                   9                   -
subTourCon[5,9]         L                   1                -inf                   9                   -
subTourCon[5,10]        L                   4                -inf                   9                   -
subTourCon[6,2]         L                  -5                -inf                   9                   -
subTourCon[6,3]         L                   1                -inf                   9                   -
subTourCon[6,4]         L                   3                -inf                   9                   -
subTourCon[6,5]         L                  -2                -inf                   9                   -
subTourCon[6,7]         L                  -4                -inf                   9                   -
subTourCon[6,8]         L                  -3                -inf                   9                   -
subTourCon[6,9]         L                   9                -inf                   9                   -
subTourCon[6,10]        L                   2                -inf                   9                   -
subTourCon[7,2]         L                   9                -inf                   9                   -
subTourCon[7,3]         L                   5                -inf                   9                   -
subTourCon[7,4]         L                   7                -inf                   9                   -
subTourCon[7,5]         L                   2                -inf                   9                   -
subTourCon[7,6]         L                   4                -inf                   9                   -
subTourCon[7,8]         L                   1                -inf                   9                   -
subTourCon[7,9]         L                   3                -inf                   9                   -
subTourCon[7,10]        L                   6                -inf                   9                   -
subTourCon[8,2]         L                  -2                -inf                   9                   -
subTourCon[8,3]         L                   4                -inf                   9                   -
subTourCon[8,4]         L                   6                -inf                   9                   -
subTourCon[8,5]         L                   1                -inf                   9                   -
subTourCon[8,6]         L                   3                -inf                   9                   -
subTourCon[8,7]         L                   9                -inf                   9                   -
subTourCon[8,9]         L                   2                -inf                   9                   -
subTourCon[8,10]        L                   5                -inf                   9                   -
subTourCon[9,2]         L                  -4                -inf                   9                   -
subTourCon[9,3]         L                   2                -inf                   9                   -
subTourCon[9,4]         L                   4                -inf                   9                   -
subTourCon[9,5]         L                   9                -inf                   9                   -
subTourCon[9,6]         L                   1                -inf                   9                   -
subTourCon[9,7]         L                  -3                -inf                   9                   -
subTourCon[9,8]         L                  -2                -inf                   9                   -
subTourCon[9,10]        L                   3                -inf                   9                   -
subTourCon[10,2]        L                  -7                -inf                   9                   -
subTourCon[10,3]        L                   9                -inf                   9                   -
subTourCon[10,4]        L                   1                -inf                   9                   -
subTourCon[10,5]        L                  -4                -inf                   9                   -
subTourCon[10,6]        L                  -2                -inf                   9                   -
subTourCon[10,7]        L                  -6                -inf                   9                   -
subTourCon[10,8]        L                  -5                -inf                   9                   -
subTourCon[10,9]        L                  -3                -inf                   9                   -
---------------------------------------------------------------------------------------------------------
```

By analysing the position variables u and knowing that the start city is node 1, the following optimal tour is found:

1->4->10->3->6->9->5->8->7->2->1
