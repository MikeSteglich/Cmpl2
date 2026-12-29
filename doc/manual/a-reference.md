# Language reference

# Short Language reference

Attributes

- `public`, `private`, `local`: Specifies the validity scope of the symbol defined in the assignment
- `const`: The symbol is write protected.
- `ref`: Creates a reference to another symbol
- `new`: Even if the assigned symbol already exists, a new symbol is defined that hides the original symbol.
- `ordered`: Ordered execution without parallel threads. Currently only effective for iterations within a code block.
- `extern`: Assigns values from an external source. Mainly for internal use
- `assert`: Assert condition for symbol definition. Mainly for internal use
- `declare`: Declaration of symbol name
- `initial`: Performs an assignment only the first time.
- `break`, `continue`, `repeat`, `return`: Control commands for code blocks

Literal values

- `number`: Value of data type `real` or `int`.
- `"string"`: Value of data type `string`.
  
  If the string contains double quotes, they have to be escaped with `\"`.
- `true`, `false`: Literal values of data type `bin`

`Special values`

- `inf`: Infinite value of data type `real`
- `invalid`: Marker for a non existing value
- `null`: Empty array
- `(omitted value)`:
  - After unary operators * and /:
  
    Converted to the set of all index tuples with rank 1.
  - Within tuple construction:  
    Converted to the full set of all possible index tuples of all ranks.
  - Within array construction:  
    Marks a non existing element (equivalent to `null`).
  - Within interval construction:  
    Converted to the infinite value (equivalent to `-inf` (on the left side of operator `..`) or to `inf` (on the right side of `..`)

Object types (also usable as convert functions)

- `var`, `variables`: Decision variables (columns within the linear programming model)
- `obj`, `objectives`: Objective functions (neutral rows within the linear programming model)
- `con`, `constraints`: Constraints (restricted rows within the linear programming model)
- `par`, `parameters`: Everything else ...

Data types (also usable as convert functions)

- `real`: Floating point number (uses internally C data type `double`)  
  The literal value consists of digits, decimal point and optional exponent.
- `int`, `integer`: Integer number (uses internally C data type `long`).  
  The literal consists only of digits.
- `bin`, `binary`: Numeric value that can only be 0 or 1 (subtype of `int`)  
  It can also be used as boolean value.  
  The literal values are `true` (value 1) and `false` (value 0).
- `numeric`: Union type for `real` and `int`
- `formula`: An expression of parameters and decision variables  
  Note that a formula is not a constraint, but a suitable formula can be converted into a constraint.
- `string`: Character string  
  Th literal value is enclosed in double quotes.
- `indexpart`: Union type for `int` and `string`
- `interval`: Interval between two numeric values  
  If one or both bounds are omitted, the interval on this side is unbounded.
- `tuple`: Tuple of an arbitrary number of elements (also no element) with any data type
  
  A special kind of tuple is an index tuple, which consists only of elements of the data type `indexpart`.
- `set`: Set of an arbitrary number of elements (also no element). All elements must be index tuples.
- `function`: Function object, constructed by `&{ ... }`
- `container`: A value that contains other symbols (similar to struct or class in C)
- `type`: Data type
- `objecttype`: Object type

Assignment operators (assignments can only be used as statements, but not as part of other expressions)

- `u := v;`: Declares symbol `u`, if not already declared. Assigns value `v` (converted according to the attributes) to the symbol `u`.
- `u : v;`: Declares symbol `u`, if not already declared. Assigns value `v` (converted according to the attributes) to the symbol `u`. The object type of converted value `v` must be `var`, `obj` or `con`. The row or column in the resulting LP problem matrix is named according symbol `u`.
  
  (Besides being used as an assignment operator, the colon is also used as a separator).
- `u ::= v;`: Declares symbol `u` with `local` validity scope, if not already declared. Assigns value `v` (without conversion according to the attributes) to the symbol `u`.
- `u += v;`, `u -= v;`, `u *= v;`, `u /= v;`: Performs given operation (`+`, `-`, `*` or `/`) on values `u` and `v` (without conversion according to the attributes). Assigns the result to symbol `u`.
- `u;`: Assignment without given right hand side.
  
  Declares symbol `u`, if not already declared. A default value of an object type is assigned to the symbol `u`. If not specified by attribute the default value for `par` is `invalid` and the default value for `var` is `real`. Other object types do not have a default value. For object type `var` the column in the resulting LP problem matrix is named according symbol `u`.

Increment and decrement operators

- `++u`, `--u`: Increments or decrements the value of symbol `u` and then gives the resulting value. The symbol `u` must be a symbol with a scalar `int` value.
  
  This operation is guaranteed to be atomic when used with multi-threading, while an assignment such as `u += 1;` is not guaranteed to be atomic.
- `u++`, `u--`: Gives the current value of symbol `u` and then increments or decrements the value of the symbol. `u` have to be a symbol with a scalar `int` value.
  
  This operation is guaranteed to be atomic when used with multi-threading, while an assignment such as `u += 1;` is not guaranteed to be atomic.

`Computational operators`

- `u + v`: Adds both operands. Operands can be:
  
  - `numeric` or `formula`: numerical addition
  - `string`: string concatenation
  - `set`: set union
  - `null`: the other operand is the result
  
  If the operands are arrays, the operation is performed for each element.
- `+u`: Positive sign for the operand. Operand can be:
  
  - `numeric` or `formula`: numerical sign
  - `null`: the result is `null`
  
  If the operand is an array, the operation is performed for each element.
- `u - v`: Subtract the second operand from the first. Operands can be:
  
  - `numeric` or `formula`: numerical addition
  - `set`: set of all elements of `u` which are not contained in `v`
  - `null`: the other operand is the result
  
  If the operands are arrays, the operation is performed for each element.
- `-u`: Negative sign for the operand. Operand can be:
  
  - `numeric` or `formula`: numerical sign
  - `null`: the result is `null`
  
  If the operand is an array, the operation is performed for each element.
- `u * v`: Multiplication of both operands. Operands can be:
  
  - `numeric` or `formula`: numerical multiplication
  - `set`: set intersection
- `*u`: Converts value u to a set. Value must be `indexpart` or an index tuple (or already a `set`).
  
  e.g. `*1` results to `set(1)`
  
  If it is used before a bracket, then the constructed array receives a definition set[1..], even if it contains only one element.
  
  E.g. `*(7)` results in an array with one element and definition set `*1`.
- `u / v`: Division. Both operands must be `numeric`. The data type of the result value is always `real`, even if both operands are `int`.
- `/u`: Operand must be a `set` (or already an `indexpart`). If the value is a `set` with only one element, it is converted to that element. If the value is another `set`, then it is marked, so that in a match operation or an indexation operation with this set the corresponding part of the index is removed from the result.
  
  e.g. `set([1,1], [2,3], [4,2]) *> [*, /set(1,2)]` results to `set(1, 4)`
  
  If it is used before a bracket, then the constructed array gets a definition set `[*null]`.
  
  e.g. `/(7,)` results to an array with one element and definition set `[*null]`.
- `u ^ v`: To the power of. The second operand must be `numeric`.The first operand can be `numeric` or `formula`. If first operand is a `formula`, then second operand must be a non-negative `int`.
- `a^T`: Transpose an operand array. Only for use in matrix multiplication.
  
  If `T` follows directly after a closing square bracket, then `^` can be omitted (e.g. `a[]T` is equivalent to `a[]^T`).

Comparison operators

- `u = v`: Equal to
- `u >= v`: Greater than or equal to
- `u <= v`: Less than or equal to
- `u <> v`: unequal
- `u > v`: Greater than
- `u < v`: Less than
- `u == v`: Total equality. The full operands are checked (not the elements of arrays), result is scalar `bin`.
- `u != v`: Negated total equality. The full operands are checked (not the elements of arrays), result is scalar `bin`.

`Logical operators`

- `u && v`: Combines both operands by logical And.
  
  Operands must be convertible to `bin`, or be a `formula` with a boolean value.
- `u || v`: Combines both operands by logical Or.
  
  Operands must be convertible to `bin`, or be a `formula` with a boolean value.
- `!u`: Logical negation of the operand.
  
  Operand must be convertible to `bin`, or be a `formula` with a boolean value.

Construction operators

- `( u, v, ... )`: Array construction from elements. There can be any number of elements, including zero.
- `[ u, v, ... ]`: Tuple construction from elements. There can be any number of elements, including zero.
- `u..v`: Interval construction between lower and upper bound. Bounds must be `numeric` (or `inf`). One or both bounds can be omitted.
- `u(v)w`: Constructs a set with elements from `u` to `w` with increment/decrement `v`. All operands must be `int`.
  
  e.g. `1(3)10` results to `set(1, 4, 7, 10)`

Set and array operators

- `s1 *> s2`: Matching operation. Performs the intersection between both sets, and removes then such parts from the tuples of the result set, which correspond to parts of `s2`, which are no set or are marked with the unary `/` operator.
- `t in s`: Checks whether an index tuple `t` is element of the set `s`, result is `bin`.
- `@t in s`: For all tuples `t` in set `s`.
  
  Only usable as a code block header.
- `t of a`: Checks whether an index tuple `t` is element of `validset(a)`, result is `bin`.
- `@t of a`: For all tuples `t` in `validset(a)`.
  
  Only usable as a code block header.

Optimisation sense operator

- `f -> d`: Specify the optimisation sense for the formula `f`. Only the values `min` and `max` are permitted.
  
  The result is a formula, which can be used as objective function.

Empty operator (two expressions directly adjacent, the operation is chosen by the token type)

- `n s`: `n` is a literal number, and `s` a symbol: equivalent to `n*s`
- `f ( ... )`: Function call: The second expression constructs an array, then the function `f` is called with that array as argument.
- `f { ... }`: Function call: The code block given as second expression is evaluated, then function `f` is called with the code block result as argument.
- `a [ ... ]`: Indexing: The second expression constructs an index tuple or a tuple set, then array `a` is indexed with that tuple or set.
  
  But if the value of the expression `a` is a scalar data type, then the tuple is used for data type restrictions, instead of indexing. In this case, the tuple doesn't need to be an index tuple, but must be suitable to restrict the data type.
- `[ ... ] a`: Array cast: The first expression constructs an index tuple or a tuple set, then the definition set of array `a` is changed to this tuple or set.

Other syntactic elements: code blocks

- `{ ... }`: Includes a code block.
- `|`: Separates the parts of a code block
- `&`: Only permitted directly before a code block: The code block is not evaluated directly, but a function pointer to the code block is given.
- `&+`: Like `&`, but the code block gets access to public symbols.

Other syntactic elements: separators

- `;`: Completes a statement
- `,`: Separates elements of lists:
  
  - elements in array construction
  - elements in tuple construction
  - multiple left sides in an assignment
  - multiple code block headers
- `:`: Ends a header:
  
  - section header
  - code block header
- `.`: Separates container value from contained part.
  
  To the left of this must be a value that contains parts. Such a value is either of data type `container` or of object type `var`, `obj` or `con`.
  
  To the right of it must be the name of the contained part.

Other syntactic elements: symbol markers

- `@s`: Only usable in code block header: Marks symbol as a new defined code block symbol.
  
  Needed only if `s` is already a defined symbol.
- `\s`: Can only be used with code block control commands: Marks that the symbol is to be used as a reference for the code block (instead of using it as an expression).
  
  Only needed in rare cases when without it both interpretations would be syntactically correct.
- `` `s ``: Can only be used directly before a code block. It marks that `s` is to be used as name prefix for naming of rows and columns in the LP problem matrix (instead of using it as function name).
  
  Only needed if s is already a defined symbol.

Comments

- `//`, `#`: comment up to end of line
- `/* ...  */`: comment between /* and */

Special symbols

- `$arg`: Returns argument array within a function
- `$this`: Returns container object in which a member function is called
- `$curTuple`: Returns the current tuple of the innermost iteration
- `$curFullTuple`: Returns the current tuple of all iterations
- `$curDestName`: Returns or sets the current name prefix for new columns or lines in the LP problem matrix. A setting is only effective up to the end of the current innermost code block, then the previous value is restored.
- `$curDestTuple`: Returns the tuple of all iterations up to the innermost iteration, in which `$curDestName` is set. This tuple prefixes the index tuple in names for new columns or lines in the LP problem matrix.
- `o.$destName`: Returns or sets the name for the column or line in the LP problem matrix represented by `o`, which must be a scalar value of object type `var`, `con` or `obj`.
  
  e.g. if `var: x[1..5];`
  
  then `x[1].$destName` results to `"x"`
  
  and `x[1].$destName := "X#";`
  
  changes its name in the LP problem matrix to `X#[1]`.
- `o.$destTuple`: Gets or sets the index tuple for the column or line in the LP problem matrix represented by `o`, which must be a scalar value of object type `var`, `con` or `obj`.
  
  e.g. if `var: x[1..5];` then `x[1].$destTuple` results to `[1]` and `x[1].$destTuple := ["a", "b"];` changes its name in the LP problem matrix to `x[a,b]`.
- `o.$destNameTuple`: Gets or sets the name and the index tuple (both together within a tuple) for the column or line in the LP problem matrix represented by `o`, which must be a scalar value of object type `var`, `con` or `obj`.
  
  e.g. if `var: x[1..5];`
  
  then `x[1].$destNameTuple` results to `["x", 1]`
  
  and `x[1].$destNameTuple := "X#1";`
  
  changes its name in the LP problem matrix to `X#1`.
- `o.$destFullName`: Gets the name and the index tuple (together as a string) for the column or line in the LP problem matrix represented by `o`, which must be a scalar value of object type `var`, `con` or `obj`.
  
  e.g. if `var: x[1..5];`
  
  then `x[1].$destFullName` results to `"x[1]"`
- `o.$objectType`: Returns the object type of symbol or expression `o`.
- `o.$dataType`: Returns the data type of symbol or expression `o`.
- `o.$typeBase`: Returns the data type without type parameter of symbol or expression `o`.
- `o.$typePar`: Returns the type parameter tuple from the data type of symbol or expression `o`. If the data type has no type parameter, it results to `null`.

Built-in functions for aggregating values

- `sum(a)`: Calculates a sum over all values of the argument array.
  
  An operation is performed by the operator +, depending on the data type of the operands.
- `max(a)`, `min(a)`: Gives the maximum or the minimum value of the values in the argument array. All values in the array must be numeric or interval. If a value is interval, its upper (max) or lower (min) bound is used.
- `max`, `min`: These function names are also used for the objective sense at the end of an objective function.
- `and(a)`, `or(a)`: All values of the argument array are combined by logical and or logical or. All values must be either convertible to `bin`, or be a formula with boolean value.

Built-in functions for output

- `echo(a)`: Console output of the argument value. If the argument is an array, the values are separated by space.
- `error(s)`: Outputs an error message with the argument string and ends execution.
- `format(f,u,... )`: Creates a formatted string from the values of the arguments `u`,..., using the format string `f`. This is done by the C function sprintf, see its documentation for the format string.

Built-in functions for sets and arrays

- `len(s)`: Argument can be a set, a string, or an array of set or string values. Gives the count of elements in the set (`inf` for an infinite set) or the count of characters in the string. If the argument is an array, it is done for every element of the array and gives the results also as an array.
- `rank(s)`: Returns the rank of the argument value. For a set of tuples with different ranks the result is an interval. For values other than tuple or set the result is ever 1. If the argument is an array, it is done for every element of the array and gives the results also as an array.
- `defset(a)`: Returns the definition set of array `a`
- `validset(a)`: Returns the set of all index tuples of array `a`, for which a value exists in the array (i.e. for which the value is not `invalid`)
  
  If the array contains only valid values, then `validset` results the same as `defset`.
- `valid(a)`: Checks if all elements of the array are valid. Equivalent to `validset(a)==defset(a)`
- `def(a)`: Counts the elements of the array. Equivalent to `len(defset(a))`
- `count(a)`: Counts the valid elements of the array. Equivalent to `len(validset(a))`
- `array(s)`: Argument can be a set or a tuple. Returns an array of the elements of the set or the parts of the tuple.
  
  e.g. with tuple: `array([1..2, 1])` returns `(1..2, 1)`
  
  e.g. with set: `array(set([1..2, 1]))` returns `([1,1], [2,1])`

Built-in mathematical functions

- `dim(a)`: Gives the first part of the last tuple of the definition set of the argument array. For instance if `a` has the definition set `[1..3, 1..5]`, then `dim(a)` returns 3, and `dim(a[1,])` returns 5.
- `div(c,d)`, `mod(c,d)`: Integer division or remainder of integer division. Both arguments must be scalar integer numbers.
- `srand(x)`: Initialisation of a pseudo-random number generator using the argument `x`. The argument must be a scalar number and is converted to int. Returns the value of the argument x.
- `rand(x)`: Returns an integer random number in the range 0\<= rand \< x. The argument must be a scalar number and is converted to int.
- `sqrt(x)`: Square root function: The argument must be a scalar number and is converted to real.
- `exp(x)`: Exp function: The argument must be a scalar number and is converted to real.
- `ln(x)`: Natural logarithm: The argument must be a scalar number and is converted to real.
- `lg(x)`: Common logarithm: The argument must be a scalar number and is converted to real.
- `ld(x)`: Logarithm to the basis 2: The argument must be a scalar number and is converted to real.
- `sin(x)`: Sine function measured in radians: The argument must be a scalar number and is converted to real.
- `cos(x)`: Cosine function measured in radians: The argument must be a scalar number and is converted to real.
- `tan(x)`: Tangent function measured in radians: The argument must be a scalar number and is converted to real.
- `acos(x)`: Arc cosine function measured in radians: The argument must be a scalar number and is converted to real.
- `asin(x)`: Arc sine function measured in radians: The argument must be a scalar number and is converted to real.
- `atan(x)`: Arc tangent function measured in radians: The argument must be a scalar number and is converted to real.
- `sinh(x)`: Hyperbolic sine function: The argument must be a scalar number and is converted to real.
- `cosh(x)`: Hyperbolic cosine function: The argument must be a scalar number and is converted to real.
- `tanh(x)`: Hyperbolic tangent function: The argument must be a scalar number and is converted to real.
- `abs(x)`: Absolute value: The argument must be a scalar number.
- `ceil(x)`: Smallest integer value greater than or equal to a given value. The argument must be a scalar number.
- `floor(x)`: Largest integer value less than or equal to a given value. The argument must be a scalar number.
- `round(x)`: Simple round: The argument must be a scalar number.

Class support

- `class`: Namespace for related functions
- `class.construct(f,a)`: Constructs a new object of the class, using the class constructor function `f`, which is given `a` as argument.
- `class.runat(c,f,a)`: Calls the function `f` with argument `a`, with `$this` within the function set to the container `c`.
- `class.copy(c)`: Creates a copy of the container `c`, by assignments all of its elements to the new container.
- `class.refcopy(c)`: Like `class.copy`, but all assignments of the elements are made using `ref`.
- `class.finalize(c)`: Marks the container `c` as final, which prohibits the creation of new elements in the container.
- `c.as_string`: If an element `as_string` is defined in the container `c`, then it is called as function when the container is converted to a string, for instance in `echo(c);`
- `c.as_var`: If an element `as_var` is defined in the container `c`, then it is called as function when the container is converted to decision variables, for instance by using it within a `var` section.
- `c.as_obj`: If an element `as_obj` is defined in the container `c`, then it is called as function when the container is converted to an objective function, for instance by using it within a `obj` section.
- `c.as_con`: If an element `as_con` is defined in the container `c`, then it is called as function when the container is converted to constraints, for instance by using it within a `con` section.

SOS support

- `sos`: Namespace for related functions
- `sos.sos1()`: Constructs an object for one new SOS. Returns the container object representing the SOS. Decision Variables must be added subsequently to this object by member function `add`.
- `sos.sos1(v1,v2,... )`: Constructs an object for one new SOS over the given decision variables. Returns the container object representing the SOS.
- `sos.sos1(ds,tp)`: Construct an object for one new SOS with new created decision variables. An array of decision variables with definition set `ds` is created, all having the data type `tp`. Returns the container object representing the SOS.
- `sos.sos2()`, `sos.sos2(v1,v2,... )`, `sos.sos2(ds,tp)`: Same constructing functions for SOS2
- `c.name(s)`: Assigns the name `s` to the SOS object `c`.
- `c.add(v1,v2,... )`: Adds the given decision variables to the SOS object `c`.
- `c.ord()`: Gives the internal number of the SOS object `c`.
- `c.as_var()`: Gives the decision variables belonging to SOS object `c`. Implicitly called if the SOS object is used within a `var` section.
