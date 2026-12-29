# Generic travelling salesman problem

The asymmetric travelling salesman problem is well known and often described. In the following CMPL model the (x,y) coordinates of the cities are defined by random numbers and the distances are calculated by the Euclidean distance of the (x,y) coordinates and disturbed by smaller random numbers to generate an asymmetric distance matrix. A seed is set so that the same numbers are generated in every run. Other operating systems generate other numbers. The CMPL model `tsp.cmpl` can be formulated as follows:

```cmpl file=tsp.cmpl
%display nonZeros
%display ignoreCons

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
        { i==j:
                dist[i,j]:=M;
          |:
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

```text output=tsp.cmpl
---------------------------------------------------------------------------------------------------------
Problem              tsp.cmpl
Nr. of variables     109
Nr. of constraints   92
Objective name       line_1
Solver name          HIGHS
Display variables    nonzero variables (all)
Display constraints  ignore all constraints
---------------------------------------------------------------------------------------------------------

Objective status     INTEGER OPTIMAL
Objective value      315.111 (min!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
u[2]                    C                   3                   1                 inf                   -
u[3]                    C                   9                   1                 inf                   -
u[4]                    C                   2                   1                 inf                   -
u[5]                    C                   4                   1                 inf                   -
u[6]                    C                   7                   1                 inf                   -
u[7]                    C                   5                   1                 inf                   -
u[8]                    C                   8                   1                 inf                   -
u[9]                    C                   6                   1                 inf                   -
u[10]                   C                   1                   1                 inf                   -
x[1,10]                 B                   1                   0                   1                   -
x[2,5]                  B                   1                   0                   1                   -
x[3,1]                  B                   1                   0                   1                   -
x[4,2]                  B                   1                   0                   1                   -
x[5,7]                  B                   1                   0                   1                   -
x[6,8]                  B                   1                   0                   1                   -
x[7,9]                  B                   1                   0                   1                   -
x[8,3]                  B                   1                   0                   1                   -
x[9,6]                  B                   1                   0                   1                   -
x[10,4]                 B                   1                   0                   1                   -
---------------------------------------------------------------------------------------------------------
```

By analysing the position variables u and knowing that the start city is node 1, the following optimal tour is found:

`1 -> 10 -> 4 -> 2 -> 5 -> 7 -> 9 -> 6 -> 8 -> 3 -> 1`
