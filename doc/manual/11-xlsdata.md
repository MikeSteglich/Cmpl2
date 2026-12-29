# XlsData

## CmplXlsData in CMPL Header

CmplXlsData is CMPL's interface for reading sets and parameters from an Excel file and for writing optimisation results to an open Excel file. If the Excel file is not open, CMPL will open it automatically and the results of the optimisation can be seen immediately. Please note, this feature is only available on Windows and macOS if Microsoft Excel is installed on this system. CmplXlsData is implemented with Python3 using the Python for Excel (open-source) library by xlwings (www.xlwings.org).

The command line option xlsdata is used for this purpose. The arguments of this command line option define parameters and sets for CMPL, whose source Excel file and the corresponding cell ranges are specified in a CmplXlsData file. It makes sense to use this command line option in the CMPL header, but of course it can also be used on the command line itself.

Usage CMPL header for defining external data:

```text
    %xlsdata [filename] : [set1 set[[rank]]] [, set2 set[[rank]] , ... ]
    %xlsdata [filename] : [param1] [, param2 , ... ]
    %xlsdata [filename] : [paramarray1[set]] [, paramarray2[set] , ... ]
```

- `filename`: File name of the CmplXlsData file
  
  If the file name contains white spaces the name must be enclosed in double quotes.
  
  If `filename` is not specified the generic name `modelname`.xdat will be used, where `modelname`.cmpl is the name of the cmpl file.
- `[set1 set[[rank]]][,set2 set[[rank]], ...]`: Specifies a set with the name `set1` and the rank `rank`
  
  Specification of the rank is optional. If specified, then it must match the rank within the CmplXlsData file.
  
  For more than one set the sets are to be separated by commas.
- `[param1] [, param2 , ... ]`: Specifies a scalar parameter
  
  If more than one parameters are to be specified then the parameters are to be separated by commas.
- `[paramarray1[set]][,paramarray2[set],...]`: Specifies a parameter array and the set over which the array is defined
  
  For more than one parameter array the entries are to be separated by commas.

The easiest form to specify an external data is `%xlsdata`. In this case a generic filename `modelname`.xdat will be used and all sets and parameters that are defined in this file will be read.

If parameters and sets are specified in `%data`, then all definitions of the parameters and sets can be mixed with another. But a set must be specified before it is used in a definition of a parameter array.

Any number of CMPL header lines can be specified, both for the same data file and for any number of other data files.

## CmplXlsData file format

A CmplXlsData file is a plain text file that contains the definition of parameters and sets with the cell addresses of their values in the specified Excel file in a specific syntax. Additionally, the optimisation results to be written to Excel with their cell addresses can be specified in this file. The parameters and sets can be read into a CMPL model by using the command line option `xlsdata`, for instance by using it in CMPL header.

A CmplXlsData file contains usually the three sections @source, @input and @output. The @meta section is intended to specify the Excel file and optionally the sheet to be used to read sets and parameters and to write the optimisation results. If the Excel file is not already open, it will be opened automatically when the CmplXlsData file is accessed. In the @input section, the sets and parameters to be read into the Cmpl model have to be specified with their cell ranges. In contrast to a CmplData file, such a specification can only be specified in one line. The @output section specifies the optimisation result elements to written to the Excel file. This results are displayed directly in the Excel file.

Usage:

```text
 #text                                                                # comments

 @source                                                            # section for specifying the Excel
                                                                          file and the default sheet

 %file < excelFileName >                                 # name of the Excel file
 [%sheet < activeSheetName > ]                        # optional - name of the active                                                                               sheet

 @input                                                                # section for specifying sets and
                                                                         parameters to be read into Cmpl

 %name < cellReference >                                # scalar parameter

 %name set[[rank]] < cellRangeReference >    # set definition

                                                                        # parameter array
 %name [set[,set1, ...]] < cell_range_reference >

 @output                                                            # section for specifying the
                                                                          optimisation results to be written
                                                                          to Excel

                                                                        # singleton variable or constraint
 %name.activity    < cell_reference >
 %name.type < cell_reference >
 %name.lowerBound < cell_reference >
 %name.upperBound < cell_reference >
 %name.marginal < cell_reference >
                                                                     # array of variables or constraints

 %name[set[,set1, ...]].activity    < cell_range_reference >
 %name[set[,set1, ...]].type < cell_range_reference >
 %name[set[,set1, ...]].lowerBound < cell_range_reference >
 %name[set[,set1, ...]].upperBound < cell_range_reference >
 %name[set[,set1, ...]].marginal < cell_range_reference >

                                                                    # general solution information
 %objName < cell_reference >
 %objSense < cell_reference >
 %objValue < cell_reference >
 %objStatus < cell_reference >
 %nrOfVars < cell_reference >
 %nrOfCons < cell_reference >
 %solverName < cell_reference >
 %solverMsg < cell_reference >
```

```text
%name.activity    < cell_reference >
%name.type < cell_reference >
%name.lowerBound < cell_reference >
%name.upperBound < cell_reference >
%name.marginal < cell_reference >
```

Singleton variable or constraint

For a singleton variable or constraint named name, the activity, type, limits and dual values can be written to Excel in the cell specified by `cell_reference`.

The name is followed by a dot and one of the keyword (activity, type, lowerbound, upperbound, marginal) for the information to be written to Excel.

```text
%name[set[,set1, ...]].activity    <     cell_range_reference >
%name[set[,set1, ...]].type <     cell_range_reference >
%name[set[,set1, ...]].lowerBound <     cell_range_reference >
%name[set[,set1, ...]].upperBound <     cell_range_reference >
%name[set[,set1, ...]].marginal <     cell_range_reference >
```

Arrays of variables or constraints

A complete array of variables or constraints named name, the activity, type, limits and dual values can be written to Excel in the specified cell range.

The specification of an array of variables or constraints starts with the name followed by one or more sets, over which the array is defined. If more than one set is used then the sets have to be separated by commas. This is followed by a dot and one of the keywords for the attributes activity, type, lowerbound, upperbound, marginal of the result information to be written to Excel.

A single element of the array cannot be accessed.

- `@source`: Section for specifying the Excel file and the default sheet
- `%file < excelFileName >`: Name of the Excel file
  
  The name can contain spaces, but it is not allowed to enclose the file name with double quotes.
- `[%sheet < activeSheetName > ]`: Optional argument to specify the name of the active sheet
  
  In each entry for the inputs and the outputs, the sheet can be specified directly.
- `@input`: Section for specifying sets and parameters to be read into Cmpl
- `%name < cellReference >`: A scalar parameter name is assigned a single string or number available in Excel at the specified cell.
- `%name set[[rank]] < cellRangeReference >`: Definition of an `n`-tuple set
  
  A set definition starts with the name followed by the keyword set. For `n`-tuple sets with `n`>1 the rank of the set is to be specified enclosed by square brackets.
  
  The set is assigned the entries available in Excel in the cells specified in the cell range reference.
  
  Please note that whitespaces are not allowed as part of an index.
- `%name [set[,set1, ...]]  <cellRangeReference >`: Definition of a parameter array
  
  The specification of a parameter array starts with the name followed by one or more sets, over which the array is defined. If more than one set is used then the sets have to be separated by commas.
  
  The set or sets have to be defined before the parameter definition.
  
  The data entries can be strings or numbers and have to be found at the specified cell range reference in Excel.
- `@output`: Section for specifying the optimisation results to be written to Excel
- `%objName < cell_reference >`: Writes the name of the objective function to Excel in the specified cell
- `%objSense < cell_reference >`: Writes the objective sense to Excel in the specified cell
- `%objValue < cell_reference >`: Writes the objective function value to Excel in the specified cell
- `%objStatus < cell_reference >`: Writes the status of the objective function to Excel in the specified cell
- `%nrOfVars < cell_reference >`: Writes the number of the variables to Excel in the specified cell
- `%nrOfCons < cell_reference >`: Writes the number of the constraints to Excel in the specified cell
- `%solverName < cell_reference >`: Writes the name of the solver invoked to Excel in the specified cell
- `%solverMsg < cell_reference >`: Writes a message of the solver invoked to Excel in the specified cell

The following example illustrates the functionality of CmplXlsData for the simple production mix problem below:

$$
\begin{matrix} {1\cdot{x_{1} + 2}\cdot{x_{2} + 3}\cdot x_{3}\rightarrow\mathit{\max}!} \\ {s.t.} \\ {5.6\cdot{x_{1} + 7.7}\cdot{x_{2} + 10.5}\cdot x_{3}\leq 15} \\ {9.8\cdot{x_{1} + 4.2}\cdot{x_{2} + 11.1}\cdot x_{3}\leq 20} \\ {x_{j}\geq 0;{j = 1}(1)3} \end{matrix}
$$

This model seeks the quantities of three products depending on the capacities of two machines in order to maximise the total profit contribution margin. The coefficients in the objective function are the unit contribution margins. There are two machines whose capacities of 15 hours for the first machine and 20 hours for the second machine cannot be exceeded. The utilisation of the machines as a function of the production quantities is given in the left-hand sides of the two constraints. The coefficients are the utilisation of a machine per unit of product.

The sets and parameters are organised in an Excel file named ExampleData.xlsx in the ProdProg sheet as shown in the following screenshot. Afterwards, the results of the optimisation are also written to this sheet. In contrast to CMPLData, the notation of the operating system language can be used for real numbers that are to be read into the Cmpl model. For example, the Excel example uses a German notation for the data of the A matrix in the cell range D16:F17.

The corresponding Cmpl file prodProg.cmpl starts in the first line with the header entry for processing the CmplXlsData file prodProg.xdat. This line specifies the sets and the parameter arrays to be read into the Cmpl model, which are then used in the following sections of the model.

```cmpl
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

In addition to the array of variables x for the production quantities, a real variable z is defined to store the objective function value. Therefore, the value of the variable z is to be maximised. The original objective function is defined as a constraint profit and its value must be equal to the variable z. The constraints for the two machines are defined in the last line.

The CmplXlsData file prodProg.xdat starts with a source section with the entries for the Excel file ExampleData.xlsx and the sheet ProdProg.

```text
@source
%file < ExampleData.xlsx >
%sheet < ProdProg >
```

The following input section usually starts with the definition of index sets that will later be used for parameter arrays. The line `%P` `set` \< D13:F13 > defines a set P and assigns the data given in the Excel sheet in the cell range D13:F13. This set is the set of the products and is assigned the values "P1","P2" and "P3". The following line defines the set of the machines named M, which is assigned the values "M1" and "M2" (from of the cell range C16:C17).

```text
@input
%P set < D13:F13 >
%M set < C16:C17 >

%c[P] < D14:F14 >
%A[M,P] < D16:F17 >
%b[M] < G16:G17 >
```

The set P is used for the definition of the vector of the objective function coefficients c. This vector is assigned the values in the cell range D14:F14. For the usage of the capacities of the machines per unit of the products, a matrix A is defined in the next row. For this purpose, the set M is used for the rows and the set P for the columns. The data given in the cell range D16:F17 are assigned to the matrix. The last parameter array to be defined is the vector b of the capacities of the machines using the set M. The both capacities are given in G16:G17.

The output section is intended to write all requested results of the optimisation into the specified Excel sheet. This can be general information about the solution, the model and the solver invoked as shown in the following listing:

```text
@output
%objValue < D26 >
%objSense < D27 >
%nrOfVars < D28 >
%nrOfCons < D29 >
%solver < D30 >
%solverMsg < D31 >
```

The objective function value of 4.28571 is to be written in the cell D26. Please note, the format of the results written into the Excel sheet follows notation of the operating system language (here German). The information about the objective sense, the number of the variables and constraints are written into the cells D27, D28 and D29. The name of the solver and a general message of this solver shall be shown after the optimisation in the cells D30 and D31.

All result information of an array of variables can be written using the attributes activity, type, lowerbound, upperbound, marginal into the specified cell ranges. All numeric values are written as real numbers. If a value is equal to infinity (or negative infinity) the string "inf" ("-inf") is written. The marginals of the variables can be either reduced costs (activity equal to zero, negative marginal value) or shadow prices if the activity of the variable is equal to its upper bound. The type of a variable can be "C" for a real variable, "I" for integer and "B" vor binary.

```text
%x[P].activity < D18:F18 >
%x[P].marginal < D19:F19 >
%x[P].name < D20:F20 >
%x[P].type < D21:F21 >
%x[P].lowerBound < D22:F22 >
%x[P].upperBound < D23:F23 >
```

If a variable is a singleton variable the same attributes can used to write the result information. The following listing shows the access to the results information of the variable z as substitute of the objective function.

```text
%z.activity < D34 >
%z.marginal < D35 >
%z.name < D36 >
%z.type < D37 >
%z.lowerBound < D38 >
%z.upperBound < D39 >
```

The result information of a singleton constraint or an array of constraints can be accessed in the same way as the variables with the attributes activity, type, lowerbound, upperbound, marginal as shown below. All numeric values are written as real numbers. If a value is equal to infinity (or negative infinity) the string "inf" ("-inf") is written. The marginals of the constraints are shadow prices if a constraint is a bottleneck. The type of a constraint can be "L" if the left-hand side of the constraint is less than or equal to the right-hand side, "G" for greater than or equal and "E" for Equality.

```text
%machine[M].activity < I16:I17 >
%machine[M].marginal < J16:J17 >
%machine[M].name < K16:K17 >
%machine[M].type < L16:L17 >
%machine[M].lowerBound < M16:M17 >
%machine[M].upperBound < N16:N17 >

%profit.activity < D43 >
%profit.marginal < D44 >
%profit.name < D45 >
%profit.type < D46 >
%profit.lowerBound < D47 >
%profit.upperBound < D48 >
```
