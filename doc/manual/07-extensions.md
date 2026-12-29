# Logical constraints, containers and special ordered sets

## Logical constraints

In a linear optimisation model, a constraint consists of an inequality or an equation. In CMPL, however, it is also possible to specify any logical combination of equations and inequalities as a constraint. Such a construct is then suitably transformed using automatically added binary variables.

Relevant operators and functions:

- `&&`: AND operator: Both equations or inequations must be satisfied.
- `and( ... )`: AND function: All equations or inequations that are given as an argument array have to be satisfied.
- `||`: OR operator: Only one of the two equations or inequations linked must be fulfilled.
- `or( ... )`: OR function: Only one equations or inequations that are given as an argument array have to be satisfied.
- `!`: Negation: the equation or inequality must not be fulfilled.
- `( ... )`: Bracketing can be used to form arbitrarily complex logical constructs.
- `<>`, `<`, `>`: These comparison operations are not possible in a linear optimisation model. But CMPL allows them by automatically considering them as negations. For example, CMPL processes x \< y as !(x >= y).

In addition to equations and inequations, single binary variables can also be used in logical operations as Boolean values. If b is defined as a binary variable, then the use of b in place of an equation or inequation in a logical operation is considered to be the equation b = 1.

Examples:

```cmpl
var: x, y: real;
con: x >= y || x = 0;
```

If x is greater than 0, then it must also be greater than or equal to the value of y.

```cmpl
var: x: real;
con: or(x = (1, 2.4, 5.6));
```

The variable x may only take the values 1, 2.4 or 5.6. To do this, an array of three equations is first formed, which are then linked with a logical OR.

```cmpl
var: x, y: real; b: bin;
con: (b && x > y) || (!b && x < y);
```

If the variable b is equal to the value 1, then x must be greater than y. If, on the other hand, b takes the value 0, then x must be less than y.

## Container values and class-like constructs

In CMPL, the special data type container is available. Data objects of this type do not directly contain values themselves, but instead subordinate symbols that can contain any values, arrays, or other containers. The subordinate symbols are addressed via a point as operator.

Examples:

```cmpl
myfunctions := container();

myfunctions.fct1 := &{ ... };
myfunctions.fct2 := &{ ... };

myfunctions.fct1(...);
```

Similar to namespace: Defines a new container object and assigns it to the symbol myfunctions.

Defines functions in the container.

Calls a function.

```cmpl
container c[1..3];

c[1].a := (1, 2, 3);
c[2].a := (3, 4, 5);
c[3].a := (6, 7, 8);

echo(c[2].a[3]);
```

Similar to struct in C:

Defines three new container objects and assigns them to an array c.

Defines a child symbol a in each of the containers and assigns an array to it.

Accesses the second container, therein the third element of the array a and outputs the value 5.

CMPL also offers possibilities for the class-like use of container objects, as known from object-oriented programming. The following language elements are available:

- `class.construct( ... );`: Function for creating a class-like container object. A constructor-like function is to be given as an argument to this function, which defines the instance variables and instance functions of the class. If a second argument is given, this is passed on as an argument to the constructor function.
- `$this`: Access to the container that contains the instance of the class. Access to instance variables and instance functions must always take place via it.
- `as_string`: If a class defines an instance function with this name, it is implicitly called when the container is converted to a string. This is particularly useful to be able to simply output a suitable textual representation of the class object with echo().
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

Classes for SOS and SOS2 are predefined in CMPL. The following functions are available for creating the objects for these:

- `sos.sos1();`: Constructs an object for one new SOS1. Returns the container object representing the SOS. Decision Variables must be added subsequently to this object by member function `add`.
- `sos.sos1(var1, var2, ... );`: Constructs an object for one new SOS1 over the given decision variables. Returns the container object representing the SOS.
- `sos.sos1(ds, tp);`: Constructs an object for a new SOS1 with new decision variables to be created. An array of decision variables is created via the definition set ds with the data type tp. Returns the container object that represents the SOS.
- `sos.sos2();`, `sos.sos2(var1, var2, ... );`, `sos.sos2(ds, tp);`: Same construction functions for a new SOS2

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

Creates an SOS of five new variables.

```cmpl
var:
  y[]: sos.sos2([1..10], real).name("test");
```

Creates an SOS2 of ten new variables with the name test.

```cmpl
var:
  a, b, c: int[0..100];
  sos.sos1(a, b, c).name("test2");
```

Defines 3 variables and then create a new SOS over these variables and give a name to the SOS.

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

Defines a matrix of variables.

For every row of the matrix an SOS is created with the name SOS_row_1, SOS_row_2, ... . Each variable in this row are added to the SOS.

CMPL handles SOS in two ways. If the solver invoked does not support special ordered sets directly then the SOS are linearised in the form of suitable constraints. Otherwise the SOS are passed directly to the solver (e.g. Cplex, Gurobi, Cbc and Scip) via the generated Free-MPS file.

## Other model reformulations

CMPL performs the following simple model transformations by default:

- Constraints without decision variable
  
  This case can occur if the constraint actually contains no variable or the variables are multiplied by parameters equal to zero. In addition, it is possible that logical operations in a constraint show that the satisfaction of the constraint does not depend on the specified decision variables. In these cases, the constraint is trivially always satisfied or can never be satisfied.

Such a constraint is automatically supplemented by an additional decision variable so that it can be included in the LP problem matrix and appears in the result. If the restriction can never be satisfied, this decision variable is restricted accordingly.

Alternatively, CMPL can remove trivially always satisfied constraints and issue an error message for a constraint that can never be satisfied.

- Constraints with only one decision variable
  
  A constraint with only one decision variable can be replaced by a bound for this decision variable.
  
  By default, this is only done for unnamed constraints. Named constraints, on the other hand, remain unchanged so that they can be included as a row in the LP problem matrix and appear in the result.
  
  Alternatively, either all or none of such constraints can be replaced by bounds.
- Decision variables not used in any constraint
  
  If a decision variable is defined but not used in any constraint, this decision variable has no meaning for the optimisation and is not given a value.
  
  By default, CMPL removes such decision variables. However, if the decision variable does not appear in any constraint only because such constraints were removed by the previous transformations, an additional constraint is created for the variable instead so that the variable is included as a column in the LP problem matrix and appears in the result.
  
  Alternatively, either all decision variables not used in constraints can be omitted or an additional constraint is created for all of these decision variables.
