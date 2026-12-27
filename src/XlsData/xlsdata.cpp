#include "xlsdata.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace {

using std::string;
using std::vector;

struct Error {
    int line;
    string msg;
};

struct Cell {
    char type = 0;  // 0 = empty, n, s, b
    string text;
};

struct Range {
    string sheet;
    int r1 = 0, c1 = 0, r2 = 0, c2 = 0;
    int rows() const { return r2 - r1 + 1; }
    int cols() const { return c2 - c1 + 1; }
    size_t size() const { return size_t(rows()) * size_t(cols()); }
};

struct Element {
    enum Kind { Set, Parameter, Output, Info } kind;
    string name;
    int rank = 1;           // sets
    vector<string> sets;    // parameters and outputs
    string attribute;       // outputs
    Range range;
    int line = 0;
};

struct Document {
    string file, sheet;
    vector<Element> in, out;
};

typedef vector<string> Index;               // one entry per dimension
typedef std::map<string, vector<Index>> SetValues;

string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == string::npos ? "" : s.substr(a, b - a + 1);
}

vector<string> split(const string& s, char sep) {
    vector<string> v;
    size_t p = 0, q;
    while ((q = s.find(sep, p)) != string::npos) {
        v.push_back(s.substr(p, q - p));
        p = q + 1;
    }
    v.push_back(s.substr(p));
    return v;
}

string escape(const string& s) {
    string r;
    for (char c : s) {
        if (c == '\\') r += "\\\\";
        else if (c == '\t') r += "\\t";
        else if (c == '\n') r += "\\n";
        else r += c;
    }
    return r;
}

string unescape(const string& s) {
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

Range parseRange(const string& text, const string& sheet, int line) {
    Range g;
    g.sheet = sheet;
    string a = text;
    size_t p = a.rfind('!');
    if (p != string::npos) {
        g.sheet = trim(a.substr(0, p));
        if (g.sheet.size() > 1 && g.sheet.front() == '\'' && g.sheet.back() == '\'')
            g.sheet = g.sheet.substr(1, g.sheet.size() - 2);
        a = trim(a.substr(p + 1));
    }
    vector<string> parts = split(a, ':');
    if (parts.size() > 2) throw Error{line, "wrong cell range <" + text + ">"};
    int v[4];
    for (size_t k = 0; k < parts.size(); k++) {
        int col = 0, row = 0;
        size_t i = 0;
        string s = trim(parts[k]);
        if (i < s.size() && s[i] == '$') i++;
        for (; i < s.size() && isalpha((unsigned char)s[i]) && col < 20000; i++)
            col = col * 26 + (toupper((unsigned char)s[i]) - 'A' + 1);
        if (i < s.size() && s[i] == '$') i++;
        for (; i < s.size() && isdigit((unsigned char)s[i]) && row < 2000000; i++) row = row * 10 + (s[i] - '0');
        if (i != s.size() || col < 1 || row < 1 || col > 16384 || row > 1048576)
            throw Error{line, "wrong cell range <" + text + ">"};
        v[2 * k] = row;
        v[2 * k + 1] = col;
    }
    if (parts.size() == 1) v[2] = v[0], v[3] = v[1];
    g.r1 = std::min(v[0], v[2]);
    g.r2 = std::max(v[0], v[2]);
    g.c1 = std::min(v[1], v[3]);
    g.c2 = std::max(v[1], v[3]);
    return g;
}

const char* const kInfo[] = {"objName", "objSense", "objValue", "objStatus", "nrOfVars", "nrOfCons", "solver", "solverMsg"};
const char* const kAttributes[] = {"name", "activity", "type", "lowerBound", "upperBound", "marginal"};

template <size_t N>
bool contains(const char* const (&list)[N], const string& s) {
    for (const char* e : list)
        if (s == e) return true;
    return false;
}

// "name[S,D]" -> name and sets
vector<string> takeSets(string& name, int line) {
    vector<string> sets;
    size_t p = name.find('[');
    if (p == string::npos) return sets;
    size_t q = name.rfind(']');
    if (q == string::npos || q < p) throw Error{line, "incomplete entry imbedded in [ and ]"};
    for (const string& s : split(name.substr(p + 1, q - p - 1), ',')) sets.push_back(trim(s));
    name = trim(name.substr(0, p));
    return sets;
}

// Entry without leading %: "name <", "name set <", "name set[2] <", "name[S,D] <" or "name[S,D].activity <".
// Everything else without % is ignored as text.
bool isPlainEntry(const string& l) {
    auto space = [&](size_t i) {
        while (i < l.size() && isspace((unsigned char)l[i])) i++;
        return i;
    };
    auto name = [&](size_t i) {
        if (i < l.size() && (isalpha((unsigned char)l[i]) || l[i] == '_'))
            while (i < l.size() && (isalnum((unsigned char)l[i]) || l[i] == '_' || l[i] == '.')) i++;
        return i;
    };
    size_t e = name(0);
    if (e == 0) return false;
    size_t i = space(e);
    if (i > e && l.compare(i, 3, "set") == 0) i = space(i + 3);
    if (i < l.size() && l[i] == '[') {
        i = l.find(']', i);
        if (i == string::npos) return false;
        i = space(i + 1);
        if (i < l.size() && l[i] == '.') i = space(name(space(i + 1)));
    }
    return i < l.size() && l[i] == '<';
}

Document parse(const string& xdat) {
    Document d;
    enum { None, Source, Input, Output } section = None;
    std::map<string, bool> known;
    int nr = 0;
    for (const string& raw : split(xdat, '\n')) {
        nr++;
        string l = trim(raw);
        // the name of a section alone in its line needs no @, an entry always has a <
        if (l.compare(0, 7, "@source") == 0 || l == "source") section = Source;
        else if (l.compare(0, 6, "@input") == 0 || l == "input") section = Input;
        else if (l.compare(0, 7, "@output") == 0 || l == "output") section = Output;
        if (l.empty() || (l[0] != '%' && !isPlainEntry(l))) continue;

        size_t p = l.find('<'), q = l.rfind('>');
        if (p == string::npos || q == string::npos || q < p)
            throw Error{nr, "incomplete entry imbedded in < and >"};
        size_t n = l[0] == '%' ? 1 : 0;
        string name = trim(l.substr(n, p - n)), value = trim(l.substr(p + 1, q - p - 1));

        if (section == Source) {
            if (name == "file") d.file = value;
            else if (name == "sheet") d.sheet = value;
            else throw Error{nr, "unknown entry in source section <" + name + ">"};
        } else if (section == Input) {
            Element e;
            e.line = nr;
            size_t s = name.find(" set");
            if (s != string::npos) {
                e.kind = Element::Set;
                string rest = trim(name.substr(s + 4));
                e.name = trim(name.substr(0, s));
                if (!rest.empty()) {
                    string r = rest.size() > 2 && rest.front() == '[' && rest.back() == ']' ? trim(rest.substr(1, rest.size() - 2)) : "";
                    if (r.empty() || r.size() > 3 || r.find_first_not_of("0123456789") != string::npos || atoi(r.c_str()) < 1)
                        throw Error{nr, "wrong rank of the set"};
                    e.rank = atoi(r.c_str());
                }
                known[e.name] = true;
            } else {
                e.kind = Element::Parameter;
                e.name = name;
                e.sets = takeSets(e.name, nr);
            }
            for (const string& t : e.sets)
                if (!known.count(t)) throw Error{nr, "set <" + t + "> not defined"};
            e.range = parseRange(value, d.sheet, nr);
            d.in.push_back(e);
        } else if (section == Output) {
            Element e;
            e.line = nr;
            if (contains(kInfo, name)) {
                e.kind = Element::Info;
                e.name = name;
            } else {
                e.kind = Element::Output;
                size_t dot = name.rfind('.');
                e.attribute = dot == string::npos ? "" : trim(name.substr(dot + 1));
                if (!contains(kAttributes, e.attribute)) throw Error{nr, "wrong output type"};
                e.name = trim(name.substr(0, dot));
                e.sets = takeSets(e.name, nr);
                for (const string& t : e.sets)
                    if (!known.count(t)) throw Error{nr, "set <" + t + "> not defined"};
            }
            e.range = parseRange(value, d.sheet, nr);
            d.out.push_back(e);
        }
    }
    if (d.file.empty()) throw Error{0, "no Excel file has been specified"};
    return d;
}

typedef vector<vector<Cell>> Values;  // per input element, row by row

Values readCells(const Document& d, const string& cells) {
    Values v(d.in.size());
    for (size_t i = 0; i < d.in.size(); i++) v[i].resize(d.in[i].range.size());
    for (const string& l : split(cells, '\n')) {
        if (l.empty()) continue;
        vector<string> f = split(l, '\t');
        if (f.size() != 5 || f[3].size() != 1) throw Error{0, "internal error: wrong cell record"};
        size_t id = strtoul(f[0].c_str(), nullptr, 10);
        if (id >= d.in.size()) throw Error{0, "internal error: wrong range id"};
        const Range& g = d.in[id].range;
        int r = atoi(f[1].c_str()), c = atoi(f[2].c_str());
        if (r < g.r1 || r > g.r2 || c < g.c1 || c > g.c2) throw Error{0, "internal error: cell outside of its range"};
        Cell& cell = v[id][size_t(r - g.r1) * size_t(g.cols()) + size_t(c - g.c1)];
        cell.type = f[3][0];
        cell.text = unescape(f[4]);
    }
    return v;
}

// integral numbers are written without decimal places (Excel only knows floating point numbers)
bool integral(const string& s, string& out) {
    double x = strtod(s.c_str(), nullptr);
    if (x != std::floor(x) || std::fabs(x) > 9e15) return false;
    char b[40];
    snprintf(b, sizeof b, "%.0f", x);
    out = strcmp(b, "-0") == 0 ? "0" : b;
    return true;
}

string quoted(const string& s, const Element& e) {
    if (s.find('"') != string::npos)
        throw Error{e.line, "<" + e.name + ">: value <" + s + "> contains quotation marks"};
    return '"' + s + '"';
}

SetValues readSets(const Document& d, const Values& v) {
    SetValues sets;
    for (size_t i = 0; i < d.in.size(); i++) {
        const Element& e = d.in[i];
        if (e.kind != Element::Set) continue;
        const Range& g = e.range;
        if (e.rank > 1 ? g.cols() != e.rank : (g.rows() > 1 && g.cols() > 1))
            throw Error{e.line, "set <" + e.name + ">: the cell range does not fit the rank of the set"};
        vector<Index>& list = sets[e.name];
        std::map<Index, bool> seen;
        for (size_t k = 0; k < v[i].size(); k += size_t(e.rank)) {
            Index idx;
            for (int j = 0; j < e.rank; j++) {
                const Cell& c = v[i][k + size_t(j)];
                if (!c.type || c.text.empty()) throw Error{e.line, "set <" + e.name + ">: one of the indices is empty"};
                string t = c.text;
                if (c.type == 'n' && !integral(c.text, t))
                    throw Error{e.line, "set <" + e.name + ">: " + c.text + " is not a valid index (only integers and strings)"};
                if (t.find_first_of(" \t\r\n") != string::npos)
                    throw Error{e.line, "set <" + e.name + ">: index <" + t + "> contains whitespaces"};
                idx.push_back(t);
            }
            if (seen.count(idx)) throw Error{e.line, "set <" + e.name + ">: index <" + idx[0] + "> occurs more than once"};
            seen[idx] = true;
            list.push_back(idx);
        }
    }
    return sets;
}

string cmplData(const Document& d, const Values& v) {
    SetValues sets = readSets(d, v);
    string o;
    for (size_t i = 0; i < d.in.size(); i++) {
        const Element& e = d.in[i];
        if (e.kind != Element::Set) continue;
        o += "%" + e.name + (e.rank > 1 ? " set[" + std::to_string(e.rank) + "] <\n" : " set <\n");
        for (size_t k = 0; k < v[i].size(); k++) {
            const Cell& c = v[i][k];
            string t = c.text;
            if (c.type == 'n') integral(c.text, t);
            else t = quoted(t, e);
            o += t + ((k + 1) % size_t(e.rank) ? " " : "\n");
        }
        o += ">\n";
    }
    for (size_t i = 0; i < d.in.size(); i++) {
        const Element& e = d.in[i];
        if (e.kind != Element::Parameter) continue;
        size_t n = 1;
        for (const string& s : e.sets) n *= sets[s].size();
        if (n != e.range.size())
            throw Error{e.line, "dimension of the parameter <" + e.name + "> does not fit the dimension of its set(s): " +
                                    std::to_string(e.range.size()) + " cells, " + std::to_string(n) + " elements"};
        o += "%" + e.name;
        for (size_t s = 0; s < e.sets.size(); s++) o += (s ? "," : "[") + e.sets[s];
        o += e.sets.empty() ? " < " : "] <\n";
        for (size_t k = 0; k < v[i].size(); k++) {
            const Cell& c = v[i][k];
            if (!c.type) throw Error{e.line, "parameter <" + e.name + ">: one of the values is empty"};
            string t = c.text;
            if (c.type == 's') t = quoted(t, e);
            else if (c.type == 'n') integral(c.text, t);
            o += t + ((k + 1) % size_t(e.range.cols()) ? " " : "\n");
        }
        o += ">\n";
    }
    return o;
}

string xmlText(const string& s) {
    static const char* const names[][2] = {{"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}, {"&amp;", "&"}};
    string r;
    for (size_t i = 0; i < s.size();) {
        bool hit = false;
        if (s[i] == '&')
            for (auto& n : names)
                if (s.compare(i, strlen(n[0]), n[0]) == 0) {
                    r += n[1];
                    i += strlen(n[0]);
                    hit = true;
                    break;
                }
        if (!hit) r += s[i++];
    }
    return r;
}

string tagContent(const string& x, const string& tag) {
    size_t p = x.find("<" + tag + ">");
    if (p == string::npos) return "";
    p += tag.size() + 2;
    size_t q = x.find("</" + tag + ">", p);
    return q == string::npos ? "" : trim(xmlText(x.substr(p, q - p)));
}

string attribute(const string& tag, const string& name) {
    size_t p = tag.find(" " + name + "=\"");
    if (p == string::npos) return "";
    p += name.size() + 3;
    size_t q = tag.find('"', p);
    return q == string::npos ? "" : xmlText(tag.substr(p, q - p));
}

bool isNumber(const string& s) {
    if (s.empty() || s.find_first_not_of("0123456789+-.eE") != string::npos) return false;
    char* end;
    strtod(s.c_str(), &end);
    return *end == 0;
}

string solution(const Document& d, const Values& v, const string& csol) {
    size_t p = csol.find("<solution ");
    if (p == string::npos) throw Error{0, "the solution file contains no solution"};
    size_t end = csol.find("</solution>", p);
    string sol = csol.substr(p, end == string::npos ? end : end - p);
    string head = sol.substr(0, sol.find('>'));

    std::map<string, string> elements;      // name with indices -> tag
    std::map<string, size_t> count;         // name without indices
    for (const char* t : {"<variable ", "<constraint "}) {
        size_t a = 0;
        while ((a = sol.find(t, a)) != string::npos) {
            size_t b = sol.find("/>", a);
            if (b == string::npos) break;
            string tag = sol.substr(a, b - a), name = attribute(tag, "name");
            if (elements.emplace(name, tag).second) count[name.substr(0, name.find('['))]++;
            a = b;
        }
    }

    SetValues sets = readSets(d, v);
    string o;
    auto put = [&](const Range& g, size_t k, const string& value, bool text) {
        o += escape(g.sheet) + "\t" + std::to_string(g.r1 + int(k / size_t(g.cols()))) + "\t" +
             std::to_string(g.c1 + int(k % size_t(g.cols()))) + "\t" + (!text && isNumber(value) ? "n" : "s") + "\t" + escape(value) + "\n";
    };
    for (const Element& e : d.out) {
        const Range& g = e.range;
        if (e.kind == Element::Info) {
            string val;
            if (e.name == "objName") val = tagContent(csol, "objectiveName");
            else if (e.name == "objSense") val = tagContent(csol, "objectiveSense");
            else if (e.name == "objValue") val = attribute(head, "value");
            else if (e.name == "objStatus") val = attribute(head, "status");
            else if (e.name == "nrOfVars") val = tagContent(csol, "nrOfVariables");
            else if (e.name == "nrOfCons") val = tagContent(csol, "nrOfConstraints");
            else if (e.name == "solver") val = tagContent(csol, "solverName");
            else val = tagContent(csol, "solverMsg");
            put(g, 0, val, e.name == "objName");
            continue;
        }
        size_t n = 1;
        for (const string& s : e.sets) n *= sets[s].size();
        if (n != g.size() || count[e.name] != n)
            throw Error{e.line, "wrong dimension of variable or constraint <" + e.name + ">: " + std::to_string(g.size()) + " cells, " +
                                    std::to_string(n) + " elements in the set(s), " + std::to_string(count[e.name]) + " in the solution"};
        for (size_t k = 0; k < n; k++) {
            string idx;
            size_t rest = k;
            for (size_t s = e.sets.size(); s-- > 0;) {
                const vector<Index>& list = sets[e.sets[s]];
                string part;
                for (const string& i : list[rest % list.size()]) part += (part.empty() ? "" : ",") + i;
                idx = part + (idx.empty() ? "" : ",") + idx;
                rest /= list.size();
            }
            string name = e.name + (e.sets.empty() ? "" : "[" + idx + "]");
            auto f = elements.find(name);
            if (f == elements.end()) throw Error{e.line, "variable or constraint <" + name + "> is not part of the solution"};
            put(g, k, attribute(f->second, e.attribute), e.attribute == "name" || e.attribute == "type");
        }
    }
    return o;
}

char* give(const string& s) {
    char* r = static_cast<char*>(malloc(s.size() + 1));
    if (r) memcpy(r, s.c_str(), s.size() + 1);
    return r;
}

template <class F>
char* run(F f) {
    try {
        return give("OK\n" + f());
    } catch (const Error& e) {
        return give("ERROR\t" + std::to_string(e.line) + "\t" + escape(e.msg) + "\n");
    } catch (const std::exception& e) {
        return give("ERROR\t0\t" + escape(e.what()) + "\n");
    }
}

}  // namespace

char* xd_plan(const char* xdat) {
    return run([&] {
        Document d = parse(xdat);
        string o = "FILE\t" + escape(d.file) + "\n";
        if (!d.sheet.empty()) o += "SHEET\t" + escape(d.sheet) + "\n";
        for (int k = 0; k < 2; k++) {
            const vector<Element>& list = k ? d.out : d.in;
            for (size_t i = 0; i < list.size(); i++) {
                const Range& g = list[i].range;
                o += string(k ? "OUT" : "IN") + "\t" + std::to_string(i) + "\t" + escape(list[i].name) + "\t" + escape(g.sheet) + "\t" +
                     std::to_string(g.r1) + "\t" + std::to_string(g.c1) + "\t" + std::to_string(g.r2) + "\t" + std::to_string(g.c2) + "\t" +
                     std::to_string(list[i].line) + "\n";
            }
        }
        return o;
    });
}

char* xd_cmpldata(const char* xdat, const char* cells) {
    return run([&] {
        Document d = parse(xdat);
        return cmplData(d, readCells(d, cells));
    });
}

char* xd_solution(const char* xdat, const char* cells, const char* csol) {
    return run([&] {
        Document d = parse(xdat);
        return solution(d, readCells(d, cells), csol);
    });
}

void xd_free(char* text) { free(text); }
