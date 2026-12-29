# The diet problem

The goal of the diet problem is to find the cheapest combination of foods that will satisfy all the daily nutritional requirements of a person for a week.

The following data is given (example cf. `Fourer`/Gay/Kernigham 2003, p. 27ff.) :

| food | cost per package | provision of daily vitamin requirements in percentages  |  |  |  |
|---|---|---|---|---|---|
|  |  | A | B1 | B2 | C |
| BEEF | 3.19 | 60 | 20 | 10 | 15 |
| CHK | 2.59 | 8 | 2 | 20 | 520 |
| FISH | 2.29 | 8 | 10 | 15 | 10 |
| HAM | 2.89 | 40 | 40 | 35 | 10 |
| MCH | 1.89 | 15 | 35 | 15 | 15 |
| MTL | 1.99 | 70 | 30 | 15 | 15 |
| SPG | 1.99 | 25 | 50 | 25 | 15 |
| TUR | 2.49 | 60 | 20 | 15 | 10 |

The decision is to be made for one week. Therefore the combination of foods has to provide at least 700% of daily vitamin requirements. To promote variety, the weekly food plan must contain between 2 and 10 packages of each food.

The mathematical model can be formulated as follows:

$$
\begin{matrix} {{{3.19 \cdot x_{\mathit{BEEF}}} + {2.59 \cdot x_{\mathit{CHK}}} + {2.29 \cdot x_{\mathit{FISH}}} + {2.89 \cdot x_{\mathit{HAM}}} + {1.89 \cdot x_{\mathit{MCH}}} + {1.99 \cdot x_{\mathit{MTL}}} + 1.99}{x_{\mathit{SPG}} + {2.49 \cdot x_{\mathit{TUR}}}}\rightarrow\mathit{\min}!} \\ {s.t.} \\ {{{60 \cdot x_{\mathit{BEEF}}} + {8 \cdot x_{\mathit{CHK}}} + {8 \cdot x_{\mathit{FISH}}} + {40 \cdot x_{\mathit{HAM}}} + {15 \cdot x_{\mathit{MCH}}} + {70 \cdot x_{\mathit{MTL}}} + 25}{{x_{\mathit{SPG}} + {60 \cdot x_{\mathit{TUR}}}} \leq 700}} \\ {{{20 \cdot x_{\mathit{BEEF}}} + {0 \cdot x_{\mathit{CHK}}} + {10 \cdot x_{\mathit{FISH}}} + {40 \cdot x_{\mathit{HAM}}} + {35 \cdot x_{\mathit{MCH}}} + {30 \cdot x_{\mathit{MTL}}} + 50}{{x_{\mathit{SPG}} + {20 \cdot x_{\mathit{TUR}}}} \leq 700}} \\ {{{10 \cdot x_{\mathit{BEEF}}} + {20 \cdot x_{\mathit{CHK}}} + {15 \cdot x_{\mathit{FISH}}} + {35 \cdot x_{\mathit{HAM}}} + {15 \cdot x_{\mathit{MCH}}} + {15 \cdot x_{\mathit{MTL}}} + 25}{{x_{\mathit{SPG}} + {15 \cdot x_{\mathit{TUR}}}} \leq 700}} \\ {{{15 \cdot x_{\mathit{BEEF}}} + {20 \cdot x_{\mathit{CHK}}} + {10 \cdot x_{\mathit{FISH}}} + {10 \cdot x_{\mathit{HAM}}} + {15 \cdot x_{\mathit{MCH}}} + {15 \cdot x_{\mathit{MTL}}} + 15}{{x_{\mathit{SPG}} + {10 \cdot x_{\mathit{TUR}}}} \leq 700}} \\ \qquad \\ {{x_{j} \in {\{{2,3,\ldots,10}\}}}\mspace{72mu};{j \in {\{{\mathit{BEEF},\mathit{CHK},\mathit{DISH},\mathit{HAM},\mathit{MCH},\mathit{MTL},\mathit{SPG},\mathit{TUR}}\}}}} \end{matrix}
$$

The CMPL model `diet.cmpl` can be formulated as follows:

```cmpl
par:
    NUTR := set("A","B1", "B2", "C");
    FOOD := set("BEEF", "CHK", "FISH", "HAM", "MCH", "MTL", "SPG", "TUR");

    #cost per package
    costs[FOOD] := ( 3.19, 2.59, 2.29, 2.89, 1.89, 1.99, 1.99, 2.49 );


    #provision of the daily requirements for vitamins in percentages
    vitamin[NUTR, FOOD] := ( (60, 8, 8, 40, 15, 70, 25, 60) ,
                     (20, 0, 10, 40, 35, 30, 50, 20) ,
                     (10, 20, 15, 35, 15, 15, 25, 15),
                     (15, 20, 10, 10, 15, 15, 15, 10)
                            );

    #weekly vitamin requirements
    vitMin[NUTR]:= (700,700,700,700);
var:
    x[FOOD]: integer[2..10];

obj:
    cost: costs^T * x -> min;

con:
    # minimum vitamin restriction
    vit: vitamin * x >= vitMin;
```

An alternative formulation is based on the cmplData file `diet-data.cdat` that is formulated as follows:

```text
%NUTR set < A B1  B2  C >
%FOOD set < BEEF CHK FISH HAM MCH MTL SPG TUR     >

#cost per package
%costs[FOOD] < 3.19 2.59 2.29 2.89 1.89 1.99 1.99 2.49 >

#provision of the daily requirements for vitamins in percentages
%vitamin[NUTR,FOOD] <     60  8  8  40  15  70  25  60
                                        20  0  10  40  35  30  50  20
                                        10  20  15  35  15  15  25  15
                                        15  20  10  10  15  15  15  10 >

#weekly vitamin requirements
%vitMin[NUTR]  < 700 700 700 700 >
```

Assuming that the corresponding CMPL file `diet-data.cmpl` is in the same working directory the model can be formulated as follows:

```cmpl
%data diet-data.cdat: FOOD set, NUTR set, costs[FOOD], vitamin[NUTR,FOOD], vitMin[NUTR]

var:
    x[FOOD]: integer[2..10];

obj:
    cost: costs^T * x -> min;

con:
    # minimum vitamin restriction
    vit: vitamin * x >= vitMin;
```

Solving this CMPL model through using the command:

```text
cmpl diet-data.cmpl
```

leads to the same solution as for the first formulation:

```text
---------------------------------------------------------------------------------------------------------
Problem              diet-data.cmpl
Nr. of variables     8
Nr. of constraints   4
Objective name       cost
Solver name          HIGHS
Display variables    (all)
Display constraints  (all)
---------------------------------------------------------------------------------------------------------

Objective status     INTEGER OPTIMAL
Objective value      101.14 (min!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[BEEF]                 I                   2                   2                  10                   -
x[CHK]                  I                   8                   2                  10                   -
x[FISH]                 I                   2                   2                  10                   -
x[HAM]                  I                   2                   2                  10                   -
x[MCH]                  I                  10                   2                  10                   -
x[MTL]                  I                  10                   2                  10                   -
x[SPG]                  I                  10                   2                  10                   -
x[TUR]                  I                   2                   2                  10                   -
---------------------------------------------------------------------------------------------------------

Constraints
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
vit[A]                  G                1500                 700                 inf                   -
vit[B1]                 G                1330                 700                 inf                   -
vit[B2]                 G                 860                 700                 inf                   -
vit[C]                  G                 700                 700                 inf                   -
---------------------------------------------------------------------------------------------------------
```
