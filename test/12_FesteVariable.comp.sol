---------------------------------------------------------------------------------------------------------
Problem              12_FesteVariable.cmpl
Nr. of variables     3
Nr. of constraints   4
Objective name       cost
Solver name          HIGHS
Display variables    (all)
Display constraints  (all)
---------------------------------------------------------------------------------------------------------

Objective status     INTEGER OPTIMAL
Objective value      6 (min!)

Variables 
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x                       C                 1.3                 1.3                 1.3                   -
y                       C                 1.5                   0                  10                   -
k                       I                   1                   1                   5                   -
---------------------------------------------------------------------------------------------------------

Constraints 
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
c                       G                 2.5                 2.5                 inf                   -
d                       G                   1                   1                 inf                   -
e                       L                 0.5                -inf                 0.5                   -
---------------------------------------------------------------------------------------------------------
