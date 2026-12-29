# Quadratic and nonlinear models

The objective function and the constraints of a CMPL model can contain products, powers, quotients and mathematical functions of decision variables. They are written in the same way as with parameters. CMPL recognises the kind of the model and selects a suitable solver.

| Kind of model | Contains, for example | Solver without `-solver` |
|---|---|---|
| linear | `3*x + 2*y` | HiGHS |
| quadratic | `x*y`, `x^2` | SCIP |
| general nonlinear | `x^0.5`, `x/y`, `exp(x)`, `x*y*z` | SCIP |

All kinds of models can contain integer and binary variables.

## Products of decision variables

Products of two decision variables make a model quadratic.

```cmpl
var: x: real[0..100]; b: bin;
con: x*b <= 10;
```

Product with a binary variable

```cmpl
var: a, b: int[0..5];
con: (a + b)^2 <= 100;
```

Products of integer variables

```cmpl
prod := &{:
  p ::= 1;
  { i of $arg: p *= $arg[i]; }
  return p;
};
var: a[1..5]: int[0..3];
con: prod(a) <= 100;
```

Definition of a function that multiplies all elements of its argument array with each other. This function can be applied to use the product of the variables of an array in a constraint.

SCIP, Gurobi and CPLEX solve quadratic models directly. HiGHS, CBC and GLPK can only be used if CMPL linearises the products. This is done when one of these solvers is selected, for instance with `-solver highs`, or when `-var-prod-linear` is specified:

| Option | Products that are linearised |
|---|---|
| `-var-prod-linear 0` | none |
| `-var-prod-linear 1` | products with a binary variable |
| `-var-prod-linear 2` | also products with an integer variable |
| `-var-prod-linear 3` | also products of two real variables, but only as an approximation. CMPL shows a warning. |

The variables in such products should have finite and tight bounds. Without a bound, CMPL uses a very large number instead, which can make the results inaccurate.

### Example: portfolio selection

A budget is to be allocated to four assets. The portfolio has to reach a minimum return with the lowest possible variance (Markowitz model). Let $x_i$ be the share of asset $i$, $\mu_i$ its expected return and $\sigma_{ij}$ the covariances of the returns:

$$
\begin{aligned}
& \sum_{i} \sum_{j} \sigma_{ij} \cdot x_i \cdot x_j && \rightarrow \min! \\
& \text{s.t.} \\
& \sum_{i} x_i && = 1 \\
& \sum_{i} \mu_i \cdot x_i && \geq 6 \\
& 0 \leq x_i && \leq 0.5
\end{aligned}
$$

```cmpl file=portfolio.cmpl objective=66.5324
par:
    assets := set("bonds", "shares", "real estate", "commodities");
    mu[assets] := (3, 9, 6, 7);               # expected returns in %
    cov[assets,assets] := (( 10,   5,   4,   0),
                           (  5, 400, 100,  60),
                           (  4, 100, 150,  20),
                           (  0,  60,  20, 300));   # covariances

var:
    x[assets]: real[0..0.5];                  # shares of the budget

obj:
    variance: sum{ @i in assets, @j in assets: cov[i,j] * x[i] * x[j] } -> min;

con:
    budget: sum{ @i in assets: x[i] } = 1;
    minReturn: sum{ @i in assets: mu[i] * x[i] } >= 6;
```

## General nonlinear models

The following elements can be used with decision variables:

- powers `x^y` with any combination of numbers and variables. If both the base and the exponent contain variables, the base has to be positive.
- quotients `x/y`
- the functions `sqrt`, `exp`, `ln`, `lg`, `ld`, `abs`, `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `sinh`, `cosh` and `tanh`

`round`, `ceil`, `floor`, `max` and `min` can only be used with parameters.

Two solvers can solve general nonlinear models:

- **SCIP** is part of the CMPL package and is selected automatically. It searches for the global optimum, also for nonconvex models. `asin`, `acos` and `atan` are not available with SCIP, CMPL then shows an error message.
- **Gurobi** can be used from version 14 with `-solver gurobi`. It supports all of the functions listed above. Gurobi stops when the gap to the proven optimum is at most 0.01 %. The header line `%opt gurobi MIPGap=0` makes it continue. With `%opt gurobi OptimalityTarget=1` Gurobi only searches for a local optimum, which is not possible for models with integer variables or `abs`.

### Example: minimum cost combination

A minimum output of 100 units is to be produced with three factors at minimum cost. The production function is of the Cobb-Douglas type.

$$
\begin{aligned}
& 25 \cdot r_1 + 40 \cdot r_2 + 10 \cdot r_3 && \rightarrow \min! \\
& \text{s.t.} \\
& 2 \cdot r_1^{0.3} \cdot r_2^{0.2} \cdot r_3^{0.4} && \geq 100 \\
& r_1, r_2, r_3 && \geq 0
\end{aligned}
$$

```cmpl file=min-cost-combination.cmpl objective=4120.09
par:
    factors := set("labour", "machines", "material");
    q[factors]     := (25, 40, 10);        # factor prices
    alpha[factors] := (0.3, 0.2, 0.4);     # production elasticities

var:
    r[factors]: real[0..10000];

obj:
    costs: sum{ @f in factors: q[f] * r[f] } -> min;

con:
    output: 2 * r["labour"]^alpha["labour"]
              * r["machines"]^alpha["machines"]
              * r["material"]^alpha["material"] >= 100;
```

### Example: location of a warehouse

A warehouse is to be located in the plane so that the sum of the transport quantities multiplied by the distances to five customers is minimal. The distance to a nature reserve around the point (50, 45) has to be at least 15 km. This constraint makes the feasible region nonconvex.

$$
\begin{aligned}
& \sum_{i=1}^{5} m_i \cdot \sqrt{(u - a_i)^2 + (v - b_i)^2} && \rightarrow \min! \\
& \text{s.t.} \\
& (u - 50)^2 + (v - 45)^2 && \geq 15^2 \\
& 0 \leq u, v && \leq 100
\end{aligned}
$$

```cmpl file=warehouse-location.cmpl objective=5136.38
par:
    customers := 1..5;
    a[customers] := (10, 40, 70, 80, 20);     # x-coordinates
    b[customers] := (20, 80, 60, 10, 50);     # y-coordinates
    m[customers] := (30, 20, 25, 40, 15);     # transport quantities

var:
    u, v: real[0..100];                       # coordinates of the warehouse

obj:
    transport: sum{ @i in customers:
                    m[i] * sqrt((u - a[i])^2 + (v - b[i])^2) } -> min;

con:
    reserve: (u - 50)^2 + (v - 45)^2 >= 15^2;
```

Further models can be found in the folder `examples/nlp` of the CMPL repository. Their comments are in German. They include lot sizing, pricing, pooling, transport with economies of scale, redundancy planning with integer exponents and a p-median problem with great-circle distances.

## Hints for modelling

- **Set bounds.** Finite lower and upper bounds of the variables help the solver. For divisions, `ln` and similar functions they have to exclude invalid values, for example `real[1..5000]` instead of `real[0..]`.
- **Scale the data.** SCIP calculates with a tolerance of about 0.000001. Results with very small values become inaccurate. In the portfolio example, returns in per cent (3, 9, ...) are therefore better than fractions (0.03, 0.09, ...).
- **Accept a small gap.** The proof of optimality can take much longer than finding the best solution. With `%opt scip limits/gap=0.00001` SCIP stops as soon as the solution is proven to be within 0.001 % of the optimum. The equals sign is required. The status is then `gap limit reached` instead of `optimal solution found`.
- **Marginals.** With SCIP, CMPL does not show shadow prices or reduced costs. The column `Marginal` of the report contains zeros.
