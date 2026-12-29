// XlsData logic, to be shared by cmpl and Cmpl Studio.
// The caller supplies cell values and receives the cells to be changed, and opens and
// saves the Excel files. Everything is passed as UTF-8 text.
// cmpl calculates no formulas: it uses the results stored in the file (xd_read).
//
// Records are separated by '\n', fields by '\t'; inside a field '\\', '\t',
// '\n' are escaped as "\\\\", "\\t", "\\n".
// A result starts with "OK\n" or with "ERROR\t<line in xdat, 0 = none>\t<message>\n".
#ifndef CMPL_XLSDATA_H
#define CMPL_XLSDATA_H

#if defined(XLSDATA_STATIC)
#define XD_API
#elif defined(_WIN32)
#define XD_API __declspec(dllexport)
#else
#define XD_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

// -> "FILE\t<name>", "SHEET\t<name>" (optional),
//    "IN|OUT\t<id>\t<name>\t<sheet>\t<row1>\t<col1>\t<row2>\t<col2>\t<line in xdat>" (1-based; empty sheet = first sheet)
XD_API char* xd_plan(const char* xdat);

// Reads the cells of the IN ranges from an .xlsx file and checks the sheets of all ranges.
// -> cell records as needed for xd_cmpldata and xd_solution
XD_API char* xd_read(const char* xdat, const unsigned char* file, int size);

// cells: "<id>\t<row>\t<col>\t<n|s|b>\t<value>" for every non-empty cell of the IN ranges
// -> CmplData text after "OK\n"
XD_API char* xd_cmpldata(const char* xdat, const char* cells);

// csol: content of the CmplSolution file, JSON (first solution is used)
// -> "<sheet>\t<row>\t<col>\t<n|s>\t<value>"
XD_API char* xd_solution(const char* xdat, const char* cells, const char* csol);

// Writes cells into an .xlsx file and leaves everything else in it untouched.
// cells: "<sheet>\t<row>\t<col>\t<type>\t<value>" (empty sheet = first sheet); types:
//   n number, s text, b 1|0, e empty   - for cells without formula, an error otherwise
//   r numeric, t text result of a formula - keeps the formula and updates its stored value
//   f formula as stored in the file (English, without =) - only for cells without formula
//   d deletes the formula of the cell, so that n, s, b, f or e can follow
//   x formula of a cell; only used if a "d" splits the shared formula this cell belongs to.
//     These records come first.
// -> "OK\n"; *result (free with xd_free) and *resultSize hold the new file
XD_API char* xd_write(const unsigned char* file, int size, const char* cells, char** result, int* resultSize);

XD_API void xd_free(char* text);

#ifdef __cplusplus
}
#endif
#endif
