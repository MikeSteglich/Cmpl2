---------------------------------------------------------------------------------------------------------
Problem              15_Excel.cmpl
Nr. of variables     12
Nr. of constraints   7
Objective name       costs
Solver name          HIGHS
Display variables    (all)
Display constraints  (all)
---------------------------------------------------------------------------------------------------------

Objective status     OPTIMAL
Objective value      1020 (min!)

Variables 
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[S1,D1]                C                   0                   0                 inf                   2
x[S1,D2]                C                  10                   0                 inf                   0
x[S1,D3]                C                  25                   0                 inf                   0
x[S1,D4]                C                   0                   0                 inf                   7
x[S2,D1]                C                  45                   0                 inf                   0
x[S2,D2]                C                   0                   0                 inf                   3
x[S2,D3]                C                   5                   0                 inf                   0
x[S2,D4]                C                   0                   0                 inf                   2
x[S3,D1]                C                   0                   0                 inf                   5
x[S3,D2]                C                  10                   0                 inf                   0
x[S3,D3]                C                   0                   0                 inf                   3
x[S3,D4]                C                  30                   0                 inf                   0
---------------------------------------------------------------------------------------------------------

Constraints 
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
supply[S1]              L                  35                -inf                  35                  -3
supply[S2]              L                  50                -inf                  50                   0
supply[S3]              L                  40                -inf                  40                   0
demand[D1]              E                  45                  45                  45                   9
demand[D2]              E                  20                  20                  20                   9
demand[D3]              E                  30                  30                  30                  13
demand[D4]              E                  30                  30                  30                   5
---------------------------------------------------------------------------------------------------------
