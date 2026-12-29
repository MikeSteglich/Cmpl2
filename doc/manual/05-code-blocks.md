# Code blocks

## Overview

A code block is a part of the CMPL code enclosed in curly brackets. The structure in the simplest case is:

```text
{ header: body }
```

The code block body consists of any other CMPL code, which can be statements or an expression. A code block header is formally always a Boolean expression. In addition to a normal Boolean expression, the definition of code block symbols can be used. In this case, the expression is considered satisfied if there is at least one valid assignment of values to the code block symbols. If there are several valid assignments, then the execution is carried out for each of these assignments, so that the code block acts as a loop.

Instead of a single header, there can also be any number of headers separated by commas:

```text
{ header1, header2, ... : body }
```

As far as the headers act as conditions, they must all be satisfied. As far as they represent a loop, they act as a nested loop.

The header can also be empty, in which case it acts as a condition that is always satisfied.

```text
{: body }
```

A code block can be separated into several parts using `|`.

```text
{ header1: body1 | header2: body2 | ... }
```

In this case, the first body for which its headers are satisfied is executed. All subsequent parts are not evaluated.

A code block can be executed immediately. Or it defines an object of the data type `function` that can be assigned and called later. For this purpose, a `&` must be placed directly in front of the code block. In this case, the code block receives an array as a function parameter, accessible as `$arg`.

A code block always returns an array as a result. This result array can be used if the code block represents an expression. If it is a statement, the result array is usually an empty array and is not used.

Examples:

```cmpl
{ @i in 1..3: a[i] := 2*i; }
```

Assigns the value 2 to `a[1]`, 4 to `a[2]` and 6 to `a[3]`.

The code block contains an iteration over `set(1..3)` and the assignment is made in the code block body

```cmpl
a[] := { @i in 1..3: 2*i };
```

Assigns the value 2 to `a[1]`, 4 to `a[2]` and 6 to `a[3]`.

The code block constructs an array `(2, 4, 6)` with the definition set `set(1..3)`. Afterwards, this array is assigned to `a`.

```cmpl
sum{ @i in 1..2, @j in 1..2: x[i,j] }
```

This expression is equivalent to:

`x[1,1] + x[1,2] + x[2,1] + x[2,2]`

The code block constructs an array `(x[1,1], x[1,2], x[2,1], x[2,2])` and then the function `sum` is called with this array as function parameter.

```cmpl
sum{ [@i,@j] in [1..2,1..2]: x[i,j] }
sum{ @t in [1..2,1..2]: x[t] }
```

Both expressions are equivalent to previous example.

```cmpl
{ k > 0: a := 100; }
```

Executes the assignment to symbol `a` only if `k>0`.

```cmpl
a := { k > 0: 1 | k < 0: -1 |: 0 };
```

The parameter `a` is assigned the sign of `k`.

```cmpl
{ k > 0: a[1] := 1; |: a[2] := 1; }
```

Assignment to either `a[1]` or `a[2]` depending on `k`.

```cmpl
a[{k > 0: 1 |: 2}] := 1;
```

Equivalent to previous example

```cmpl
my_sum := &{:
  local a := null;
  { @i of $arg: a := a + $arg[i]; }
  return a;
};
```

Defines a function object equivalent to the built-in function `sum` and assigns it to `my_sum`.

## Code block symbols

New symbols can be defined within a code block header. Such symbols get their value in the header and cannot be changed by any assignment. The symbols have local validity that ends with the end of the associated code block body.

In general, a header is always to be understood as a Boolean expression. If new symbols are defined in this expression, they are assigned values so that the Boolean expression is fulfilled. If the new symbol is the left-hand operand of `in` or `of`, then all possible assignments are used, resulting in an execution like in a loop.

E.g. the expression `{ @i in s: ... }` can be understood as: for all `i` which are elements of the set `s`.

The `@` marking of a code block symbol in its definition is optional. It serves the readability of the CMPL code, and the prevention of errors by not taking into account that a symbol may already be defined in an external context.

If `i` is not defined in the outer context, then

`{ @i in s: ... }`

and

`{ i in s: ... }`

are identical. In both cases `i` is defined as a code block symbol and the code block body is executed for each element in `s`.

If `i` is already defined externally, then with

`i := 1; { @i in s: ... }`

this iteration is executed as above. Inside the code block, the outer `i` is hidden by the code block symbol `i`. However, with

`i := 1; { i in s: ... }`

no code block symbol is defined, but it is checked whether the value of the outer `i` is an element of `s`, and if so, the code block body is executed once.

Although a code block header always formally represents a boolean expression, a code block symbol to be defined may not be placed anywhere in it. The following uses are permitted:

- as the left side of a comparison with `=` or `==`
  
  (because of the semantic similarity with an assignment, the assignment operator `:=` may then also be used instead of the comparison operator)
- as the left-hand side of the operators `in` and `of`
- within a tuple construction expression that stands in place of the simple code block symbol

Examples of code block headers

```text
@i = 1
```

Executes the code block body once, with `i` containing the value `1`

```text
@i = (1, 2, 3)
```

Executes the code block body once, with `i` containing the array `(1, 2, 3)`

```text
@i = set(1, 2, 3)
```

Executes the code block body once, with `i` containing the set `set(1, 2, 3)`

```text
@i = set()
```

Executes the code block body once, with `i` containing the empty set

```text
@i in set(1, 2, 3)
```

Executes the code block body three times, with `i` first `1`, then `2`, then `3`

```text
@i in set([1,1],[2,1],[3,2])
```

Executes the code block body three times, with `i` first the tuple `[1,1]`, then `[2,1]`, then `[3,2]`

```text
@i in set()
```

The code block body is not executed. (if a next alternative code block part exists, then execution goes to it)

```text
[@i, 1] = [2, 1]
```

Executes the code block body once, with `i` containing the value `2`

```text
[@i, 1] = [1, 2, 1]
```

Executes the code block body once, with `i` containing the tuple `[1,2]`

```text
[@i, 1] = 1
```

Executes the code block body once, with `i` containing the 0-tuple `[null]`

```text
[@i, 1] = [1, 2]
```

The code block body is not executed. (if a next alternative code block part exists, then execution goes to it)

```text
[@i, 1] in set([1,1],[2,1],[3,2])
```

Executes the code block body two times, with `i` first `1`, then `2`

```text
[@i, @j] = [1, 2, 1]
```

Executes the code block body once, with `i` containing `1` and `j` containing the tuple `[2,1]`

(Other assignments for `i` and `j` would be possible. CMPL selects the assignment in such a way that rank-1 tuples are assigned from the front as far as possible.)

```text
[@i, 3, @j] = [1, 2, 3, 4]
```

Executes the code block body once, with `i` containing the tuple `[1,2]` and `j` containing `4`

```text
[@i, @j] in set([1,1],[2,1],[3])
```

Executes the code block body three times, first with `i=1` and `j=1`, then `i=2` and `j=1`, then `i=3` and `j=[null]`

In addition, a code block header may also consist of a stand-alone code block symbol. Such a code block symbol is not given a value and may not be used in expressions within the code block. It can only be used as a reference for `break`, `continue` or `repeat`.

## Control commands in code blocks

Within a code block, special control commands can be used to set the result value of the code block and to control iterations.

Syntactically, these commands are assignments with special attributes, whereby the left-hand or right-hand side of the assignment can be missing. Generally, the left-hand side of the assignment references the code block, identified by the first code block symbol defined there. If the left-hand side is missing, the innermost code block is affected. The right-hand side of the assignment represents the result value of the code block. If the right-hand side is missing, `null` is used as the value.

- `break`: The execution of the body of the referenced code block is cancelled. Remaining statements are skipped.
  
  If the referenced code block contains iteration, the execution of the remaining iteration steps are skipped.
  
  E.g.: `{ @i of a: { a[i] = v: break i := i; } }`
  
  searches for the value `v` in the array `a` and returns the index of the first element found, or `null` if not found.
  
  The `i` on the left side of the `break` statement is necessary because the innermost code block is the comparison, but the iteration over all `i` has to be cancelled and must therefore be named here. The `i` on the right side is the index of the found element as the result value of the code block.
- `continue`: The execution of the body of the referenced code block is cancelled. Remaining statements are skipped.
  
  If the referenced code block contains iterations, remaining iteration steps are executed.
  
  If the referenced code block contains no iteration, `continue` is equivalent to `break`.
  
  e.g.: `{ @i of a: { a[i] = v: continue i[i] := 1; } }`
  
  searches for the value `v` in the array `a` and creates an array as code block result, which contains only the indices of the values found. The first `i` in the `continue` statement references the code block for which the result is set. The second `i` is used as normal indexation value within the code block result array.
- `repeat`: The execution of the body of the referenced code block is cancelled. Remaining statements are skipped.
  
  Execution starts again with the referenced code block, but the code block result is not reinitialised. The code block headers are evaluated again. If the header conditions are no longer fulfilled, the code block body is not executed again.
  
  e.g.: `i ::= 0; p := { @r, a[++i] <> v: repeat r[i] := a[i]; };`
  
  searches for the value `v` in the array `a` and returns the part of the array before the value found as a code block result, which is then assigned to `p`.
  
  Note that one cannot define `i` as code block symbol here, because a code block symbol cannot be assigned or incremented.
  
  It should also be noted that the code block must define a code block symbol (`@r`) to assign a code block result.
- `return`: Only allowed inside a code block used as a function definition. This command works like `break`, but refers to the innermost function definition instead of the innermost code block. Explicit referencing to a code block by specifying a left side of the assignment is not allowed.
  
  e.g.: `f := &{ a = $arg[1,], v = $arg[2]: { @i of a: { a[i] = v: return i; } } };`
  
  Defines a function `f` with two arguments. The first argument is an array, in which the value given as second argument is searched. The function value is the index of the first found element in the array, or `null` if not found.

## Validity scope of symbols

Local and private symbols can be defined within a code block body. Such symbols can only be accessed within the code block body.

Unlike local symbols, private symbols nevertheless have a global lifetime. This means that when the code block body is executed again, the previous value of the symbol is accessible again. This can be used in particular to encapsulate functionality and data in the sense of object-oriented programming.

Within a directly executed code block, all symbols that are directly accessible outside the code block are also accessible inside the code block.

This applies regardless of whether the symbols are public, local or private, or whether they are code block symbols of an external code block. Within a directly executed code block, new public symbols can also be defined, which are then accessible even after the end of the code block.

In a code block used as a function, however, no external symbols are accessible at all. The only exceptions are predefined symbols, such as the data types. No new public symbols can be defined within such a code block. These restrictions apply in order to design CMPL functions as pure functions, which receive all input data via the function arguments and return all result data as function values.

Public symbols can be made accessible by writing the code block in the function definition with `&+{ ... }` instead of `&{ ... }`. Then all public symbols are accessible in the code block and new ones can be defined in it.

## Validity scope of sections

An outer section continues to apply within a code block. A section started within a code block body is only valid until the end of the code block, after which the section valid before the code block becomes active again. With `{:: ... }`, the defaults of the valid section can be temporarily discarded. Note the two colons, the first ends the empty code block header, the second starts a section without defaults within the code block body.

## Code block as statement or expression

A directly executed code block can be used as a statement or as an expression. Likewise, a code block body can consist of statements or represent an expression. The following four cases can be distinguished:

- **The body contains statements, the code block is used as a statement:** The statements within the code block body are executed.
  
  The result value of the code block is discarded (usually the code block has no explicit result value, which means the result value is `null`).
  
  Note that the code block itself does not need a semicolon as an end of statement, but the statements within the code block body do.
  
  e.g.: `{ @i in 1..3: a[i] := 2*i; }`
- **The body contains statements, the code block is used as an expression:** The statements within the code block body are executed. Usually, one sets a result value of the code block within these statements with `break`, `continue` or `repeat`.
  
  e.g.: `a[] := { @i in 1..3: continue 2*i; };`
  
  Note the semicolon at the end of this example. It is necessary here because the statement it ends is the assignment, not the code block itself.
- **The body is an expression, the code block is used as an expression:** The expression of the code block body constructs the result of the code block.
  
  e.g.: `a[] := { @i in 1..3: 2*i };`
  
  Note that within the code block body there is no semicolon, because the code block body is not a statement.
- **The body is an expression, the code block is used as a statement:** This case is not allowed. It would also make no sense because the code block as a statement would discard the value constructed by the expression within the code block body.

A code block used as a function definition always represents an expression of the data type `function`. The code block body in it can be a statement or an expression:

- **The body of the function contains statements:** When the function is called, the statements within the code block body are executed. The code block body can construct a return value by using `return` (or `break`, `continue` or `repeat`). Otherwise the return value of the function is `null`.
  
  e.g.: `f := &{: return 2*$arg; };`
- **The body of the function is an expression:** When the function is called, the expression is evaluated and forms the return value of the function.
  
  e.g.: `f := &{: 2*$arg };`

If a code block consists of several parts, then code block bodies consisting of statements and expressions may be combined with each other as desired.

## Using a formula as a code block header

A code block header can also consist of a boolean formula, which means it can contain conditions over decision variables. Therefore it is possible to make values or constraints dependent on the values of decision variables or the fulfillment of other constraints. Such a construct is not directly allowed in a linear optimisation model, but is suitably transformed using automatically added binary variables. The variables in the conditions should have lower and upper bounds, see [Bounds and big M](07-extensions.md#bounds-and-big-m).

Examples:

```cmpl
var: x, y: real[0..100];
con: y <= { x > 0: 10 |: 20 };
```

If `x` is greater than 0, then `y` must not be greater than 10. If `x` is 0, then `y` must only be less than or equal to 20.

```cmpl
var: x: real[0..100];
obj: x + { x > 0: 10 } -> min;
```

If `x` is greater than 0, then there are additional fixed costs of 10.

```cmpl
var: x, y: real[0..100];
con:
  { x > 0 && y > 0: x + y <= 1; }
```

If both variables `x` and `y` are greater than 0, then their sum must not be greater than 1.

You can also set parameter values depending on the value of decision variables:

```cmpl
var: b: bin;
par: a := { b: 2 |: 1 };
```

If the binary variable `b` has the value 1, then the parameter `a` gets the value 2, otherwise the value 1.

```cmpl
var: b: bin;
par: { b: a := 2; |: a := 1; }
```

Same as in the previous example.

```cmpl
var: b: bin;
par:
  a := 1;
  { b: a += 1; }
```

Same as in the previous examples.

Note that in the previous examples the parameter `a` is not of the data type `integer`, because its value depends on the decision variable and is not known in CMPL. Instead, the parameter `a` gets a value of data type `formula`.

Such a value of data type `formula` can be used in arithmetic operations and in constraints. But it cannot be used for sets or iterations, so in the example `s := 1..a;` or `{ @i in 1..a: ... }` would be erroneous.

In some cases one may use a symbol not for a parameter of the optimization problem, but for control within CMPL. For that you can make an assignment independent from the conditions over decision variables, with the assignment attribute `nocond`:

```cmpl
var: b: bin;
par:
  a1 := 1;
  a2 := 1;
  { b:
     a1 += 1;
     nocond a2 += 1;
  }
```

`a1` gets data type `formula` and its value depends on the decision variable `b`. But `a2` is simply an `integer` and gets the value 2.

```cmpl
var: b: bin;
par:
  a1 := 1;
  a2 := 1;
  { b:
     a1 += 1;
     a2++;
  }
```

Same as in the previous example, because the increment operator `++` and the decrement operator `--` are executed with `nocond` by default.

## Specific control structures

As already described, code blocks can be used to emulate the various control structures known from other programming languages. The most important control structures are described below.

### For loop

A for loop is defined by a code block with at least one iteration header. The code block body contains user-defined statements which are repeatedly carried out. The number of repeats is based on the iteration header definition.

Examples:

```cmpl
{ @i in 1(1)3 : ... }
```

Loop counter `i` with a start value of 1, an increment of 1 and an end condition of 3

```cmpl
{ @i in 1..3 : ... }
```

Alternative definition of a loop counter; loop counter `i` with a start value of 1 and an end condition of 3. (The increment is automatically defined as 1)

```cmpl
products := set("p1", "p2", "p3");
hours[products] := (20, 55, 10);
{ @i in products:
    echo("hours of product " + i + ": " + hours[i]);
}
```

For loop using the set `products`. It outputs:

```text
hours of product p1: 20
hours of product p2: 55
hours of product p3: 10
```

```cmpl
{@i in 1(1)2:
  {@j in 2(2)4:
    A[i,j] := i + j;
  }
}
```

Defines `A[1,2] = 3`, `A[1,4] = 5`, `A[2,2] = 4` and `A[2,4] = 6`.

```cmpl
a := set([1,1],[1,2],[2,2],[3,2]);
b[a] := (10, 20, 30, 40);

{ @k in a: echo(k + ":" + b[k]); }
```

`k` is iterated over the 2-tuple set `a`. The following user messages are displayed:

```text
[1, 1]:10
[1, 2]:20
[2, 2]:30
[3, 2]:40
```

Several iteration headers can be combined. The example with two nested loops can thus be abbreviated to:

```cmpl
{@i in 1(1)2, @j in 2(2)4:
    A[i,j] := i + j;
}
```

Defines `A[1,2] = 3`, `A[1,4] = 5`, `A[2,2] = 4` and `A[2,4] = 6`.

```cmpl
{@i in 1(1)5, @j in 1(1)i:
    A[i,j] := i + j;
}
```

Definition of a triangular matrix

### If-then clause

An if-then clause consists of a condition as code block header and user-defined statements which are executed if the condition is fulfilled. Using an alternative unconditional body, the if-then clause can be extended to an if-then-else clause.

Examples:

```cmpl
{@i in 1..5, @j in 1..5:
    {i = j:  A[i,j] := 1; }
    {i != j: A[i,j] := 0; }
}
```

Definition of the identity matrix with combined loops and two if-then clauses

```cmpl
{@i in 1..5, @j in 1..5:
    { i = j: A[i,j] := 1;
    |:      A[i,j] := 0; }
}
```

Same example, but with one if-then-else clause

```cmpl
i:=10;
{ i<10: echo ("i less than 10");
  |: echo ("i greater than 9");
}
```

Example of an if-then-else clause

It outputs `i greater than 9`.

```cmpl
{ i = j: 1 |: 2 }
```

Conditional expression that results the value 1 if `i = j`, otherwise the value 2.

### Switch clause

Using more than one alternative body, the if-then clause can be extended to a switch clause.

Example:

```cmpl
i := 2;
{   i=1: echo ("i equals 1");
  | i=2: echo ("i equals 2");
  | i=3: echo ("i equals 3");
  | :    echo ("any other value");
}
```

Example of a switch clause. It outputs `i equals 2`.

### While loop

A while loop is defined by a code block with a condition header and using the `repeat` command within the code block body. The body contains user-defined statements which are repeatedly carried out until the condition in the header evaluates to false.

Examples:

```cmpl
i:=2;
{ i <= 4:
    A[i] := i;
    i += 1;
    repeat;
}
```

While loop with a global parameter that defines `A[2] = 2`, `A[3] = 3` and `A[4] = 4`.

```cmpl
{: a ::= 1;
  {a < 5:
      echo(a);
      a += 1;
      repeat;
  }
}
```

While loop using a local symbol defined in an outer code block. It outputs the numbers 1 to 4.

```cmpl
{: a ::= 1;
  {@x:
     echo (a);
     a += 1;
     { a >= 5: break x; }
     repeat;
  }
}
```

Alternative formulation. This code block uses a reference code block symbol `x`. It is needed as a reference for the `break` statement in the inner code block. (Without this reference, the `break` statement would refer to the condition `a >= 5`.)

### Function definition

A code block can define a function. A function always has exactly one argument. Since this argument can be an array of any number of elements, this is not a restriction. The elements of the argument array can be of any data type and object type, as can the return value. They can therefore also be decision variables or constraints.

Examples:

```cmpl
square := &{
  @i of $arg: $arg[i] * $arg[i]
};
```

Defines a function that squares each element of the argument array and returns these results as a result array.

e.g.: `square(3, 4, 7)` results in `(9, 16, 49)`

```cmpl
square_sum := &{:
  res ::= 0;
  { @i of $arg:
     res += $arg[i] * $arg[i]; }
  return res;
};
```

Defines a function that squares each element of the argument array, sums these results, and returns the sum as the result.

e.g.: `square_sum(3, 4, 7)` results in `74`

```cmpl
fib := &+{
  $arg <= 2: 1
  |: fib($arg-1) + fib($arg-2)
};
```

Defines a recursive function that returns the nth number of the Fibonacci sequence for an argument `n`. The definition with `&+{ ... }` is necessary so that the symbol `fib` defined outside the function body can be accessed inside the function body.

e.g.: `fib(8)` results in `21`

```cmpl
map := &{
 @f = $arg[1], @a = $arg[2,]:
 { @i of a: f(a[i]) }
};
```

Defines a function that receives another function as its first argument and applies that other function to the elements of the array passed as its second argument.

e.g., using the `fib` function shown above:

`map(fib, (3, 4, 7))` results in `(2, 3, 13)`

e.g., using an anonymous function:

`map(&{: 2*$arg}, (3, 4, 7))` results in `(6, 8, 14)`

```cmpl
fixcosts := &{
  @v = $arg[1],
  @f = $arg[2],
  @m = $arg[3]:
  { f == 0: return 0; }
  local var b := binary;
  con v <= m * b;
  return f*b;
};

obj:
  sum{ @i of x:
      c[i]*x[i] - fixcosts(x[i], fc[i], mx)
  } -> max;
```

Defines a step-fixed cost function to be used for a decision variable. The first argument is the decision variable, the second are the step-fixed costs and the third is a large value at least as high as the upper bound of the decision variable.

An additional binary variable is created in the function, as well as a constraint that sets this binary variable to 1 if the decision variable has a value greater than 0. The term representing the step-fixed costs is returned.

This function can be used in an objective function. For example, in a production planning problem, let `x` be the vector containing the decision variables, `c` the vector of the profit contributions per unit and `fc` the vector containing the associated step-fixed costs. Let also `mx` be a number greater than or equal to the largest upper bound of `x`. The [production mix example](examples/production-mix.md) uses such a function.

## Multithreading

The command line option `-threads n` can be used to determine how many threads CMPL may use. If more than one thread is allowed, then a maximum of this many threads are used for parallel execution for iterations in a code block.

If the iteration steps are to be executed sequentially in their order, the `ordered` attribute must be used in the definition of the code block symbol for the iteration.

Examples:

| CMPL | Meaning |
|---|---|
| `{ @i in 1..10: echo(i); }` | When using multiple threads, the output is in no particular order. |
| `{ ordered @i in 1..10: echo(i); }` | Regardless of how many threads are allowed, the output is guaranteed to be in order from 1 to 10. |

**Caution:** Multithreading is an experimental feature. Errors may occur when using it. Therefore, the number of threads is currently set to 1 by default.
