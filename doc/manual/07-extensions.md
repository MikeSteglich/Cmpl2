# Logical constraints, containers and special ordered sets

## Logical constraints

In a linear optimisation model, a constraint consists of an inequation or an equation. In CMPL, however, it is also possible to specify any logical combination of equations and inequations as a constraint. Such a construct is then suitably transformed using automatically added binary variables.

Relevant operators and functions:

- `&&`: AND operator: Both equations or inequations must be satisfied.
- `and( ... )`: AND function: All equations or inequations that are given as an argument array have to be satisfied.
- `||`: OR operator: At least one of the two linked equations or inequations must be satisfied.
- `or( ... )`: OR function: At least one of the equations or inequations that are given as an argument array has to be satisfied.
- `!`: Negation: The equation or inequation must not be satisfied.
- `( ... )`: Bracketing can be used to form arbitrarily complex logical constructs.
- `<>`, `<`, `>`: These comparison operations are not possible in a linear optimisation model, but CMPL transforms them, see [Strict comparisons](07-extensions.md#strict-comparisons).

In addition to equations and inequations, single binary variables can also be used in logical operations as Boolean values. If `b` is defined as a binary variable, then the use of `b` in place of an equation or inequation in a logical operation is considered to be the equation `b = 1`.

### Strict comparisons

Solvers can only handle `<=`, `>=` and `=`. CMPL therefore replaces `>` and `<` by a minimal distance:

- If both sides can only be integers, then `x > y` means `x >= y + 1`.
- Otherwise `x > y` means `x >= y + 0.0001`. The option `-strict-dist` changes this distance, for instance with the header line `%strict-dist 0.01`.

### Bounds and big M

The transformation needs a number that is at least as large as the difference between both sides of a constraint can become (big M). CMPL calculates it from the bounds of the variables. Therefore:

- **Specify lower and upper bounds** for all variables in logical constraints, as tight as the problem allows.
- If a bound is missing, CMPL shows a warning and uses 1e10. Solvers work with tolerances, and with such a large number they can report a wrong solution as optimal.
- With `-big-M` or `%big-M`, you can specify a number yourself. CMPL uses it if a bound is missing, and does not show the warning.
- With large bounds, the distance for `>` and `<` can be smaller than the tolerance of the solver, which then regards `x = y` as `x > y`. CMPL shows a warning if the distance is not larger than 0.000001 * big M. For real variables and the default distance, this is the case from a big M of 100. Then specify tighter bounds or a larger distance of about 0.00001 * big M, for instance `%strict-dist 0.01` for values up to 1000.

Examples:

```cmpl
var: x, y: real[0..100];
con: x >= y || x = 0;
```

If `x` is not equal to 0, then it must be greater than or equal to `y`.

```cmpl
var: x: real[0..10];
con: or(x = (1, 2.4, 5.6));
```

The variable `x` may only take the values 1, 2.4 or 5.6. To do this, an array of three equations is first formed, which are then linked with a logical OR.

```cmpl
var: x, y: real[0..50]; b: bin;
con: (b && x > y) || (!b && x < y);
```

If the variable `b` has the value 1, then `x` must be greater than `y`. If `b` has the value 0, then `x` must be less than `y`.

## Container values and class-like constructs

CMPL has the special data type `container`. Data objects of this type do not contain values themselves, but subordinate symbols that can contain any values, arrays, or other containers. The subordinate symbols are addressed with a dot.

Examples:

```cmpl
myfunctions := container();

myfunctions.fct1 := &{ ... };
myfunctions.fct2 := &{ ... };

myfunctions.fct1(...);
```

Similar to a namespace: Defines a new container object and assigns it to the symbol `myfunctions`, defines two functions in the container and calls one of them.

```cmpl
container c[1..3];

c[1].a := (1, 2, 3);
c[2].a := (3, 4, 5);
c[3].a := (6, 7, 8);

echo(c[2].a[3]);
```

Similar to a struct in C: Defines three new container objects and assigns them to an array `c`. Defines a child symbol `a` in each of the containers and assigns an array to it. The last line accesses the third element of the array `a` in the second container and outputs the value 5.

CMPL also offers possibilities for the class-like use of container objects, as known from object-oriented programming. The following language elements are available:

- `class.construct( ... )`: Function for creating a class-like container object. A constructor-like function is to be given as an argument to this function, which defines the instance variables and instance functions of the class. If a second argument is given, this is passed on as an argument to the constructor function.
- `$this`: Access to the container that contains the instance of the class. Access to instance variables and instance functions must always take place via it.
- `as_string`: If a class defines an instance function with this name, it is implicitly called when the container is converted to a string. This is particularly useful to be able to simply output a suitable textual representation of the class object with `echo()`.
- `as_var`: If a class defines an instance function with this name, it is implicitly called when the container is converted to decision variables.
- `as_con`: If a class defines an instance function with this name, it is implicitly called when the container is converted to a constraint.
- `as_obj`: If a class defines an instance function with this name, it is implicitly called when the container is converted to an objective function.

In the following, a class for the Fibonacci sequence is given as an example. The sequence calculated so far is stored in the class. If an element is queried that has not yet been calculated, the sequence is extended.

```cmpl
// constructing function for the class
fibcl := &{:
 private par:
   // stored values, initialized with first two elements
    $this._fib[1..2] := 1;
    // count of computed elements
   $this._maxind := 2;
    // name for this object, given as constructor argument
   $this._name := $arg;

    // function to compute values up to given element number
   $this.compute := &{ $arg > $this._maxind:
     { i in ($this._maxind+1) .. $arg:
            $this._fib[i] := $this._fib[i-1] + $this._fib[i-2]; }
     $this._maxind := $arg;
   };

 public par:
    // function to get value for given element number
   $this.get := &{:
      // if element is not stored yet then compute it
     { $arg > $this._maxind: $this.compute($arg); }
      return $this._fib[$arg];
   };

    // function to get info string
   $this.as_string := &{:
      "Fibonacci " + $this._name + " computed up to element " + $this._maxind
    };
};
// construct two objects of the class
fibobj1 := class.construct(fibcl, "Fib1");
fibobj2 := class.construct(fibcl, "Fib2");

// get value of element number 20, outputs 6765
echo(fibobj1.get(20));
// outputs info string for the class object
echo(fibobj1);
// outputs info string for the second class object
echo(fibobj2);
```

## Special ordered sets

Classes for special ordered sets of type 1 (SOS1) and type 2 (SOS2) are predefined in CMPL. The following functions are available for creating the objects for these:

- `sos.sos1()`: Constructs an object for one new SOS1. Returns the container object representing the SOS. Decision variables must be added subsequently to this object by member function `add`.
- `sos.sos1(var1, var2, ...)`: Constructs an object for one new SOS1 over the given decision variables. Returns the container object representing the SOS.
- `sos.sos1(ds, tp)`: Constructs an object for a new SOS1 with new decision variables to be created. An array of decision variables is created with the definition set `ds` and the data type `tp`. Returns the container object that represents the SOS.
- `sos.sos2()`, `sos.sos2(var1, var2, ...)`, `sos.sos2(ds, tp)`: Same construction functions for a new SOS2

The objects have the following member functions:

- `name`: Sets the name that is used in the linearisation of the SOS. The argument is a string. For SOS2 it can also be two strings, the second one being used in the linearisation of the sequence restriction of the SOS2. Returns the container itself.
- `add`: Adds decision variables to the SOS. One or more decision variables can be passed as arguments. Returns the container itself.
- `as_var`: Returns the decision variables from the SOS. This function is not called directly, but is used to be able to use the SOS object itself in variable definitions.
- `ord`: Returns a consecutively assigned number of the SOS object.

Examples:

```cmpl
var:
  x[]: sos.sos1([1..5], real[0..100]);
```

Creates an SOS1 of five new variables.

```cmpl
var:
  y[]: sos.sos2([1..10], real).name("test");
```

Creates an SOS2 of ten new variables with the name `test`.

```cmpl
var:
  a, b, c: int[0..100];
  sos.sos1(a, b, c).name("test2");
```

Defines three variables, creates a new SOS1 over these variables and gives a name to it.

```cmpl
var:
  xm[1..5, 1..10]: real;
par:
  { i in 1..5:
        s[i] := sos.sos1();
        s[i].name("SOS_row_" + i);
        s[i].add(xm[i,]);
  }
```

Defines a matrix of variables. For every row of the matrix an SOS1 with the name `SOS_row_1`, `SOS_row_2`, ... is created, and the variables in this row are added to it.

CMPL handles SOS in two ways. For CPLEX, Gurobi and SCIP they are passed to the solver in the Free-MPS file. For the other solvers, including HiGHS, they are linearised with suitable constraints and additional binary variables. The option `-native-sos` passes them to the solver in any case.

## Other model reformulations

CMPL performs the following simple model transformations by default:

- Constraints without decision variable
  
  This case can occur if the constraint actually contains no variable or the variables are multiplied by parameters equal to zero. In addition, it is possible that logical operations in a constraint show that the satisfaction of the constraint does not depend on the specified decision variables. In these cases, the constraint is trivially always satisfied or can never be satisfied.

  Such a constraint is automatically supplemented by an additional decision variable so that it can be included in the LP problem matrix and appears in the result. If the constraint can never be satisfied, this decision variable is restricted accordingly.

  Alternatively, CMPL can remove such constraints with `-del-const-row`, and report constraints that can never be satisfied with `-false-as-error`.

- Constraints with only one decision variable
  
  A constraint with only one decision variable can be replaced by a bound for this decision variable.
  
  By default, this is only done for unnamed constraints. Named constraints, on the other hand, remain unchanged so that they can be included as a row in the LP problem matrix and appear in the result.
  
  Alternatively, all of these constraints can be replaced by bounds with `-del-bound-row`, or none with `-no-del-unnamed-bound-row`.
- Decision variables not used in any constraint
  
  If a decision variable is defined but not used in any constraint, this decision variable has no meaning for the optimisation and is not given a value.
  
  By default, CMPL removes such decision variables. However, if the decision variable does not appear in any constraint only because such constraints were removed by the previous transformations, an additional constraint is created for the variable instead so that the variable is included as a column in the LP problem matrix and appears in the result.
  
  Alternatively, all decision variables not used in constraints are omitted with `-add-con-uv 0`, or an additional constraint is created for all of them with `-add-con-uv 2`.
