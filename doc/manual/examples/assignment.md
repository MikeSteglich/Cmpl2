# Assignment problem

The following simple assignment problem is to be solved. A dispatcher has to plan the express transports of a homogeneous good starting from the three stations (S1-S3) to the four customers (D1-D4) for the next day in order to minimise the total transportation times.

| Transportation times [h] | D1 | D2 | D3 | D4 |
|---|---:|---:|---:|---:|
| S1 | 12 | 25 | 2 | - |
| S2 | 20 | - | 12 | - |
| S3 | 30 | 6 | 10 | 5 |

Which station should supply which customer in order to minimise the transportation time?

There are two problems. An assignment problem usually contains two groups of strong SOS1 constraints. A station must serve exactly one customer, and a customer should be served by exactly one station. Since there are more customers than stations, only three of the customers can be served. Therefore, a strong SOS1 must be formulated for each station and a weak SOS1 for each of the customers. This means that a customer can be served by a maximum of one station. The second problem is that three of the possible assignments are not allowed and are therefore marked with a hyphen in the matrix. This can be done by formulating a set of allowed combinations via a 2-tuple set or by a Big M approach, i.e. very high assignment costs for the forbidden combinations.

The sets and parameters are specified in `assignment.cdat`, where the assignment costs for the forbidden combinations are equal to 1000.

```cdat file=assignment.cdat
N1 set < S1 S2 S3 >
N2 set < D1 D2 D3 D4 >
c[N1,N2] <
    12   25    2 1000
    20 1000   12 1000
    30    6   10    5 >
```

The CMPL model `assignment.cmpl` can be formulated as follows:

```cmpl file=assignment.cmpl objective=27
%data : N1 set, N2 set, c[N1,N2]
%display nonZeros

var:
    x[N1,N2]: real[0..1];

obj:
    sum{ i in N1, j in N2: c[i,j]*x[i,j] } -> min ;

con:
    sos_N1_ { i in N1: sum{ j in N2: x[i,j] } = 1; }
    sos_N2_ { j in N2: sum{ i in N1: x[i,j] } <= 1; }
```

The CmplData file was read in with `%data` in the first line. Since the Big M values are used for the assignment costs for the forbidden combinations, the variables are defined over all combinations from the set of stations N1 and the set of customers N2. The obj section defines that the total assignment costs must be minimised over all combinations N1xN2. The set of constraints named `sos_N1_` defines the strong SOS1 for the stations, while the constraints `sos_N2_` define the weak SOS1 for the customers.

After running this problem, the following solution can be found.

```text output=assignment.cmpl
---------------------------------------------------------------------------------------------------------
Problem              assignment.cmpl
Nr. of variables     12
Nr. of constraints   7
Objective name       line_1
Solver name          HIGHS
Display variables    nonzero variables (all)
Display constraints  nonzero constraints (all)
---------------------------------------------------------------------------------------------------------

Objective status     OPTIMAL
Objective value      27 (min!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[S1,D3]                C                   1                   0                   1                   0
x[S2,D1]                C                   1                   0                   1                   0
x[S3,D4]                C                   1                   0                   1                   0
---------------------------------------------------------------------------------------------------------

Constraints
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
sos_N1_[S1]             E                   1                   1                   1                  10
sos_N1_[S2]             E                   1                   1                   1                  20
sos_N1_[S3]             E                   1                   1                   1                   5
sos_N2_[D1]             L                   1                -inf                   1                   0
sos_N2_[D3]             L                   1                -inf                   1                  -8
sos_N2_[D4]             L                   1                -inf                   1                   0
---------------------------------------------------------------------------------------------------------
```

Station S1 serves Customer D3, S2 takes over D1 and customer D4 is served by station S3. All constraints are satisfied.

Since CPLEX, Gurobi and SCIP are able to use SOS1 and SOS2 directly, CMPL automatically passes them to these solvers.

The CMPL model `assignment1.cmpl` is similar to the model above, but uses CMPL's predefined SOS1 class.

```cmpl file=assignment1.cmpl objective=27
%data assignment.cdat : N1 set, N2 set, c[N1,N2]
%display nonZeros

%solver scip

var:
    x[N1,N2]: real[0..1];

obj:
    sum{ i in N1, j in N2: c[i,j]*x[i,j] } -> min ;

con:
    sos_N1_ { i in N1: sum{ j in N2: x[i,j] } = 1; }

par:
    { j in N2:
            s[j] := sos.sos1().name("sos_N2_");
            s[j].add( x[,j] );
    }
```

Instead of the previous constraints `sos_N2_`, the function `sos.sos1()` is now used within the last `par` section. For each customer `j` in `N2`, a SOS1 object is created and assigned to the parameter `s[j]`. Then the column for this customer `j` of the matrix of assignment variables x is added to this SOS1 object.

In this example, SCIP is used (`%solver scip`). Since it supports SOS directly, running this problem leads to the same solution as before, but with only 3 constraints instead of 7 in the previous solution.

```text output=assignment1.cmpl
---------------------------------------------------------------------------------------------------------
Problem              assignment1.cmpl
Nr. of variables     12
Nr. of constraints   3
Objective name       line_1
Solver name          SCIP
Display variables    nonzero variables (all)
Display constraints  nonzero constraints (all)
---------------------------------------------------------------------------------------------------------

Objective status     optimal solution found
Objective value      27 (min!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[S1,D3]                C                   1                   0                   1                   -
x[S2,D1]                C                   1                   0                   1                   -
x[S3,D4]                C                   1                   0                   1                   -
---------------------------------------------------------------------------------------------------------

Constraints
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
sos_N1_[S1]             E                   1                   1                   1                   -
sos_N1_[S2]             E                   1                   1                   1                   -
sos_N1_[S3]             E                   1                   1                   1                   -
---------------------------------------------------------------------------------------------------------
```
