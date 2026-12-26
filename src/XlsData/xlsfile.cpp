// The only part of the library that knows the .xlsx format (OpenXLSX).
#include "xlsdata.h"

#include <OpenXLSX.hpp>
#include <headers/XLXmlParser.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <random>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using std::string;

namespace {

char* give(const string& s) {
    char* r = static_cast<char*>(malloc(s.size() + 1));
    if (r) memcpy(r, s.c_str(), s.size() + 1);
    return r;
}

string field(const string& s) {
    string r;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char c = s[++i];
            r += c == 't' ? '\t' : c == 'n' ? '\n' : c;
        } else {
            r += s[i];
        }
    }
    return r;
}

struct TempFile {
    fs::path path;
    TempFile() {
        std::random_device rd;
        path = fs::temp_directory_path() / ("xlsdata_" + std::to_string(rd()) + std::to_string(rd()) + ".xlsx");
    }
    ~TempFile() {
        std::error_code ec;
        fs::remove(path, ec);
    }
};

// OpenXLSX reads no shared formulas and stores results only as numbers, so
// formulas are changed in the XML of the sheet.
struct SheetXml : OpenXLSX::XLXmlFile {
    static pugi::xml_node data(OpenXLSX::XLXmlFile& f) {
        auto get = static_cast<OpenXLSX::XMLDocument& (OpenXLSX::XLXmlFile::*)()>(&SheetXml::xmlDocument);
        return (f.*get)().document_element().child("sheetData");
    }
};

pugi::xml_node cellNode(pugi::xml_node data, const OpenXLSX::XLCell& c) {
    const auto ref = c.cellReference();
    return data.find_child_by_attribute("row", "r", std::to_string(ref.row()).c_str()).find_child_by_attribute("c", "r", ref.address().c_str());
}

void setFormula(pugi::xml_node c, const string& formula) {
    c.remove_child("f");
    c.prepend_child("f").text().set(formula.c_str());
}

void setResult(pugi::xml_node c, const char* type, const string& value) {
    c.remove_child("is");
    c.remove_attribute("t");
    if (*type) c.append_attribute("t").set_value(type);
    pugi::xml_node v = c.child("v");
    if (!v) v = c.insert_child_after("v", c.child("f"));
    v.text().set(value.c_str());
}

typedef std::map<string, string> Formulas;  // "sheet\taddress" -> formula

// Deletes a formula. If other cells share it, they get their own copy first.
void deleteFormula(pugi::xml_node data, const string& sheet, pugi::xml_node cell, const Formulas& formulas) {
    const pugi::xml_node f = cell.child("f");
    const string type = f.attribute("t").value(), si = f.attribute("si").value();
    if (type == "array" || type == "dataTable")
        throw std::runtime_error("cell " + string(cell.attribute("r").value()) + " in sheet <" + sheet + "> contains an array formula");
    if (type == "shared" && f.attribute("ref")) {
        for (pugi::xml_node row : data.children("row")) {
            for (pugi::xml_node c : row.children("c")) {
                const pugi::xml_node g = c.child("f");
                if (c == cell || string(g.attribute("t").value()) != "shared" || si != g.attribute("si").value()) continue;
                const string address = c.attribute("r").value();
                auto i = formulas.find(sheet + "\t" + address);
                if (i == formulas.end()) throw std::runtime_error("internal error: formula of cell " + address + " is missing");
                setFormula(c, i->second);
            }
        }
    }
    cell.remove_child("f");
}

string escape(const string& s) {
    string r;
    for (char c : s) r += c == '\\' ? "\\\\" : c == '\t' ? "\\t" : c == '\n' ? "\\n" : string(1, c);
    return r;
}

std::vector<string> fields(const string& line) {
    std::vector<string> f;
    for (size_t a = 0; a <= line.size();) {
        size_t b = std::min(line.find('\t', a), line.size());
        f.push_back(field(line.substr(a, b - a)));
        a = b + 1;
    }
    return f;
}

std::vector<string> lines(const string& s) {
    std::vector<string> r;
    for (size_t a = 0; a < s.size();) {
        size_t b = std::min(s.find('\n', a), s.size());
        r.push_back(s.substr(a, b - a));
        a = b + 1;
    }
    return r;
}

struct LineError : std::runtime_error {
    string line;
    LineError(const string& l, const string& m) : std::runtime_error(m), line(l) {}
};

// Excel stores 17 digits: 8.5500000000000007 is 8.55
string shortNumber(const string& s) {
    char* end;
    const double x = std::strtod(s.c_str(), &end);
    if (s.empty() || *end) return s;
    char b[40];
    for (int digits = 15; digits <= 17; digits++) {
        snprintf(b, sizeof b, "%.*g", digits, x);
        if (std::strtod(b, nullptr) == x) break;
    }
    return b;
}

// text of <si> or <is>: <t>, or <r><t> for text with several formats
string richText(pugi::xml_node n) {
    string s = n.child("t").text().get();
    for (pugi::xml_node r : n.children("r")) s += r.child("t").text().get();
    return s;
}

string read(const string& path, const string& plan) {
    using namespace OpenXLSX;
    XLDocument doc;
    doc.open(path);
    const std::vector<string> names = doc.workbook().worksheetNames();
    struct Range { string id, name, line; uint32_t r1, c1, r2, c2; };
    std::map<string, std::vector<Range>> sheets;
    for (const string& l : lines(plan)) {
        const std::vector<string> f = fields(l);
        if (f[0] != "IN" && f[0] != "OUT") continue;
        const string sheet = f[3].empty() ? names.at(0) : f[3];
        if (std::find(names.begin(), names.end(), sheet) == names.end()) throw LineError(f[8], "unknown sheet <" + sheet + ">");
        auto n = [&](int i) { return uint32_t(std::stoul(f[size_t(i)])); };
        if (f[0] == "IN") sheets[sheet].push_back({f[1], f[2], f[8], n(4), n(5), n(6), n(7)});
    }
    string o;
    for (const auto& s : sheets) {
        XLWorksheet ws = doc.workbook().worksheet(s.first);
        uint32_t r = 0;
        for (pugi::xml_node row : SheetXml::data(ws).children("row")) {
            r = row.attribute("r") ? row.attribute("r").as_uint() : r + 1;
            bool wanted = false;
            for (const Range& g : s.second) wanted = wanted || (r >= g.r1 && r <= g.r2);
            if (!wanted) continue;
            uint32_t c = 0;
            for (pugi::xml_node cell : row.children("c")) {
                c = cell.attribute("r") ? XLCellReference(cell.attribute("r").value()).column() : c + 1;
                for (const Range& g : s.second) {
                    if (r < g.r1 || r > g.r2 || c < g.c1 || c > g.c2) continue;
                    const string type = cell.attribute("t").value(), at = XLCellReference(r, uint16_t(c)).address();
                    string v = cell.child("v").text().get();
                    char t = 'n';
                    if (type == "e") throw LineError(g.line, "<" + g.name + ">: cell " + at + " returns " + v);
                    if (cell.child("f") && !cell.child("v"))
                        throw LineError(g.line, "<" + g.name + ">: the formula in cell " + at + " has no result yet, please open and save the file in Excel or Cmpl Studio");
                    if (type == "s") {
                        t = 's';
                        v = v.empty() ? "" : doc.sharedStrings().getString(std::stoi(v));
                    } else if (type == "inlineStr") {
                        t = 's';
                        v = richText(cell.child("is"));
                    } else if (type == "b") {
                        t = 'b';
                        v = v == "1" ? "true" : "false";
                    } else if (type == "str" || type == "d") {
                        t = 's';
                    }
                    if (t == 'n') v = shortNumber(v);
                    if (!v.empty()) o += g.id + "\t" + std::to_string(r) + "\t" + std::to_string(c) + "\t" + t + "\t" + escape(v) + "\n";
                }
            }
        }
    }
    doc.close();
    return o;
}

void save(const TempFile& t, const unsigned char* file, int size) {
    std::ofstream o(t.path, std::ios::binary);
    o.write(reinterpret_cast<const char*>(file), size);
    if (!o) throw std::runtime_error("cannot write a temporary file");
}

char* failed(const string& line, string m) {
    for (char& c : m)
        if (c == '\n' || c == '\t') c = ' ';
    return give("ERROR\t" + line + "\t" + m + "\n");
}

void write(const string& in, const string& out, const string& cells) {
    using namespace OpenXLSX;
    XLDocument doc;
    doc.open(in);
    std::vector<string> names = doc.workbook().worksheetNames();
    Formulas formulas;
    size_t p = 0;
    while (p < cells.size()) {
        size_t q = cells.find('\n', p);
        if (q == string::npos) q = cells.size();
        std::vector<string> f;
        for (size_t a = p; a <= q;) {
            size_t b = std::min(cells.find('\t', a), q);
            f.push_back(field(cells.substr(a, b - a)));
            a = b + 1;
        }
        p = q + 1;
        if (f.size() == 1 && f[0].empty()) continue;
        if (f.size() != 5 || f[3].size() != 1) throw std::runtime_error("internal error: wrong cell record");
        string sheet = f[0].empty() ? names.at(0) : f[0];
        if (std::find(names.begin(), names.end(), sheet) == names.end()) throw std::runtime_error("unknown sheet <" + sheet + ">");
        const char t = f[3][0];
        if (t == 'x') {
            formulas[sheet + "\t" + XLCellReference(uint32_t(std::stoul(f[1])), uint16_t(std::stoul(f[2]))).address()] = f[4];
            continue;
        }
        XLWorksheet ws = doc.workbook().worksheet(sheet);
        XLCell c = ws.cell(uint32_t(std::stoul(f[1])), uint16_t(std::stoul(f[2])));
        if (t == 'd' || t == 'f' || t == 'r' || t == 't') {
            pugi::xml_node data = SheetXml::data(ws), node = cellNode(data, c);
            const bool has = bool(node.child("f"));
            if (t == 'd') {
                if (has) deleteFormula(data, sheet, node, formulas);
            } else if (t == 'f') {
                if (has) throw std::runtime_error("cell " + c.cellReference().address() + " in sheet <" + sheet + "> contains a formula");
                setFormula(node, f[4]);
                setResult(node, "", "0");
            } else if (has) {
                setResult(node, t == 'r' ? "" : f[4].size() > 1 && f[4][0] == '#' ? "e" : "str", f[4]);
            }
            continue;
        }
        if (c.hasFormula())
            throw std::runtime_error("cell " + c.cellReference().address() + " in sheet <" + sheet + "> contains a formula");
        if (t == 'n') c.value() = std::strtod(f[4].c_str(), nullptr);
        else if (t == 'b') c.value() = f[4] == "1";
        else if (t == 'e') c.value().clear();
        else c.value() = f[4];
    }
    doc.workbook().setFullCalculationOnLoad();
    doc.saveAs(out, XLForceOverwrite);
    doc.close();
}

}  // namespace

char* xd_read(const char* xdat, const unsigned char* file, int size) {
    char* p = xd_plan(xdat);
    const string plan = p ? p : "";
    if (plan.compare(0, 3, "OK\n") != 0) return p;
    free(p);
    try {
        TempFile a;
        save(a, file, size);
        return give("OK\n" + read(a.path.string(), plan));
    } catch (const LineError& e) {
        return failed(e.line, e.what());
    } catch (const std::exception& e) {
        return failed("0", string("the Excel file cannot be read: ") + e.what());
    }
}

char* xd_write(const unsigned char* file, int size, const char* cells, char** result, int* resultSize) {
    *result = nullptr;
    *resultSize = 0;
    try {
        TempFile a, b;
        save(a, file, size);
        write(a.path.string(), b.path.string(), cells);
        std::ifstream i(b.path, std::ios::binary);
        string data((std::istreambuf_iterator<char>(i)), std::istreambuf_iterator<char>());
        if (data.empty()) throw std::runtime_error("the Excel file could not be written");
        *result = static_cast<char*>(malloc(data.size()));
        if (!*result) throw std::bad_alloc();
        memcpy(*result, data.data(), data.size());
        *resultSize = int(data.size());
        return give("OK\n");
    } catch (const std::exception& e) {
        return failed("0", e.what());
    }
}
