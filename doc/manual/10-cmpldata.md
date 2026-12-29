# CmplData

A CmplData file contains sets and parameters. It separates the data from the model, so that the same model can be used with different data.

## CmplData in the CMPL header

The header line `%data` names the CmplData file and the sets and parameters which are to be read from it.

```text
%data [filename] [: element1, element2, ...]
```

- `filename`: Name of the CmplData file.
  
  If the file name contains whitespace, it must be enclosed in double quotes. Without a file name, `<model>.cdat` is used, where `<model>.cmpl` is the name of the CMPL file.
- `element`: One of the following entries. Sets and parameters can be mixed, but a set must be specified before it is used for a parameter array.

| Element | Meaning |
|---|---|
| `name` | A scalar parameter |
| `name set` | A set |
| `name set[rank]` | A set of n-tuples. If the rank is specified, it must match the rank in the CmplData file. |
| `name[set1, set2, ...]` | A parameter array and the sets over which it is defined |

The simplest form is `%data` alone. Then all sets and parameters in the file `<model>.cdat` are read.

There can be any number of `%data` lines, for the same data file or for several ones. If no file name is specified, there must be at least one whitespace after the colon.

Examples for a model `myProblem.cmpl`:

| Header line | Meaning |
|---|---|
| `%data` | Reads all sets and parameters from `myProblem.cdat` |
| `%data costs.cdat` | Reads all sets and parameters from `costs.cdat` |
| `%data costs.cdat : n set, a[n]` | Reads the set `n` and the vector `a`, which is defined over the set `n`, from `costs.cdat` |
| `%data : n set[1], a[n]` | Reads the 1-tuple set `n` and the vector `a` from `myProblem.cdat` |
| `%data : routes set[2], costs[routes]` | Reads the 2-tuple set `routes` and the matrix `costs`, which is defined over `routes`, from `myProblem.cdat` |

The option can also be used on the command line. The file name and the elements are then one argument in double quotes:

```text
cmpl myProblem.cmpl -data "costs.cdat : n set, a[n]"
```

## File format

A CmplData file is a plain text file with these entries:

```text
name < numberOrString >                            # scalar parameter
name set[[rank]] < setExpression >                 # set
name[set1, set2, ...] < listOfValues >             # parameter array
name[set1, set2, ...] = default indices < list >   # parameter array with indices
# text                                             # comment
```

An entry can also start with `%`, as it was necessary in earlier versions of CMPL. Both forms can be mixed in one file.

- **Scalar parameter:** The parameter is assigned a single string or number.
- **Set:** The name is followed by the keyword `set`. For sets of n-tuples with n > 1, the rank is specified in square brackets.
  
  The entries are separated by whitespace. A set of integers can also be written as an algorithmic set in CMPL syntax, for instance `1..6` or `10(-2)4`.
- **Parameter array:** The name is followed by the sets over which the array is defined, separated by commas. The sets have to be defined before the array.
  
  The values are numbers or strings, separated by whitespace. They have to be in the natural order of the sets.
- **Parameter array with indices:** With the keyword `indices`, every value is preceded by its indices. The order of the entries is then arbitrary, and a default value can be specified for the elements that are not listed.

Strings that contain whitespace have to be enclosed in double quotes. The decimal separator is always a dot, regardless of the language of the operating system. Thousands separators are not allowed.

## Examples

### Scalar parameters and sets

```text
a < 10 >
s set < 0..6 >
t set < 10(-2)4 >
products set < bike1 bike2 >
colours set < "dark blue"  "light grey" >
```

`a` is a scalar parameter with the value 10. The set `s` contains the integers from 0 to 6 and the set `t` the integers 10, 8, 6 and 4. `products` and `colours` are sets of strings.

### Vector over a set

The set `a` consists of integers and strings. The vector `x` is defined over it.

```cdat file=vector.cdat
a set < 1 a 3 b 5 c >
x[a] < 10 20 30 40 50 60 >
```

```cmpl file=vector.cmpl
%data : a set, x[a]
par:
    echo( x[1] );
    echo( x["a"] );
    { ordered @i in a: echo( i + ": " + x[i] ); }
```

The model outputs:

```text
10
20
1: 10
a: 20
3: 30
b: 40
5: 50
c: 60
```

### Matrix with a default value

```text
n set < 1..3 >

a[n,n] = 0 indices < 1 1 1
                     2 2 1
                     3 3 1 >
```

defines a 3x3 identity matrix. This is equivalent to

```text
a[n,n] < 1 0 0
         0 1 0
         0 0 1 >
```

### Data cube

```cdat file=cube.cdat
x set < 1..2 >
y set < 1..2 >
z set < 1..2 >

cube[x,y,z] < 1 2 3 4 5 6 7 8 >
```

The last index changes fastest:

| x | y | z | value |
|---:|---:|---:|---:|
| 1 | 1 | 1 | 1 |
| 1 | 1 | 2 | 2 |
| 1 | 2 | 1 | 3 |
| 1 | 2 | 2 | 4 |
| 2 | 1 | 1 | 5 |
| 2 | 1 | 2 | 6 |
| 2 | 2 | 1 | 7 |
| 2 | 2 | 2 | 8 |

```cmpl file=cube.cmpl
%data : x set, y set, z set, cube[x,y,z]
par:
    { ordered @i in x, @j in y, @k in z:
        echo( i + "," + j + "," + k + ": " + cube[i,j,k] ); }
```

If only a few values are not equal to zero, the entry with indices is shorter:

```text
cube[x,y,z] = 0 indices < 1 1 1 1
                          2 2 2 1 >
```

The same cube can be defined over a set of 3-tuples:

```text
x set[3] < 1 1 1
           1 1 2
           1 2 1
           1 2 2
           2 1 1
           2 1 2
           2 2 1
           2 2 2 >

cube[x] < 1 2 3 4 5 6 7 8 >
```

### Sparse matrix over a set of 2-tuples

The set `routes` contains the possible combinations of plants and customers. The matrix `c` only has values for these routes.

```cdat file=routes.cdat
routes set[2] < p1 c1
                p1 c2
                p1 c4
                p2 c2
                p2 c3
                p2 c4
                p3 c1
                p3 c3 >

c[routes] < 3 2 6 5 2 3 2 4 >
```

```cmpl file=routes.cmpl
%data : routes set[2], c[routes]
par:
    { ordered @i in routes: echo( i + ": " + c[i] ); }
```

The model outputs:

```text
["p1", "c1"]: 3
["p1", "c2"]: 2
["p1", "c4"]: 6
["p2", "c2"]: 5
["p2", "c3"]: 2
["p2", "c4"]: 3
["p3", "c1"]: 2
["p3", "c3"]: 4
```
