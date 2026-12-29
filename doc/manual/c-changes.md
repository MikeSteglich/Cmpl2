# Changes from CMPL 2

## New in CMPL 3

- **Quadratic and nonlinear models:** Models can contain powers, quotients and mathematical functions of decision variables. SCIP is selected automatically for these models. See [Quadratic and nonlinear models](08-nonlinear.md).
- **Set operations:** The intersection `*` and the difference `-` are available for sets. `=` and `==` compare sets by their elements.
- **Several objective functions:** `-obj` selects the objective function also when the model is solved, not only for the export.
- **CmplData:** The entries no longer have to start with `%`. Files with `%` can still be used. The same applies to `%` and `@` in CmplXlsData.
- **Excel:** CMPL reads and writes Excel files itself, on all operating systems. Microsoft Excel and Python are not required.
- **Solvers:** Own solvers are named in the file `~/.cmpl3/solvers`, see [Using your own solvers](13-solvers.md#using-your-own-solvers). The file `cmpl.opt` in the CMPL folder no longer has to be changed. Gurobi is started without Python.
- **Export:** Models can be exported as AMPL nl files (`-nl`) and as MPS files with nonlinear expressions (`-mps-nl`).
- **Security:** Options in the header of a model can only write files into the folder of the model.
- **Logical constraints:** `>` and `<` use a fixed minimal distance, and big M is calculated from the bounds of the variables, see [Logical constraints](07-extensions.md#logical-constraints).
- **Solution and messages:** `-solution` and `-cmsg` write JSON documents. The previous XML formats are available with `-solution-xml` and `-cmsg-xml`.
- **Choice of the solver:** `-solver` on the command line now takes precedence over `%solver` in the header.
- **Server:** A new CMPL server replaces the previous CmplServer. Models are solved remotely with `-onServer` or `-url`. The options `-send`, `-knock`, `-retrieve`, `-cancel`, `-maxTries` and `-maxTime` no longer exist, and neither does CMPLGrid.
- **Applications:** Cmpl Studio replaces Coliop. pyCMPL 4 belongs to CMPL 3. jCMPL is no longer part of CMPL. CMPL, Cmpl Studio and pyCMPL are now separate packages, and there is no CmplShell any more: the command `cmpl` can be used in every terminal.

Most models written for CMPL 2 can be used without changes. A model must be adapted if its header contains `%url`, one of the removed options, or an output file outside the folder of the model. Quadratic models are now solved by SCIP instead of being linearised for HiGHS. `-solver highs` restores the previous behaviour.

## Incompatibilities with CMPL 1.12

CMPL was fundamentally redeveloped for version 2. Models from version 1.12 or earlier have to be adapted in these points:

- **`echo` and `error`:** These are now functions whose argument must be enclosed in parentheses. In version 1.12, no brackets were required here.
- **Use of `:=` within a code block header:** A code block header `{ i := s: ... }` with a set `s` now leads to an assignment of the set to the code block symbol `i`. In version 1.12, it led to iteration over the set instead. Now an iteration can only be expressed by `{ i in s: ... }`.
- **Write protection for code block symbols:** In contrast to version 1.12, code block symbols can no longer be assigned in the code block body, but only receive their value initially in the code block header. A symbol used as a separate counter, as is typical for loops formulated with `repeat`, can therefore no longer be a code block symbol.
- **Referencing a code block in `break`, `continue` or `repeat`:** Only the first code block symbol defined in a code block can be used as a reference to it. In version 1.12, referencing was also possible via other code block symbols defined in it and via a name preceding the code block.
- **Code block with more than one header:** Even if a code block has more than one comma-separated headers, alternatives in the code block as well as `break`, `continue` and `repeat` refer to the entire code block itself. In version 1.12, it referred instead only to the last of the specified headers.
- **Execution order in iterations without the keyword `ordered`:** The execution of an iteration in a code block is done in the default order of the set being iterated over when only one thread is used. If more than one thread is used, there is no fixed execution order at all, but it is executed in parallel as far as the maximum number of threads allows. In version 1.12, iteration was done in user order of the set instead. For this behaviour, the use of the keyword `ordered` is now necessary.
- **Use of `default` for alternatives in a code block header:** A keyword `default`, as used in version 1.12 for an unconditional alternative in a code block, no longer exists. For such an unconditional alternative, simply use an empty header instead. Nevertheless, the old use of `default` continues to work. This is because it now corresponds to the definition of a new referencing code block symbol with the name `default`.
- **Assignment with `=`:** The assignment with `=`, which was still possible in version 1.12, has been dropped (it was already obsolete in version 1.12). The operator `=` now only serves as a comparison operator. For an assignment, `:=` must be used instead.
- **Operators `<<` and `element`:** The operators `<<` and `element` implemented in version 1.12 have been dropped. Instead, the operator `in` must be used.
- **Operators `div` and `mod`:** The operators `div` and `mod` implemented in version 1.12 have been dropped. Instead, the functions `div` and `mod` must be used.
- **Meaning of `[]`:** In version 1.12, `[]` stood for the infinite set of all 1-tuples. The infinite set of all 2-tuples was then expressed as `[,]`, etc. Now `[]` stands for the infinite set of all tuples with any rank. A tuple construction of the kind `[,]` is arbitrarily possible, and also gives the infinite set of all tuples with any rank. The infinite set of all 1-tuples can be represented with `[*]`.
- **String literals:** A literal string must be enclosed in double quotes. In version 1.12, it was alternatively possible to use single quotes.
- **Assignment with tuple disaggregation:** In version 1.12, it was possible to use an assignment of the type `[a,b] := t;` when t is a 2-tuple. Such an assignment is no longer possible because a tuple construction expression is not allowed on the left-hand side of an assignment. As a substitute, tuple matching can be used in a code block header, for example `{ [@a, @b] = t: ... }`.
- **Precedence for set expressions of the form `1(1)n`:** In version 1.12, the precedence of such an expression was lower than that of numerical operations, so that, for example, `1(1)n+1` was semantically equivalent to `1(1)(n+1)`. Now the precedence of such an expression is higher than that of numerical operations, and `1(1)n+1` is considered as `(1(1)n)+1`, which leads to an error message due to incompatible operands in the execution of the addition. For the former semantics, the example must now be written `1(1)(n+1)`.
- **Line names with `$` substitutions:** The possibility in version 1.12 to use `$...$` substitutions in row names has been completely dropped. The names of matrix lines are now assigned via regular assignments to CMPL symbols with the assignment operator `:`. Index specifications can be used as usual in CMPL.
- **Changed semantics of the function `defset`:** This function returns the tupleset of all indices of an array. In contrast, version 1.12 returned a set of 1-tuples only from the first part of the indices. So the semantics is only unchanged in the case when the argument array contains only 1-tuples as indices.
- **Keywords `.integer.` and `.string.`:** In version 1.12, these keywords referred to infinite sets consisting of all integer values and all strings. They are dropped without replacement.
- **Function `type`:** In version 1.12, the data type of an argument could be analysed with this function. Now `type` designates the data type of data types instead. For getting the data type of an expression or a decision variable `x`, now `x.$type` can be used.
- **Type definition for parameters:** In version 1.12, the data type for a parameter symbol could be specified by writing it with a colon after the symbol in the definition. This syntax has been dropped. Data type constraints for parameter symbols must now be specified via attributes instead.
- **Syntax for `%include`:** In version 1.12, `include` was not part of CMPL header, but a special command in its own right. It was therefore written without %. Since the include functionality is now provided by CMPL header, it must be written `%include`.
- **Syntax for `%data`:** If multiple symbols are specified, they must be separated by commas. If no filename is specified, there must be at least one whitespace directly after the colon after `%data`. In version 1.12, there were other syntactical variants that are no longer supported.
- **Functions `readstdin` and `readcsv`:** These functions are currently not implemented.
