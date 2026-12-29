# Names of rows and columns

## Name prefix

When defining decision variables or constraints or objective functions, the name and index tuple of the CMPL symbol are used to name the column or row in the LP problem matrix. If a constraint is not assigned to a CMPL symbol, it is automatically given a name in the LP problem matrix. This behaviour can be adjusted by a name prefix.

Usage:

- `` `nameprefix { ... } ``: Sets the name prefix effective for the execution of the code block.
- `` `nameprefix statement; ``: Sets the name prefix effective for the execution of the statement. Especially useful if the statement is a function call.

If a name prefix is used in the definition of a decision variable or a restriction, then:

- The name for the column or row is composed of the name prefix and the CMPL symbol name. If a constraint is not assigned to a CMPL symbol, then the name prefix alone forms the name.
- If the index tuple for the name of the column or row is composed of the current values of all surrounding iterations and the index tuple of the CMPL symbol.

Name prefixes can be nested. The effective name prefix is then composed of all specified name prefixes. A command line option can be used to determine whether a separator string is placed between the parts in this composition.

Examples:

```cmpl
var:
  x[1..3], y[1..3];
con:
  `aaa { @i in 1..3: x[i] <= y[i]; }
```

The 3 constraints get the names `aaa[1]`, `aaa[2]` and `aaa[3]`

```cmpl
var:
  x[1..3], y[1..3];
con:
  `aaa {: cc: x <= y; }
```

The 3 constraints get the names `aaacc[1]`, `aaacc[2]` and `aaacc[3]`

```cmpl
var:
  x[1..2, 3..4], y[1..2, 3..4];
con:
  `aaa { @i in 1..2:
    `bbb { @j in 3..4: x[i,j] <= y[i,j]; };
  }
```

The 4 constraints get the names `aaabbb[1,3]`, `aaabbb[2,3]`, `aaabbb[1,4]` and `aaabbb[2,4]`

```cmpl
var:
  `a x[1..2] := int;
```

Definition of two variables with CMPL symbol name `x[1]` and `x[2]`, but column name in the LP problem matrix is `a[1]` and `a[2]`.

Note the assignment operator `:=` if you use `:` then the column names would be `ax[1]` and `ax[2]`

```cmpl
fct := &{: local var x[1..2]; ... };

{ @i in set("a", "b"):
  `f1 fct();
  `f2 fct();
}
```

Defines a function which uses two decision variables `x[1]` and `x[2]`.

The function is called 4 times. Without a name prefix it would be an error because the use of the same names for different columns in the LP problem matrix.

Using a name prefix the columns get the names `f1x[a,1], f1x[a,2], f2x[a,1], f2x[a,2], f1x[b,1], f1x[b,2], f2x[b,1], f2x[b,2]`

For compatibility with the previous version of CMPL, the name prefix before a code block may also be specified without an introductory `. However, this is only possible if the name prefix does not correspond to a defined CMPL symbol, as otherwise the construct would syntactically correspond to a function call.

## Explicit control of the name prefix

The currently effective name prefix can be obtained within CMPL with `$curDestName`. It is also possible to set or delete the name prefix:

- `$curDestName`: Special symbol for reading and setting the currently effective name prefix.
  
  When reading, the effective name prefix is returned as a string, regardless of whether it was set with `nameprefix or was previously set with `$curDestName`. If no name prefix was set, null is returned.
  
  When set, the new value remains effective until the end of the innermost code block body in which the setting is executed or, if necessary, until it is set again within the code block body. The effectiveness also extends to called functions.

With regard to the index tuple that becomes effective when the name prefix is used for name generation, there is a difference between setting the name prefix with `nameprefix and setting it via `$curDestName`. If setting via `$curDestName` is relevant for the effective nameprefix, then only the current values of iterations started after setting with `$curDestName` are included in the index handle.

Other special symbols in this context are:

- `$curTuple`: Gets the current tuple of the innermost iteration
- `$curFullTuple`: Gets the current tuple of all iterations
- `$curDestTuple`: Gets the tuple of all iterations up to the innermost iteration, in which `$curDestName` is set. If `$curDestName` is never set, then equivalent to `$curFullTuple`.
  
  This tuple prefixes the index tuple in names for new columns or lines in the LP problem matrix.

Examples:

```cmpl
var:
  x[1..3], y[1..3];
con:
  { @i in 1..2:
    $curDestName ::= "a" + i;
    x[i] <= y[i];
  }
```

The 3 constraints get the names `a1`, `a2` and `a3`

Note the assignment with `::=` to `$curDestName`. This is necessary, because in an assigment with `:=` within a `con` section it would be tried to convert the right hand side of the assignment to a constraint.

```cmpl
var:
  x[1..3], y[1..3];
con:
  `a { @i in 1..2:
    $curDestName += i;
    x[i] <= y[i];
  }
```

Also the 3 constraints get the names `a1`, `a2` and `a3`

```cmpl
echo($curDestName);
{ @i in 1..1:
  $curDestName += "a";
  echo($curDestName);
  { @j in 2..2:
    $curDestName += "b";
    `c { @k in 3..3:
      echo($curDestName);
      echo($curDestTuple);
      echo($curFullTuple);
    }
  }
  echo($curDestName);
}
```

prints: `null`

prints: `a`

prints: `abc`

prints: `[3]`

prints: `[1,2,3]`

prints: `a`

## Explicitly set the name for rows and columns

The name, including the index multiple for rows and columns in the LP problem matrix, can also be set completely independently of the name in CMPL. The following special symbols can be used for this purpose:

- `o.$destName`: Gets or sets the name for the column or line in the LP problem matrix represented by `o`, which must be a scalar value of object type `var`, `con` or `obj`.
  
  e.g. if `var: x[1..5];`
  
  then `x[1].$destName` results to `"x"`
  
  and `x[1].$destName := "X#";`
  
  change its name in the LP problem matrix to `X#[1]`.
- `o.$destTuple`: Gets or sets the index tuple for the column or line in the LP problem matrix represented by `o`, which must be a scalar value of object type `var`, `con` or `obj`.
  
  e.g. if `var: x[1..5];`
  
  then `x[1].$destTuple` results to `[1]`
  
  and `x[1].$destTuple := ["a", "b"];`
  
  change its name in the LP problem matrix to `x[a,b]`.
- `o.$destNameTuple`: Gets or sets the name and the index tuple (both together within a tuple) for the column or line in the LP problem matrix represented by `o`, which must be a scalar value of object type `var`, `con` or `obj`.
  
  e.g. if `var: x[1..5];`
  
  then `x[1].$destNameTuple` results to `["x", 1]`
  
  and `x[1].$destNameTuple := "X#1";`
  
  change its name in the LP problem matrix to `X#1`.
- `o.$destFullName`: Gets the name and the index tuple (together as a string) for the column or line in the LP problem matrix represented by `o`, which must be a scalar value of object type `var`, `con` or `obj`.
  
  e.g. if `var: x[1..5];`
  
  then `x[1].$destFullName` results to `"x[1]"`
