# Data types, sets and arrays

## Data types

Objects in CMPL have a data type in addition to the object type. There are simple data types (consisting of exactly one element) and composite data types (consisting of several objects, each of which has its own data type).

Almost all data types are only permitted for parameter objects. Some data types can be used for variables. Objective functions and constraints implicitly always have the data type real. In most cases, the data type only has to be explicitly specified for variables, for parameters it results automatically from the type of the assigned expression.

Simple data types usable also for variables:

- `real`:
  - floating point number (internally the C data type `double`)
  - literal value consists of digits, decimal point and optional exponent
- `int`, `integer`:
  - integer number (internally the C data type `long`)
  - literal value consists only of digits
- `bin`, `binary`:
  - integer value which can only be 0 or 1
  - also usable as boolean value
  - literal values are `true` (value 1) and `false` (value 0)

Other important simple data types:

- `string`:
  - character string
  - literal value is enclosed in double quotes

Composite data types:

- `interval`:
  - Interval between two numeric values
  - If the lower or the upper bound is omitted, then the interval is unbounded on this side.
- `tuple`:
  - Tuple of an arbitrary number of elements (also no element) with any data type.
  - A special kind of tuple is an index tuple, which consists only of elements of the data types `int` and `string`.
- `set`: Set of an arbitrary number of elements (also no element), all elements must be index tuples.
- `formula`:
  - An expression of parameters and decision variables
  - Note that a formula is not a constraint, but an appropriate formula can be converted into a constraint.
- `container`: A value that contains other symbols (similar to struct or class in C)

As far as is reasonably possible, expressions of one data type can be converted into another data type. Such a data type cast has the form of a function call, where the data type name is used as the function name.

Some types can be further restricted by type parameters. Such type parameters are specified in the form of a tuple after the type name. The most important use is to restrict the range of validity for a decision variable.

Examples (within a `var:` section):

| CMPL | Meaning |
|---|---|
| `x: real;` | Defines x as a real decision variable with default range ($x\geq 0$). |
| `x: real[0..100];` | Defines x as a real decision variable $0\leq x\leq 100$. |
| `x: real[..];` | Defines x as a real decision variable with no ranges. |
| `y: integer[1..];` | Defines y as an integer decision variable $y\geq 1$. |
| `z: binary;` | Defines z as an integer decision variable $z\in\{ 0,1\}$. |

## Sets

A set is a collection of indices. Every element within a set is an n-tuple (n entries) of integers or strings, where n is called the rank of the tuple. A tuple is constructed by the `[ ... ]` operator. For 1-tuples, a single integer or string is converted where a tuple is expected.

Usage:

- `[ entry-1 [, entry-2, ... , entry-n]  ]`: Construction of an n-tuple.  
  The resulting tuple is an index tuple, if all entries are `int` or `string`.

There are two special tuples:

- `[null]`: 0-tuple. This special index tuple is the only tuple with rank 0.  
  It can be an element of a set like any other index tuple.
- `[]`: Empty tuple. Note that this is *not* the 0-tuple, it is not even an index tuple.  
  Because it is not an index tuple, it cannot be an element of a set. But it can be converted to a set, and then means the full set (the infinite set which contains every possible index tuple).

In addition to the elements they contain, sets in CMPL are also characterised by the order of these elements. This order is relevant in iterations when the keyword `ordered` is used. The order of the elements is determined during the construction of a set.

Set construction:

- `set(tuple1, tuple2, ...)`: Constructs a set from the given index tuples. Instead of index tuples also int or string values are allowed, which will be converted to 1-tuples. The order of the elements is determined during the construction of a set.
  
  e.g.:
  
  `set("a", "b", "c")`  
  `set(1, [1,2], [1,"a"])`
- `set(interval)`: Constructs a set of the 1-tuples of all integer values within the interval. If the interval has no lower or no upper bound, the resulting set will be infinite. The elements are ordered from the lowest to the highest value.
  
  e.g.: `set(1..10)`, `set(0..)`
- `set()`: Empty set (without any element)
- `start(increment)end`: Constructs a set of 1-tuples of integers which starts with `start`, is incremented or decremented in each step by `increment` and ends with the value `end`. The three values must be integers. For the increment the value 0 is not allowed, but it can be negative. If the increment is positive, the elements are ordered from the lowest to the highest. If it is negative, the elements are ordered from the highest to the lowest.
  
  e.g.: `1(1)10` is equal to `set(1..10)`, `10(-3)0` is equal to `set(10, 7, 4, 1)`
- `*tuple`: Constructs a set with only one element. Instead of an index tuple, an int or string value is also allowed, which is converted into a 1-tuple.
- `interval`: If an interval value is used where a set is expected, then the interval is converted to a set.
- `[]`: Empty tuple. If it is used where a set is expected, it means the full set. This is the infinite set containing all possible index tuples.
- `[ ... ]`: If the tuple contains at least one element that is an interval or a set, and if it is used where a set is expected, then the tuple is converted to a set. If the tuple contains elements not suitable for this conversion, an error is generated.
  
  e.g.: `[1..2, 1..2]`, `[set("a","b","c"), 1]`

Infinite sets are important for indexing arrays and for matching operations. They are usually composed with [ ... ]. Important infinite components are:

- `*`: All index tuples of rank 1.
- `/`: Also all index tuples of rank 1, but marks the part to be discarded in the match operation.
- `..`: All 1-tuples that consist of an integer value.
- *(omitted)*: All index tuples of all ranks (also rank 0).

Examples

| CMPL | Meaning |
|---|---|
| `[*]` | Set of all index tuples of rank 1 |
| `[*,*]` | Set of all index tuples of rank 2 |
| `[1,*]` | Set of all index tuples of rank 2 which have 1 as first part |
| `[*,/]` | Set of all index tuples of rank 2, but a match operation returns only the first part of the matching tuples |
| `[1,..]` | Set of all index tuples of rank 2 which have 1 as first part and any integer as second part |
| `[]` | Set of all possible index tuples including the 0-tuple |
| `[*,]` | Set of all index tuples of at least rank 1 (i.e. all possible index tuples except the 0-tuple) |
| `[,1,]` | Set of all index tuples of all ranks which have a 1 at an arbitrary position. Because `[]` contains the 0-tuple, the 1 can also be at the first or the last position. |

The most important operations and functions for sets are:

- `t in s`: Checks whether an the index tuple `t` is an element of the set `s`, the result is a binary value.  
  (Also used for iterating over all index tuples within `s`.)
  
  e.g.:
  
  `3 in 1..10` results in `true`  
  `[1,1] in [1,*]` results in `true`  
  `[1,1] in [*]` results in `false`
- `s1 *> s2`: Match operation. Builds the intersection between the two sets and then removes from the tuples of the result set the parts that correspond to those parts of `s2` which are not a set or are marked with `/`.  
  e.g.:  
  `s1 *> [1,*]` Finds all 2-tuples in s1 with the first entry equal to 1 and returns a set only consisting of the second entries of the tuples found.  
  `s1 *> [*1,*]` Finds all 2-tuples in s1 with the first entry equal to 1 and returns this set of tuples. (The first part is included, because `*1` is a set.)  
  `s1 *> [*,/]` Finds all 2-tuples in s1, and returns a set only consisting of the first parts of the tuples found.
- `len(s)`: Returns the count of elements within the set `s`. If `s` is an infinite set, the result is the special value `inf`.
- `rank(s)`: Returns the rank of set `s`. If all tuples within `s` have the same rank, the result is this rank. Otherwise the result is an interval from the minimum rank to the maximum rank of the tuples.
  
  The result for the empty set is 1.

Union, intersection and difference

- `s1 + s2`: Union, all index tuples that are in `s1` or in `s2`
- `s1 * s2`: Intersection, all index tuples that are in both sets. One of the two sets can be infinite.
- `s1 - s2`: Difference, all index tuples of `s1` that are not in `s2`. The set `s2` can be infinite.

The assignment operators `+=`, `*=` and `-=` can also be used with sets. A user-defined order of the elements is not preserved in the result. A single element can be written as a tuple, for example `s - [2]`.

Examples for `a := set(1, 3, 5, 7);`, `s := set("a", "b", "c");` and `m := set([1..3, 1..3]);`

| CMPL | Elements of the result |
|---|---|
| `a + set(2)` | 1, 2, 3, 5, 7 |
| `a * set(3, 4, 5)` | 3, 5 |
| `a - set(3, 4, 5)` | 1, 7 |
| `a - [3]` | 1, 5, 7 |
| `s - set("b")` | "a", "c" |
| `set(1..10) * 2(2)20` | 2, 4, 6, 8, 10 |
| `m * [1,*]` | [1,1], [1,2], [1,3] |
| `m - [*,2..3]` | [1,1], [2,1], [3,1] |
| `m - [2,2]` | all tuples of `m` except [2,2] |

Comparison of sets

`s1 = s2` and `s1 == s2` are `true` if both sets contain the same index tuples. `s1 <> s2` and `s1 != s2` are the negation. The order of the elements has no influence. A range such as `1..3` can also be compared with a set.

Other comparison operators such as `<` or `<=` are not possible for sets and lead to an error. If one side is not a set but, for example, a number, `=` leads to an error, while `==` results in `false`.

Examples for `a := set(1, 2, 3);`

| CMPL | Result |
|---|---|
| `a = set(3, 2, 1)` | `true` |
| `a = 1..3` | `true` |
| `a <> set(1, 2)` | `true` |
| `a == 2` | `false` |
| `[1,2] == [1,2]` | `true` |

## Arrays

All data in CMPL is organised as an array. Indices of an array are index tuples. The set of all index tuples that are indices in a given array represent the definition set of the array.

Scalar values can be considered as an array with one element whose index is the 0-tuple.

An array is constructed by `( ... )`. If it contains a separating comma, the corresponding definition set is `set(1..n)`, where n is the number of specified elements. A comma can also be placed after the last element. If there is no comma, the created array has the set with the 0-tuple as its definition set. In this case, the brackets therefore act like simple arithmetic brackets.

Examples

| CMPL | Meaning |
|---|---|
| `(0.5, 1, 2, 3.3, 5.5)` | Array of 5 numbers.<br>Definition set is: `set(1..5)` |
| `(3)` | Array with only one element.<br>Definition set is: `set([null])` |
| `(3,)` | Also array with only one element.<br>Definition set is: `set(1)` |
| `(4,,7)` | Array of two numbers.<br>Definition set is: `set(1,3)` |
| `()` | Empty array (with no element).<br>Definition set is: `set()` |
| `null` | Also an empty array |

In addition to numbers, elements in an array can also be data objects of any type, i.e. tuples, sets, decision variables or constraints. It is also possible to mix data objects of different types within an array.

Arrays themselves, however, cannot be elements in another array. Instead, in a nested array construction, the arrays are combined into an entire array with the corresponding definition set.

Examples

| CMPL | Meaning |
|---|---|
| `((1, 2), (3, 4))` | Array of four numbers.<br>Definition set is: `set([1,1], [1,2], [2,1], [2,2])`<br>which is equivalent to: `set([1..2, 1..2])` |
| `((3))` | Array with only one element.<br>Definition set is: `set([null, null])`<br>which is equivalent to: `set([null])` |
| `(1, (2, (3, 4)))` | Array of 4 numbers.<br>Definition set is: `set([1], [2,1], [2,2,1], [2,2,2])` |

The individual elements of an array and partial arrays can be accessed with indexing. To do this, a tuple must be specified directly after the name of the array. This tuple must either be an index tuple or the tuple used for indexing must be convertible into a set.

In the first case, the single element to be retrieved from the array is the one belonging to this index tuple. If the definition set of the array does not contain the specified index tuple, an error occurs.

In the second case, a partial array is retrieved. To do this, a matching operation is internally performed with the definition set of the array as the first operand and the set specified as the tuple as the second operand. The result is an array of the elements of the matching index tuple, with the set resulting from the match operation as the definition set. If the match operation results in the empty set, this is not an error, but the result is an empty array.

Examples

The examples use these arrays:

```cmpl
a := ((11, 12), (13, 14));
b := (21, (22, (23, 24)));
c := 31;
```

The following table shows the results of indexing them. A dash means that an error occurs, because there is no element with this index tuple.

| Index | `a` | `b` | `c` |
|---|---|---|---|
| `[1]` | – | `21` | – |
| `[2,1]` | `13` | `22` | – |
| `[null]` | – | – | `31` |
| `[]` | array `a` itself | array `b` itself | array `c` itself |
| `[2,]` | `(13, 14)` | `(22, (23, 24))` | empty array |
| `[2,1..]` | `(13, 14)` | `22` with definition set `set(1)` | empty array |
| `[*2,]` | `(13, 14)` with definition set `[*2, 1..2]` | `(22, (23, 24))` with the indices `[2,1]`, `[2,2,1]` and `[2,2,2]` | empty array |

Indexing has a slightly different meaning when it is applied to the left-hand side of an assignment. Then the indexing determines which elements of the array are assigned values. If an element under the corresponding index tuple does not yet exist in the array, it is added.

Examples

```cmpl
a := (11, 12, 13);
```

No left hand side indexation.  
The specified array is assigned, and all previous content of `a` is overwritten.

```cmpl
a[] := (11, 12, 13);
```

Indexation with the full set.  
The given array is assigned, and inserts or overwrites the elements with index tuples `[1], [2], [3]`.  
All other elements of `a` remain unchanged.

```cmpl
a[4] := 14;
```

The element with index tuple `[4]` is inserted or overwritten.  
All other elements of `a` remain unchanged.

```cmpl
p := set("str1","str2");
a[p] := (1, 2);
```

Assigns `a["str1"] := 1` and `a["str2"] := 2`.

```cmpl
a[4] := (14, 15);
```

Error because an attempt is made to assign an array to a single element.

```cmpl
a[4..] := (14, 15);
```

Assigns `a[4] := 14` and `a[5] := 15`.

```cmpl
a[4, 1..] := (14, 15);
```

Assigns `a[4,1] := 14` and `a[4,2] := 15`.

## Special values

There are some special values in CMPL:

- `inf`: Infinite value of data type `real`  
  Can be used in interval construction, e.g. `-inf..inf`.
  
  Can be used in numeric expressions, e.g. `inf + 1` results in `inf`
- `invalid`: Is not a real value, but a marker for a non existing value.
  
  Can be used in assignment and in array construction.
  
  e.g. `(1,invalid,2)` is an array with 3 elements and definition set `set(1, 2, 3)`, in which the second element has not a value yet.
  
  A value can be checked with the function `valid` for validity.
- `null`: Empty array which has special semantics in certain contexts:
  
  - Array construction:  
    Marks a non existing element.  
    Note that this is different from an existing element with no value (marked with `invalid`)  
    e.g. `(1,null,2)` is an array with 2 elements and definition set `set(1, 3)`.
  - Tuple construction:  
    Converted into a 0-tuple. So `[1,null,2]` is equivalent to `[1,2]`.
  - Arithmetic addition:  
    Converted into value 0. So `null+2` results in `2`.  
    (also `invalid+2` results in `2`.)
  - Arithmetic multiplication:  
    Converted into value 1. So `null*2` results in `2`.  
    (also `invalid*2` results in `2`.)
  - String concatenation:
  
    Converted to an empty string. So `null+"abc"` results in `"abc"`.  
    (also `invalid+"abc"` results in `"abc"`.)
- *(omitted)*: An omitted value has special semantics in certain contexts:
  
  - Array construction:  
    Marks a non existing element (equivalent to `null`).
  - Tuple construction:  
    Converted to the full set of all possible index tuples of all ranks.
  - Interval construction:  
    Converted to the infinite value (equivalent to `-inf` (on the left side of operator `..`) or to `inf` (on the right side of `..`))

## Functions and operations for arrays

Important functions and operators for arrays are:

- `defset(a)`: Returns the definition set of array `a`
- `validset(a)`: Returns the set of all index tuples of array `a`, for which a value exists in the array (i.e. for which the value is not `invalid`)
  
  If the array contains only valid values, then `validset` returns the same as `defset`.
- `t of a`: Checks whether an the index tuple `t` is an indexing tuple with a valid value in the array `a`. Equivalent to `t in validset(a)`.
  
  Like `in`, `of` can also be used for iterations.

Arrays can be used as operands in operations:

**Comparisons** (`=`, `>=`, `<=`, `<>`, `>`, `<`)

- One operand is an array, the other a scalar value:  
  Performs the operation for every element of the array and the scalar value. The result is an array with the same definition set as the operand array.  
  e.g.: `(1, 2, 3) >= 2` results in `(false, true, true)`  
  e.g.: if `x` is defined as `var x[3];` then `x >= 0;`  
   is equivalent to `x[1] >= 0; x[2] >= 0; x[3] >= 0;`
- Both operands are arrays:  
  The definition set of both arrays must be equal, otherwise an error occurs. Performs the operation for every pair of elements of the operand arrays with the same indexing tuple.  
  e.g.: `(1, 2, 3) = (1, 2, 3)` results in `(true, true, true)`  
  e.g.: if `x` is defined as `var x[3];` then `x >= (4, 5, 6);`  
   is equivalent to `x[1] >= 4; x[2] >= 5; x[3] >= 6;`

**Arithmetic operations and total equality**

- `+`, `-`:
  - One operand is a non-empty array, the other a scalar value:  
    Performs the operation for every element of the array and the scalar value, the result is an array with the same definition set as the operand array.  
    e.g.: `(1, 2, 3) + 1` results in `(2, 3, 4)`
  - Both operands are arrays:  
    The definition set of both arrays must be equal, otherwise it is an error. It performs the operation for every pair of elements of the operand arrays with the same indexing tuple.  
    e.g.: `(1, 2) + (3, 4)` results in `(4, 6)`
- `*`:
  - One operand is a non-empty array, the other a scalar value:  
    Performs the operation for every element of the array and the scalar value. The result is an array with the same definition set as the operand array.  
    e.g.: `(1, 2, 3) * 2` results in `(2, 4, 6)`
  - First operand is a transposed array of rank 1, second operand is a non-transposed array of rank 1:
  
    The definition set of both arrays must be equal, otherwise it is an error. Performs matrix multiplication of a row vector with a column vector.  
    e.g.: `(1, 2)^T * (3, 4)` results in `11`
  - First operand is a non-transposed array of rank 1, second operand is a transposed array of rank 1:  
    Performs matrix multiplication of a column vector with a row vector.  
    e.g.: `(1, 2) * (3, 4)^T` results in `((3, 4), (6, 8))`
  - First operand is a rectangular array of rank 2, second operand is a non-transposed array of rank 1:  
    The definition set of the second operand must match the second part of the definition set of the first operand, otherwise it is an error.  
    Performs a multiplication of a matrix with a column vector.  
    e.g.: `((1, 2), (3, 4)) * (5, 6)` results in `(17, 39)`
  - First operand is a transposed array of rank 1, second operand is a rectangular array of rank 2:  
    The definition set of the first operand must match the first part of the definition set of the second operand, otherwise it is an error.  
    Performs multiplication of a row vector with a matrix.  
    e.g.: `(1, 2)^T * ((3, 4), (5, 6))` results in `(13, 16)`
  - Both operands are rectangular arrays of rank 2:  
    The second part of the definition set of the first operand must match the first part of the definition set of the second operand, otherwise it is an error.  
    Performs multiplication of a matrix with another matrix.  
    e.g.: `((1, 2), (3, 4)) * ((5, 6), (7, 8))`  
    results in `((19, 22), (43, 50))`
- `==`, `!=`: Both operands can be arbitrary values or arrays. The full operands are checked for equality (or non-equality). The result is either `true` or `false`.
  
  e.g.: `(1, 2, 3) == (1, 2, 3)` results in `true`  
  e.g.: if `x` is defined as `var x[3];` then `x == 0`  
   results in `false` (an array of decision variables is not the same as a numeric 0)
