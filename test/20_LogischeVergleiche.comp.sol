---------------------------------------------------------------------------------------------------------
Problem              20_LogischeVergleiche.cmpl
Nr. of variables     25
Nr. of constraints   39
Objective name       o
Solver name          HIGHS
Display variables    (all)
Display constraints  (all)
---------------------------------------------------------------------------------------------------------

Objective status     INTEGER OPTIMAL
Objective value      29 (max!)

Variables 
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
u                       C                  15                   0                 100                   -
_c1                     C                  30                  12                  30                   -
x                       I                   6                   0                  10                   -
y                       I                   4                   0                  10                   -
c                       B                   1                   0                   1                   -
---------------------------------------------------------------------------------------------------------

Constraints 
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
r2                      L                  10                -inf                  10                   -
r5                      G                  15                   0                 inf                   -
r6                      L                  -2                -inf                   5                   -
r7                      L                   2                -inf                   8                   -
r1_o[1]                 G                   2                   1                 inf                   -
r1_o[2]                 L                  -4                -inf                   0                   -
r3_o[1,1]               L                  15                -inf                  20                   -
r3_o[2,2]               L               -79.5                -inf                 5.5                   -
r4_o[1]                 L                   6                -inf                   6                   -
r4_o[2]                 G                  14                   8                 inf                   -
line_34                 L                   6                -inf                   8                   -
line_35                 G                  16                  10                 inf                   -
line_37                 L                  -6                -inf                   0                   -
line_38                 G                   6                   2                 inf                   -
line_42                 L                  15                -inf                  15                   -
line_44                 G                   2                   1                 inf                   -
line_47                 L                  -9                -inf                  -1                   -
---------------------------------------------------------------------------------------------------------
