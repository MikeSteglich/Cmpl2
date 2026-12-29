# CmplData

## CmplData in CMPL Header

CmplData is used to separate model and data in CMPL. The command line option data is used for this purpose. The arguments of this command line option define parameters and sets for CMPL, whose concrete values are read from a CmplData file. It makes sense to use this command line option in the CMPL header, but of course it can also be used on the command line itself.

Usage CMPL header for defining external data:

```text
    %data [filename] : [set1 set[[rank]]] [, set2 set[[rank]] , ... ]
    %data [filename] : [param1] [, param2 , ... ]
    %data [filename] : [paramarray1[set]] [, paramarray2[set] , ... ]
```

- `filename`: File name of the CmplData file
  
  If the file name contains white spaces the name must be enclosed in double quotes.
  
  If `filename` is not specified the generic name `modelname`.cdat will be used, where `modelname`.cmpl is the name of the cmpl file.
- `[set1 set[[rank]]][,set2 set[[rank]], ...]`: Specifies a set with the name `set1` and the rank `rank`
  
  Specification of the rank is optional. If specified, then it must match the rank within the CmplData file.
  
  For more than one set the sets are to be separated by commas.
- `[param1] [, param2 , ... ]`: Specifies a scalar parameter
  
  If more than one parameters are to be specified then the parameters are to be separated by commas.
- `[paramarray1[set]][,paramarray2[set],...]`: Specifies a parameter array and the set over which the array is defined
  
  For more than one parameter array the entries are to be separated by commas.

The easiest form to specify an external data is `%data`. In this case a generic filename `modelname`.cdat will be used and all sets and parameters that are defined in this file will be read.

If parameters and sets are specified in `%data`, then all definitions of the parameters and sets can be mixed with another. But a set must be specified before it is used in a definition of a parameter array.

Any number of CMPL header lines can be specified, both for the same data file and for any number of other data files.

Examples:

| CMPL | Meaning |
|---|---|
| `%data myProblem.cdat: n set, a[n]` | Reads the set n and the vector a which is defined over the set n from the file myProblem.cdat |
| `%data myProblem.cdat` | Reads all parameters and sets that are defined in the file myProblem.cdat |
| `%data : n set[1], a[n]` | Reads (assuming a CMPL model name myproblem2.cmpl) the 1-tuple set n and the vector a which is defined over n from myProblem2.cdat. |
| `%data` | Assuming a CMPL model name myproblem2.cmpl all sets and parameters are to be read from myProblem2.cdat. |
| `%data : routes set[2],costs[routes]` | Assuming a CMPL model name myproblem.cmpl the 2-tuple set routes and the matrix costs defined over routes are to be read from myProblem.cdat. |

If data is used as a command line option directly on the command line, the corresponding definitions including the file name can be specified altogether as a single argument string in double quotes. Even then, this command line option can be used as often as desired.

## CmplData file format

A CmplData file is a plain text file that contains the definition of parameters and sets with their values in a specific syntax. The parameters and sets can be read into a CMPL model by using the command line option `data`, for instance by using it in CMPL header.

Usage:

```text
 %name < numberOrString >                                # scalar parameter

 %name set[[rank]] < setExpression >            # set definition

 %name [set] [= default] [indices] < listOfNumbersOrStrings >
                                                                        # parameter array
 #text                                                                # comments
```

Excluding comments each CmplData definition starts with %.

- `%name < numberOrString >`: A scalar parameter name is assigned a single string or number.
- `%name set[[rank]] < setExpression >`: Definition of an `n`-tuple set
  
  A set definition starts with the `name` followed by the keyword set. For `n`-tuple sets with `n`>1 the rank of the set is to be specified enclosed by square brackets.
  
  For enumeration sets the entries of the sets are separated by white spaces and imbedded in angle brackets. It is also possible to define algorithmic sets in normal CMPL syntax.
- `%name [set] [= default] [indices]           < listOfNumbersOrStrings >`: Definition of a parameter array
  
  The specification of a parameter array starts with the name followed by one or more sets, over which the array is defined. If more than one set is used then the sets have to be separated by commas.
  
  The set or sets have to be defined before the parameter definition.
  
  If the data entries are specified by their indices (keyword `indices`) then a default value can be defined.
  
  The data entries can be strings or numbers and have to be separated by white spaces and imbedded in angle brackets.
  
  If the data entries are specified by their indices then each data entry has to start with the indices followed by the value and separated by white spaces. A thousand separator is not to be used.
  
  For real numbers, the decimal separator is always a dot, regardless of the language used by the operating system.
  
  If not so then the order of the elements are given by the natural order of the set or sets.

Examples:

```text
%a < 10 >
```

Defines a scalar parameter a and assigns the number 10.

```text
%s set < 0..6 >
```

s is assigned $s\in\left( {0,1,\ldots,6} \right)$

```text
%s set < 10(-2)4 >
```

s is assigned $s\in(10,8,6,4)$

```text
%prod set < bike1 bike2 >
%prod set < "bike 1"  "bike 2" >
```

1-tuple enumeration set of strings

```text
%a set< 1 a  3  b 5 c >
%x[a] < 10 20 30 40 50 60 >
```

1-tuple enumeration set of strings and integers

vector x identified by the set a is assigned an integer vector

```cmpl
%data : a set, x[a]

echo( x[1] );
echo( x["a"] );
{ ordered @i in a: echo( x[i] ); }
```

reads the set a and the vector x into a CMPL model

The following user messages are displayed:

10

20

10 20 30 40 50 60

```text
%n set < 1..3 >

%a[n,n] = 0 indices <     1 1 1
                                        2 2 1
                                        3 3 1 >

%a[n,n] < 1 0 0
          0 1 0
          0 0 1 >
```

Defines a 3x3 identity matrix

Alternative formulation

```text
%x set < 1..2 >
%y set < 1..2 >
%z set < 1..2 >

%cube[x,y,z] < 1 2 3 4 5 6 7 8 >
```

Definition of a data cube with the dimension x,y,z

$$
\begin{array}{l} {xyz\mathit{value}} \\ {111\qquad 1} \\ {112\qquad 2} \\ {121\qquad 3} \\ {122\qquad 4} \\ {211\qquad 5} \\ {212\qquad 6} \\ {221\qquad 7} \\ {222\qquad 8} \end{array}
$$

```cmpl
%data : x set, y set, z set, cube[x,y,z]

{ @i in x, @j in y, @k in z:
        echo( i+","+j+","+k+":"+cube[i,j,k] );
}
```

Reads the sets x,y,z and the cube into a CMPL model

The following user messages are displayed:

1,1,1:1

1,1,2:2

1,2,1:3

1,2,2:4

2,1,1:5

2,1,2:6

2,2,1:7

2,2,2:8

```text
%cube[x,y,z] = 0 indices <
    1 1 1 1
    2 2 2 1
 >
```

Defines the following data cube:

$$
\begin{array}{l} {xyz\mathit{value}} \\ {111\qquad 1} \\ {112\qquad 0} \\ {121\qquad 0} \\ {122\qquad 0} \\ {211\qquad 0} \\ {212\qquad 0} \\ {221\qquad 0} \\ {222\qquad 1} \end{array}
$$

```text
%x set[3] <
     1 1 1
    1 1 2
    1 2 1
    1 2 2
    2 1 1
    2 1 2
    2 2 1
    2 2 2
 >

%cube[x] < 1 2 3 4 5 6 7 8 >
```

A cube defined over a 3-tuple set:

$$
\begin{array}{l} {xyz\mathit{value}} \\ {111\qquad 1} \\ {112\qquad 2} \\ {121\qquad 3} \\ {122\qquad 4} \\ {211\qquad 5} \\ {212\qquad 6} \\ {221\qquad 7} \\ {222\qquad 8} \end{array}
$$

```cmpl
%data : x set[3], cube[x]

{ @i in x:     echo( i +":"+cube[i] ); }
```

Reads the 3-tuple set x and the parameter array cube

The following user messages are displayed:

[1, 1, 1]:1

[1, 1, 2]:2

[1, 2, 1]:3

[1, 2, 2]:4

[2, 1, 1]:5

[2, 1, 2]:6

[2, 2, 1]:7

[2, 2, 2]:8

```text
%x set[3] < 1 1 1  1 1 2     1 2 1  1 2 2
2 1 1  2 1 2  2 2 1  2 2 2 >

%cube[x] = 0 indices <     1 1 1 1
                                            2 2 2 1 >
```

Data cube defined over x

$$
\begin{array}{l} {xyz\mathit{value}} \\ {111\qquad 1} \\ {112\qquad 0} \\ {121\qquad 0} \\ {122\qquad 0} \\ {211\qquad 0} \\ {212\qquad 0} \\ {221\qquad 0} \\ {222\qquad 1} \end{array}
$$

```text
%routes set[2] <     p1 c1
                                p1 c2
                                p1 c4
                                p2 c2
                                p2 c3
                                p2 c4
                                p3 c1
                                p3 c3  >
%c[routes]  < 3  2  6  5  2  3  2  4 >
```

Defines a 2-tuple set routes and a matrix c that is defined over routes

```cmpl
%data : routes set[2], c[routes]

{ @i in routes:
    echo( i + " : "+ c[i] );
}
```

Reads the 2-tuple set routes and the matrix c into a CMPL model

The following user messages are displayed:

["p1", "c1"] : 3

["p1", "c2"] : 2

["p1", "c4"] : 6

["p2", "c2"] : 5

["p2", "c3"] : 2

["p2", "c4"] : 3

["p3", "c1"] : 2

["p3", "c3"] : 4
