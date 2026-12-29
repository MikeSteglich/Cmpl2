# CMPL 3 manual

**Draft.**

## The language

1. [Introduction](01-introduction.md)
2. [Structure of a model](02-model-structure.md)
3. [Data types, sets and arrays](03-data-types.md)
4. [Definitions, sections and messages](04-definitions.md)
5. [Code blocks](05-code-blocks.md)
6. [Names of rows and columns](06-names.md)
7. [Logical constraints, containers and special ordered sets](07-extensions.md)
8. [Quadratic and nonlinear models](08-nonlinear.md)

## Options and data

9. [CMPL header](09-header.md)
10. [CmplData](10-cmpldata.md)
11. [CmplXlsData](11-xlsdata.md)

## Using CMPL

12. [Command line](12-command-line.md)
13. [Solvers](13-solvers.md)
14. [CMPL server](14-server.md)
15. [Reports and file formats](15-reports.md)

## Examples

16. [Examples](16-examples.md)

## Appendix

- A. [Language reference](a-reference.md)
- B. [Command line options](b-options.md)
- C. [Changes from CMPL 2](c-changes.md)
- D. [Authors, licence and literature](d-authors.md)

## Working on the manual

The manual is written in Markdown with formulas in LaTeX syntax. The tools need Python 3.

- `tools/check_examples.py <cmpl>` solves the examples and compares the results. With `--update` it writes the current solution reports into the chapters.
- `tools/make_options.py <cmpl>` writes the appendix B from the output of `cmpl -help`.
- `tools/build_manual.py` creates the manual as one HTML file, and with `--pdf <chrome>` also as a PDF file. It needs [pandoc](https://pandoc.org) or the Python package `pypandoc_binary`, and for the PDF Chrome or Chromium. The packages of CMPL and Cmpl Studio and the web version contain the HTML file.
