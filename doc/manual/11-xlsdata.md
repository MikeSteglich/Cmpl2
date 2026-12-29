# CmplXlsData

With CmplXlsData, a model reads its sets and parameters from an Excel file, and the results of the optimisation are written into the same file. CMPL reads and writes the Excel file (`.xlsx`) itself. Microsoft Excel does not have to be installed, and the feature is available on Windows, macOS and Linux.

- The Excel file must not be open in Excel while the model is solved. Open it again afterwards to see the results.
- If a cell contains a formula, CMPL uses the result that is stored in the file. CMPL does not calculate formulas. Formulas which refer to the results of the optimisation are recalculated when the file is opened in Excel.
- Everything else in the Excel file, such as formats and other sheets, remains unchanged. Cells to which results are written must not contain formulas.

## CmplXlsData in the CMPL header

The header line `%xlsdata` names the CmplXlsData file and the sets and parameters which are to be read. The CmplXlsData file in turn names the Excel file and the cell ranges.

```text
%xlsdata [filename] [: element1, element2, ...]
```

The syntax is the same as for [`%data`](10-cmpldata.md#cmpldata-in-the-cmpl-header). Without a file name, `<model>.xdat` is used. `%xlsdata` alone reads all sets and parameters that are defined in this file.

## File format

A CmplXlsData file is a plain text file with the three sections `source`, `input` and `output`. The name of a section stands alone on its line. Every entry has to be on one line.

```text
# text                                             # comment

source
file < excelFileName >
sheet < sheetName >                                # optional

input
name < cell >                                      # scalar parameter
name set[[rank]] < range >                         # set
name[set1, set2, ...] < range >                    # parameter array

output
name.attribute < cell >                            # single variable or constraint
name[set1, set2, ...].attribute < range >          # array of variables or constraints
information < cell >                               # information about the solution
```

Section names can also start with `@` and entries with `%`, as it was necessary in earlier versions of CMPL. Both forms can be mixed.

### Source

- `file`: Name of the Excel file. The name can contain spaces, but it is not enclosed in double quotes.
- `sheet`: Name of the sheet to which the cells refer. Without this entry, the first sheet is used.

In every entry of the sections `input` and `output`, another sheet can be specified as in Excel, for example `a < Capacities!B2 >` or `a < 'Sheet 2'!B2:B7 >`.

### Input

- **Scalar parameter:** The parameter is assigned the string or number in the cell.
- **Set:** The set is assigned the entries in the cell range. For a set of n-tuples with n > 1, the rank is specified in square brackets, and the range must have n columns. The entries have to be integers or strings without whitespace, and no entry may occur twice.
- **Parameter array:** The name is followed by the sets over which the array is defined. The sets have to be defined before. The number of cells has to match the number of elements, and none of the cells may be empty. The cells are read row by row. For an array over two sets, the first set therefore belongs to the rows and the second one to the columns.

### Output

These attributes are available for variables and constraints. Upper and lower case letters are distinguished.

| Attribute | Meaning |
|---|---|
| `activity` | Value of the variable or of the left-hand side of the constraint |
| `type` | Variables: `C` (real), `I` (integer), `B` (binary). Constraints: `L` (≤), `G` (≥), `E` (=) |
| `lowerBound`, `upperBound` | Bounds. An infinite bound is written as `inf` or `-inf`. |
| `marginal` | Reduced costs of a variable or shadow price of a constraint |
| `name` | Name of the variable or constraint |

An array can only be written as a whole. A single element of an array cannot be accessed.

The following information about the solution can be written to a cell:

| Entry | Meaning |
|---|---|
| `objName` | Name of the objective function |
| `objSense` | Objective sense |
| `objValue` | Objective function value |
| `objStatus` | Status of the solution |
| `nrOfVars` | Number of variables |
| `nrOfCons` | Number of constraints |
| `solver` | Name of the solver |
| `solverMsg` | Message of the solver |

## Example

The quantities of three products are to be determined in order to maximise the total profit contribution. The capacities of the two machines are 15 and 20 hours.

$$
\begin{aligned}
& 1 \cdot x_1 + 2 \cdot x_2 + 3 \cdot x_3 && \rightarrow \max! \\
& \text{s.t.} \\
& 5.6 \cdot x_1 + 7.7 \cdot x_2 + 10.5 \cdot x_3 && \leq 15 \\
& 9.8 \cdot x_1 + 4.2 \cdot x_2 + 11.1 \cdot x_3 && \leq 20 \\
& x_j && \geq 0; \quad j \in \{1,2,3\}
\end{aligned}
$$

The data are in the sheet `ProdProg` of the Excel file [ExampleData.xlsx](files/ExampleData.xlsx):

| | C | D | E | F | G |
|---:|---|---:|---:|---:|---:|
| **13** | | P1 | P2 | P3 | |
| **14** | profit contribution | 1 | 2 | 3 | capacity |
| **15** | | | | | |
| **16** | M1 | 5.6 | 7.7 | 10.5 | 15 |
| **17** | M2 | 9.8 | 4.2 | 11.1 | 20 |

The first line of the CMPL file names the CmplXlsData file and the sets and parameters to be read:

```cmpl file=prodProg.cmpl objective=4.285714285714286
%xlsdata prodProg.xdat : P set, M set, c[P], b[M], A[M,P]

var:
    x[P]: real;
    z: real;

obj:
    z -> max;

con:
    profit: c^T * x = z;
    machine: A * x <= b;
```

In addition to the production quantities `x`, a variable `z` is defined, which is equal to the profit contribution and is maximised. The constraint `machine` contains the capacities of the two machines.

The CmplXlsData file `prodProg.xdat` starts with the Excel file and the sheet. The input section defines the set of the products `P` and the set of the machines `M`, and then the parameter arrays over these sets. The output section contains the cells for the results.

```text file=prodProg.xdat
source
file < ExampleData.xlsx >
sheet < ProdProg >

input
P set < D13:F13 >
M set < C16:C17 >

c[P] < D14:F14 >
A[M,P] < D16:F17 >
b[M] < G16:G17 >

output
# variables
x[P].activity < D18:F18 >
x[P].marginal < D19:F19 >
z.activity < D34 >

# constraints
machine[M].activity < I16:I17 >
machine[M].marginal < J16:J17 >

# information about the solution
objValue < D26 >
objSense < D27 >
objStatus < D28 >
nrOfVars < D29 >
nrOfCons < D30 >
solver < D31 >
```

After `cmpl prodProg.cmpl`, the Excel file contains these results:

| | C | D | E | F | G | I | J |
|---:|---|---:|---:|---:|---:|---:|---:|
| **13** | | P1 | P2 | P3 | | | |
| **14** | profit contribution | 1 | 2 | 3 | capacity | activity | marginal |
| **15** | | | | | | | |
| **16** | M1 | 5.6 | 7.7 | 10.5 | 15 | 15 | 0.286 |
| **17** | M2 | 9.8 | 4.2 | 11.1 | 20 | 15.857 | 0 |
| **18** | activity | 0 | 0 | 1.429 | | | |
| **19** | marginal | -0.6 | -0.2 | 0 | | | |

| | C | D |
|---:|---|---:|
| **26** | objective value | 4.286 |
| **27** | objective sense | max |
| **28** | status | OPTIMAL |
| **29** | variables | 4 |
| **30** | constraints | 3 |
| **31** | solver | HIGHS |
| **34** | z | 4.286 |

The values are rounded in this table. The Excel file contains them with about 14 significant digits.
