# Definitions, sections and messages

## Assignment attributes

A CMPL model essentially consists of definitions of data objects in the form of assignments. The semantics of such an assignment is controlled by attributes. These attributes can precede the assignment in any order.

Important attributes are:

- `object types`: The value of the right-hand side of an assignment is converted to the specific object type.
  
  e.g.:
  
  `var x: real;`  
  Calls the convert function to `var` with the data type `real` as parameter, meaning the construction of a new decision variable of the data type `real`, and assigns it to the symbol `x`.
- `data types`: The value of the right-hand side of the assignment is converted to the given data type.
  
  e.g.:
  
  `set s := (1, 2, 3);`  
  is equivalent to:  
  `s := set(1, 2, 3);`
  
  Note that the data type is only used for the conversion of the right-hand side, but the symbol is not restricted to values of this data type.
- `const`: The assigned symbol is write protected. Any try to reassign occurs an error.
  
  e.g.:
  
  `const i := 42;`  
  Assigns symbol `i` that cannot be reassigned.
- `ref`: Creates a reference to another symbol.  
  e.g.:
  
  a := 1; ref b := a; a := 2;
  
  Then also `b` has the value 2.
- `public`, `private`, `local`: Specifies the validity scope of the symbol defined in the assignment. Used primarily within code blocks.
- `new`: Even if the assigned symbol already exists, define a new symbol hiding the original one. Used primarily within code blocks, in combination with `private` or `local` validity scope.
- `ordered`: Execution one after the other in the order of the affected set or the definition set of the affected array in a single thread. Currently only implemented for iterations in a code block.

## Sections

A section is an area of the CMPL model in which specified defaults apply to the assignment attributes. A section begins with the section header followed by a colon. All subsequent statements belong to the section until another section header starts the next section.

A section header consists of a number of assignment attributes that can be specified in any order. These attributes are then used by default for all assignments within the section. An attribute specified directly in the individual assignment overrides the section's default.

Examples

```cmpl
const par:
a := (1, 2, 3);
```

Defines a parameter array of three numbers that cannot be changed afterwards.

```cmpl
set:
s := (1, 2, 3);
```

Defines a set of three numbers.

```cmpl
var bin:
x, y, z;
```

Defines three decision variables with the data type `bin`.

There are special assignment operators that do not respect the attributes of the section but have special default attributes. These assignment operators are:

- `::=`: Works like an assignment `:=` but the default validity scope is `local` instead of `public`. The attributes from the current section are not taken into account.
- `+=`, `-=`, `*=`, `/=`: Works like `::=` but performs in addition the specific operation. e.g.  
  `a += b;`  
  is equivalent to  
  `a ::= a + b;`

These special assignment operators are particularly useful for parameters used for control, in order to be able to assign them easily in sections for variables or restrictions.

## Special forms of assignments

An assignment can have several left-hand sides. These left-hand sides are specified before the assignment operator, separated by commas. The assignment is carried out for each left-hand side.

An assignment can have an array on the left side and a scalar value on the right side. In this case, this value is assigned to each array element on the left side.

An assignment can be made without a right-hand side and assignment operator. A default value is then used as the right-hand side, which is invalid per default..

But, if an attribute determines the data type or the object type, the default value of the data type or object type is used. For example, for a numeric type this is 0, for string the empty string, and for set the empty set.

For the object type var, the standard is a decision variable with the type real[0..]. The assignment respectively definition is done with the assignment operator:. For objective functions and restrictions, however, an assignment without right-hand side is not possible. If an objective function and restrictions are defined without a left-hand side, an automatic name is assigned.

## Examples for definitions of parameters and variables

Examples for parameters (within a `par:` section):

```cmpl
k := 10;
```

Parameter k with value 10

```cmpl
k := ( 0.5, 1, 2, 3.3, 5.5 );
k[] := ( 0.5, 1, 2, 3.3, 5.5 );
k[1..] := ( 0.5, 1, 2, 3.3, 5.5 );
k[1..5] := ( 0.5, 1, 2, 3.3, 5.5 );

n:= 1..5;
k[n] := ( 0.5, 1, 2, 3.3, 5.5 );
```

All the same vector of parameters with five elements

```cmpl
A[]:= ( 16, 45.4 );
```

Definition of a vector with two integer values a[1]=16 and a[2]=45.4

```cmpl
a[,] := (( 5.6, 7.7, 10.5 ),
          ( 9.8, 4.2, 11.1 ));
```

Dense matrix with two rows and three columns

```cmpl
b[] := ( 22 );
```

Definition of the vector b with only one element.

```cmpl
products := set( "bike1", "bike2");
machineHours[products] := (5.4, 10);
```

Defines a vector for machine hours based on the set products.

```cmpl
myString := "this is a string";
```

String parameter

```cmpl
q := 3;
g[1..q] := ( 1, 2, 3 );
```

Parameter q with value 3

Usage of q for the definition of the parameter g

```cmpl
x := 1(1)2;
y := 1(1)2;
z := 1(1)2;

cube[x,y,z]:= ( ( (1,2),(3,4) ) ,
                            ( (5,6),(7,8 ) ) );
```

Definition of a parameter cube that is based on the sets x,y and z

```cmpl
a := set( [1,1],[1,2],[2,2],[3,2] );
b[a] := ( 10, 20, 30, 40 );
```

Definition of a sparse matrix b that is based on the 2-tuple set a.

Examples for decision variables (within a `var:` section):

```cmpl
x: real;
```

x is a non-negative real decision variable

```cmpl
x;
```

x is also a non-negative real decision variable (because data type `real` is the default for decision variables, if not given in the section)

```cmpl
x: real[..];
```

x is a real decision variable with no ranges

```cmpl
x: real[0..100];
```

x is a real decision variable,$0\leq x\leq 100$

```cmpl
x[1..5]: int[10..20];
```

vector with 5 elements,$10\leq x_{n}\leq 20;n\in\left\{ {1,2,...,5} \right\}$

```cmpl
x[1..5,1..5,1..5]: real[0..];
```

A three-dimensional array of real decision variables with 125 elements identified by indices,

$$
x_{i,j,k}\geq 0;i,j,k\in\left\{ {1,2,...,5} \right\}
$$

```cmpl
par:
    prod := set( "bike1", "bike2");
var:
    x[prod]: real[0..];
```

Defines a vector of non-negative real decision variables based on the set prod

```cmpl
y: bin;
```

x is a binary variable $y\in\{ 0,1\}$

```cmpl
par:
    a:=set([1,1],[1,2],[2,2],[3,2]);
var:
    x[a]: real[0..];
```

Defines a sparse matrix of non-negative real decision variables based on the set a of 2-tupels.

```cmpl
x[1..10], y[1..5]: real;
```

Defines two vectors of real decision variables

```cmpl
x[1]: real;
x[2]: int;
```

Defines `x[1]` as real decision variable, but `x[2]` as integer decision variable.

```cmpl
x[1..2]: (real, int);
```

Defines `x[1]` as real decision variable, but `x[2]` as integer decision variable.

```cmpl
const type:
  my_real := real[0..100];
var:
  x[1..10]: my_real;
```

Defines own data type for real values within the range 0 to 100

Defines decision variables of that type

## User messages

During executing the CMPL code, outputs can be made to the console. These outputs can be used in to log the processing of CMPL. However, they cannot be used to display the optimisation result, as the optimisation only runs when the CMPL code has been completely processed and the model instance has been created.

The following functions are available for output:

- `echo(a)`: Console output of the argument value. If the argument is an array, the values are separated by space. The output is finished with a line break.
- `error(s)`: Outputs an error message with the argument string and ends the execution of the CMPL model.

All objects in CMPL have a string representation that is used for output. For decision variables and restrictions, this cannot be the corresponding result value from the optimisation, as this is not yet known at the time the output is executed. Instead, an internal representation of the CMPL object is output.

For parameters, the parameter value is displayed. In order to output numerical values in particular in the desired form, they can be converted into a string by specifying the desired formatting.

- `format(f,u,... )`: Creates a formatted string from the values of the arguments u,..., using the format string `f`. The format follows the syntax of the C function sprintf(...).

For each of the specified arguments u,... the format string must contain a formatting specification that matches the type of the argument value. Such a formatting specification has the following structure (for further details see C documentation):

```text
    %<flags><width><.precision>specifier
```

- `specifier`
- `d`: Data type `int`
- `f`: Data type `real`
- `s`: Data type `string`

If the type of the corresponding argument does not match the type of the specifier, then the argument is converted to the matching type.

- `flags`
- `-`: Left-justify
- `+`: Forces the result to be preceded by a plus or minus sign (+ or -) even for positive numbers. By default only negative numbers are preceded with a - sign.
- `width`
- `number`: Minimum number of characters to be printed. If the value to be printed is shorter than this number, the result is padded with blank spaces. The value is not truncated even if the result is larger.
- `*`: The width is not specified in the format string, but as an additional integer value argument preceding the argument that has to be formatted.
- `.precision`
- `.number`: For integer specifiers d: precision specifies the minimum number of digits to be written. If the value to be written is shorter than this number, the result is padded with leading zeros. The value is not truncated even if the result is longer. A precision of 0 means that no character is written for the value 0.
  
  For f: this is the number of digits to be printed after the decimal point.
  
  For s: this is the maximum number of characters to be printed. By default all characters are printed until the ending null character is encountered.
  
  When no precision is specified, the default is 1. If the period is specified without an explicit value for precision, 0 is assumed.
- `.*`: The `precision` is not specified in the `format` string, but as an additional integer value argument preceding the argument that has to be formatted.

Examples:

```cmpl
a:=66.77777;
echo(format("%10.2f", a));
```

outputs: 66.78

```cmpl
i:=7; j:=9;
echo(format("%d of %d", i, j));
```

outputs: 7 of 9
