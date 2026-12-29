# Production mix

This model finds the production quantities that maximise the profit contribution subject to the available machine hours. The first version is a plain integer problem. The second adds thresholds and set-up costs, the third moves them into functions that can be reused in other models.

## Basic model

Three products are to be produced with two machines.

| | | P1 | P2 | P3 | available [h] |
|---|---|---:|---:|---:|---:|
| upper bound | [units] | 250 | 240 | 250 | |
| selling price | [€/unit] | 500 | 600 | 450 | |
| direct costs | [€/unit] | 425 | 520 | 400 | |
| profit contribution | [€/unit] | 75 | 80 | 50 | |
| machine 1 | [h/unit] | 8 | 15 | 12 | 1,000 |
| machine 2 | [h/unit] | 15 | 10 | 8 | 1,000 |

The mathematical model:

$$
\begin{aligned}
& 75\,x_1 + 80\,x_2 + 50\,x_3 && \rightarrow \max! \\
& \text{s.t.} \\
& 8\,x_1 + 15\,x_2 + 12\,x_3 && \le 1000 \\
& 15\,x_1 + 10\,x_2 + 8\,x_3 && \le 1000 \\
& x_1 && \in \{0, 1, \ldots, 250\} \\
& x_2 && \in \{0, 1, \ldots, 240\} \\
& x_3 && \in \{0, 1, \ldots, 250\}
\end{aligned}
$$

The CMPL model follows this formulation:

```cmpl file=production-mix.cmpl objective=6395
par:
    # prices and costs per unit of the three products
    price := (500, 600, 450);
    costs := (425, 520, 400);

    # upper bounds of the products
    xMax := (250, 240, 250);

    # profit contribution per unit
    c := price - costs;

    # machine hours required per unit
    a := ((8, 15, 12), (15, 10, 8));

    # available machine hours
    b := (1000, 1000);

var:
    x[defset(price)]: integer;

obj:
    profit: c^T * x -> max;

con:
    res: a * x <= b;
    x <= xMax;
```

### Model and data in separate files

The data can be kept in a CmplData file, so that the same model can be used for other products and machines.

```cdat file=production-mix-data.cdat
products set < 1..3 >
machines set < 1..2 >

price[products] < 500 600 450 >
costs[products] < 425 520 400 >

# machine hours required per unit
a[machines,products] < 8  15  12
                       15 10  8 >

# available machine hours
b[machines] < 1000 1000 >

# upper and lower bounds of the products
xMax[products] < 250 240 250 >
xMin[products] < 45 45 45 >

# set-up costs
FC[products] < 500 400 500 >
```

`xMin` and `FC` are not needed yet. The `%data` line of the model therefore names only the sets and parameters to be read:

```cmpl file=production-mix-data.cmpl objective=6395
%data : products set, machines set, price[products], costs[products], a[machines,products], b[machines], xMax[products]

par:
    c := price - costs;

var:
    x[products]: integer;

obj:
    profit: c^T * x -> max;

con:
    res: a * x <= b;
    x <= xMax;
```

Solve it with

```
cmpl production-mix-data.cmpl
```

The optimal mix is 33 units of P1 and 49 units of P2, with a profit contribution of 6,395 €:

```
Objective status     INTEGER OPTIMAL
Objective value      6395 (max!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[1]                    I                  33                   0                 250                   -
x[2]                    I                  49                   0                 240                   -
x[3]                    I                   0                   0                 250                   -
```

## Thresholds and set-up costs

Now set-up costs are incurred for every product that is produced. In addition, a product is either not produced at all or with at least 45 units. Such a variable is called semi-continuous, or semi-integer if it is an integer.

| | | P1 | P2 | P3 |
|---|---|---:|---:|---:|
| minimum if produced | [units] | 45 | 45 | 45 |
| set-up costs | [€] | 500 | 400 | 500 |

A binary variable $y_j$ is 1 if product $j$ is produced:

$$
\begin{aligned}
& 75\,x_1 + 80\,x_2 + 50\,x_3 - 500\,y_1 - 400\,y_2 - 500\,y_3 && \rightarrow \max! \\
& \text{s.t.} \\
& 8\,x_1 + 15\,x_2 + 12\,x_3 && \le 1000 \\
& 15\,x_1 + 10\,x_2 + 8\,x_3 && \le 1000 \\
& x_1 && \ge 45\,y_1, \quad x_1 \le 250\,y_1 \\
& x_2 && \ge 45\,y_2, \quad x_2 \le 240\,y_2 \\
& x_3 && \ge 45\,y_3, \quad x_3 \le 250\,y_3 \\
& x_j && \in \{0, 1, 2, \ldots\}, \quad y_j \in \{0, 1\} \qquad (j = 1, 2, 3)
\end{aligned}
$$

`%data` without a list of elements reads everything from the CmplData file:

```cmpl file=production-mix-fc.cmpl objective=4880
%data production-mix-data.cdat

par:
    c := price - costs;

var:
    { j in products: x[j]: integer[0..xMax[j]]; }
    y[products]: binary;

obj:
    profit: c^T * x - FC^T * y -> max;

con:
    res: a * x <= b;
    bounds { j in products: xMin[j] * y[j] <= x[j] <= xMax[j] * y[j]; }
```

Only P2 is produced now, with 66 units and a profit of 4,880 €.

## Functions for thresholds and set-up costs

Both formulations are useful in many models. As functions in a file of their own they can be included wherever they are needed:

```cmpl file=production-mix-lib.cmpl
# set-up costs f for variable v, m is an upper bound of v
fixcosts := &{ @v = $arg[1], @f = $arg[2], @m = $arg[3]:
    { f == 0: return 0; }

    local var b := binary;
    b.$destNameTuple ::= ["__b", v.$destTuple];

    local con res := v <= m * b;
    res.$destNameTuple ::= ["__b_ub", v.$destTuple];

    return f * b;
};

# variable of type tp that is 0 or between lb and ub
semicont := &{ @tp = $arg[1], @lb = $arg[2], @ub = $arg[3], @idx = $arg[4]:
    local var v := tp[0..ub];
    local var y := binary;
    y.$destNameTuple ::= ["__y", idx];

    local con res1 := y * lb <= v;
    local con res2 := v <= y * ub;
    res1.$destNameTuple ::= ["__y_lb", idx];
    res2.$destNameTuple ::= ["__y_ub", idx];

    return v;
};
```

- `&{ … }` is a code block that is not executed but assigned to a symbol as a function. `$arg` contains the arguments of the call.
- `local` limits the symbols to the function. The variables and constraints themselves become part of the whole model.
- `$destNameTuple` sets name and index of a variable or constraint in the generated model. Names that start with two underscores are hidden in the solution report. `%display generatedElements` shows them.

The model calls the functions like built-in ones:

```cmpl file=production-mix-fc-func.cmpl objective=4880
%data production-mix-data.cdat
%include production-mix-lib.cmpl

par:
    c := price - costs;

var:
    { j in products: x[j]: semicont(integer, xMin[j], xMax[j], j); }

obj:
    profit: sum{ j in products: c[j] * x[j] - fixcosts(x[j], FC[j], xMax[j]) } -> max;

con:
    res: a * x <= b;
```

The solution is the same as before: 66 units of P2 and a profit of 4,880 €.
