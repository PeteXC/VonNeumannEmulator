/// vnc - a compiler for the Von Neumann Architecture Computer Emulator
///
/// Compiles a small high level language down to the emulator's instruction
/// set and writes a memory image file that the emulator can load and run:
///
///     ./vnc program.vn            produces program.vnm
///     ./emulator program.vnm      runs it
///
/// The language:
///
///     # comments start with a hash
///     let x = 7                   declare a variable (a VAR memory cell)
///     let y = x + 6 - 2           expressions evaluate strictly left to right
///     y = y * x                   assign to an already declared variable
///     loop:                       a label
///     goto loop                   unconditional jump (JMP)
///     ifnz goto loop              jump if the accumulator is not zero (JNZ),
///                                 i.e. if the last arithmetic result was not 0
///     halt                        stop the machine (HLT)
///
/// Values are the machine's native two digit decimal cells (0-99).
/// Supported operators: + - * / %
///
/// Code generation maps directly onto the machine:
///     x = a            ->  CPY a x
///     x = a + b        ->  LOD a; ADD b; STO x
///     x = a + b - c    ->  LOD a; ADD b; SBX c; STO x
/// (the first operation works on ALU X, later ones on the accumulator)

#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

static const int MEMORY_SIZE = 32;              /// Must match memory_cells in Memory.h
static const int MAX_VALUE = 99;                /// Cells hold two decimal digits

struct Instruction {
    string opcode;                              /// LOD, ADD, STO, JMP, ...
    string operand1;                            /// symbolic: variable, literal or label name (empty for HLT)
    string operand2;                            /// only used by CPY
    string source;                              /// the source line, for the listing comments
};

struct CompileError {
    int line;
    string message;
};

class Compiler {
public:
    bool compile(istream &in);
    bool write_image(ostream &out, const string &source_name);

private:
    vector<Instruction> code;
    vector<string> data_order;                  /// variable and literal cells in layout order
    map<string, int> initial_values;            /// data cell name -> initial value
    map<string, int> labels;                    /// label name -> instruction index
    vector<CompileError> errors;
    int lineno = 0;

    void fail(const string &message) { errors.push_back({lineno, message}); }

    void statement(const vector<string> &tokens, const string &source);
    void assignment(const string &target, const vector<string> &expr, const string &source);
    string operand_cell(const string &token, bool &ok);
    string literal_cell(int value);

    bool is_variable(const string &name) { return initial_values.count(name) && name[0] != '$'; }
    static bool is_number(const string &token);
    static bool is_identifier(const string &token);
    static string arithmetic_opcode(const string &op, bool first);

    map<string, int> layout();                  /// assign addresses to code, data and labels
};

bool Compiler::is_number(const string &token) {
    if (token.empty()) return false;
    for (char c : token) {
        if (!isdigit((unsigned char)c)) return false;
    }
    return true;
}

bool Compiler::is_identifier(const string &token) {
    if (token.empty() || !isalpha((unsigned char)token[0])) return false;
    for (char c : token) {
        if (!isalnum((unsigned char)c) && c != '_') return false;
    }
    return true;
}

string Compiler::arithmetic_opcode(const string &op, bool first) {
    if (op == "+") return first ? "ADD" : "ADX";
    if (op == "-") return first ? "SUB" : "SBX";
    if (op == "*") return first ? "MUL" : "MLX";
    if (op == "/") return first ? "DIV" : "DVX";
    if (op == "%") return first ? "MOD" : "MDX";
    return "";
}

/// Returns the data cell name for an operand token (interning literals), or "" on error.
string Compiler::operand_cell(const string &token, bool &ok) {
    ok = true;
    if (is_number(token)) {
        int value = atoi(token.c_str());
        if (value > MAX_VALUE) {
            fail("literal '" + token + "' does not fit in a two digit cell (0-99)");
            ok = false;
            return "";
        }
        return literal_cell(value);
    }
    if (is_identifier(token)) {
        if (!is_variable(token)) {
            fail("variable '" + token + "' used before it was declared with 'let'");
            ok = false;
            return "";
        }
        return token;
    }
    fail("'" + token + "' is not a variable or a number");
    ok = false;
    return "";
}

string Compiler::literal_cell(int value) {
    char name[8];
    snprintf(name, sizeof(name), "$%d", value);                 /// '$' keeps literal cells apart from user variables
    if (!initial_values.count(name)) {
        initial_values[name] = value;
        data_order.push_back(name);
    }
    return name;
}

void Compiler::assignment(const string &target, const vector<string> &expr, const string &source) {

    if (expr.empty() || expr.size() % 2 == 0) {
        fail("expected an expression like 'a', 'a + b' or 'a + b - c'");
        return;
    }

    if (expr.size() == 1) {                                     /// Plain copy: CPY source target
        bool ok;
        string src = operand_cell(expr[0], ok);
        if (!ok) return;
        code.push_back({"CPY", src, target, source});
        return;
    }

    bool ok;
    string first = operand_cell(expr[0], ok);                   /// LOD the first operand into ALU X
    if (!ok) return;
    code.push_back({"LOD", first, "", source});

    for (size_t i = 1; i + 1 < expr.size(); i += 2) {
        string opcode = arithmetic_opcode(expr[i], i == 1);     /// First operation uses ALU X, the rest chain on the accumulator
        if (opcode.empty()) {
            fail("unknown operator '" + expr[i] + "' (use + - * / %)");
            return;
        }
        string cell = operand_cell(expr[i + 1], ok);
        if (!ok) return;
        code.push_back({opcode, cell, "", ""});
    }

    code.push_back({"STO", target, "", ""});                    /// The result is in the accumulator
}

void Compiler::statement(const vector<string> &tokens, const string &source) {

    if (tokens.size() == 1 && tokens[0].size() > 1 && tokens[0].back() == ':') {
        string name = tokens[0].substr(0, tokens[0].size() - 1);
        if (!is_identifier(name)) {
            fail("'" + name + "' is not a valid label name");
            return;
        }
        if (labels.count(name)) {
            fail("label '" + name + "' is already defined");
            return;
        }
        labels[name] = (int)code.size();                        /// The label points at the next instruction
        return;
    }

    if (tokens[0] == "halt") {
        if (tokens.size() != 1) {
            fail("'halt' takes no arguments");
            return;
        }
        code.push_back({"HLT", "", "", source});
        return;
    }

    if (tokens[0] == "goto") {
        if (tokens.size() != 2 || !is_identifier(tokens[1])) {
            fail("expected 'goto LABEL'");
            return;
        }
        code.push_back({"JMP", "@" + tokens[1], "", source});   /// '@' marks a label reference
        return;
    }

    if (tokens[0] == "ifnz") {
        if (tokens.size() != 3 || tokens[1] != "goto" || !is_identifier(tokens[2])) {
            fail("expected 'ifnz goto LABEL'");
            return;
        }
        code.push_back({"JNZ", "@" + tokens[2], "", source});
        return;
    }

    if (tokens[0] == "let") {
        if (tokens.size() < 4 || !is_identifier(tokens[1]) || tokens[2] != "=") {
            fail("expected 'let NAME = expression'");
            return;
        }
        const string &name = tokens[1];
        if (initial_values.count(name)) {
            fail("variable '" + name + "' is already declared");
            return;
        }
        initial_values[name] = 0;
        data_order.push_back(name);

        vector<string> expr(tokens.begin() + 3, tokens.end());
        if (expr.size() == 1 && is_number(expr[0])) {           /// 'let x = 7' becomes the cell's initial VAR value, no code needed
            int value = atoi(expr[0].c_str());
            if (value > MAX_VALUE) {
                fail("literal '" + expr[0] + "' does not fit in a two digit cell (0-99)");
                return;
            }
            initial_values[name] = value;
            return;
        }
        assignment(name, expr, source);
        return;
    }

    if (tokens.size() >= 3 && tokens[1] == "=") {               /// Assignment to an existing variable
        const string &name = tokens[0];
        if (!is_identifier(name)) {
            fail("'" + name + "' is not a valid variable name");
            return;
        }
        if (!is_variable(name)) {
            fail("variable '" + name + "' used before it was declared with 'let'");
            return;
        }
        assignment(name, vector<string>(tokens.begin() + 2, tokens.end()), source);
        return;
    }

    fail("could not understand this statement");
}

bool Compiler::compile(istream &in) {

    string line;
    while (getline(in, line)) {
        lineno++;

        size_t hash = line.find('#');                           /// Strip comments
        string body = (hash == string::npos) ? line : line.substr(0, hash);

        istringstream words(body);
        vector<string> tokens;
        string token;
        while (words >> token) tokens.push_back(token);
        if (tokens.empty()) continue;

        size_t start = body.find_first_not_of(" \t");
        size_t end = body.find_last_not_of(" \t\r");
        statement(tokens, body.substr(start, end - start + 1));
    }

    if (code.empty() || code.back().opcode != "HLT") {          /// Make sure the machine always stops
        code.push_back({"HLT", "", "", "(added by the compiler)"});
    }

    for (auto &label : labels) {                                /// A trailing label points at the compiler's HLT
        if (label.second >= (int)code.size()) label.second = (int)code.size() - 1;
    }

    for (const Instruction &instruction : code) {               /// Check all label references resolve
        if (!instruction.operand1.empty() && instruction.operand1[0] == '@') {
            string name = instruction.operand1.substr(1);
            if (!labels.count(name)) {
                errors.push_back({0, "label '" + name + "' is never defined"});
            }
        }
    }

    int cells = (int)(code.size() + data_order.size());
    if (cells > MEMORY_SIZE) {
        errors.push_back({0, "program needs " + to_string(cells) + " memory cells but the machine only has "
                             + to_string(MEMORY_SIZE)});
    }

    if (!errors.empty()) {
        for (const CompileError &error : errors) {
            if (error.line > 0) cerr << "error (line " << error.line << "): " << error.message << endl;
            else cerr << "error: " << error.message << endl;
        }
        return false;
    }
    return true;
}

map<string, int> Compiler::layout() {

    map<string, int> addresses;
    for (size_t i = 0; i < data_order.size(); i++) {            /// Data cells live directly after the code
        addresses[data_order[i]] = (int)(code.size() + i);
    }
    return addresses;
}

bool Compiler::write_image(ostream &out, const string &source_name) {

    map<string, int> addresses = layout();

    auto resolve = [&](const string &operand) -> int {
        if (operand[0] == '@') return labels[operand.substr(1)];
        return addresses[operand];
    };

    out << "# memory image compiled from " << source_name << " by vnc" << endl;
    out << "# load with: ./emulator <this file>" << endl;

    for (size_t i = 0; i < code.size(); i++) {
        const Instruction &instruction = code[i];
        char cell[8];
        if (instruction.opcode == "HLT") {
            snprintf(cell, sizeof(cell), "HLT##");
        } else if (instruction.opcode == "CPY") {
            snprintf(cell, sizeof(cell), "CPY%02d%02d", resolve(instruction.operand1), resolve(instruction.operand2));
        } else {
            snprintf(cell, sizeof(cell), "%s%02d", instruction.opcode.c_str(), resolve(instruction.operand1));
        }

        char address[4];
        snprintf(address, sizeof(address), "%02d", (int)i);
        out << address << " " << cell;
        if (!instruction.source.empty()) out << string(9 - strlen(cell), ' ') << "# " << instruction.source;
        out << endl;
    }

    for (const string &name : data_order) {
        char address[4], cell[8];
        snprintf(address, sizeof(address), "%02d", addresses[name]);
        snprintf(cell, sizeof(cell), "VAR%02d", initial_values[name]);
        out << address << " " << cell << "    # " << (name[0] == '$' ? "literal " + name.substr(1) : name) << endl;
    }

    cout << "Compiled " << source_name << ": " << code.size() << " instructions, " << data_order.size()
         << " data cells (" << code.size() + data_order.size() << " of " << MEMORY_SIZE << " memory cells used)" << endl;
    return true;
}

static string output_name(const string &input) {
    size_t dot = input.rfind('.');
    size_t slash = input.find_last_of("/\\");
    if (dot == string::npos || (slash != string::npos && dot < slash)) return input + ".vnm";
    return input.substr(0, dot) + ".vnm";
}

int main(int argc, char *argv[]) {

    string input_path;
    string output_path;

    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "-o" && i + 1 < argc) {
            output_path = argv[++i];
        } else if (input_path.empty()) {
            input_path = arg;
        } else {
            cerr << "Usage: vnc program.vn [-o program.vnm]" << endl;
            return 1;
        }
    }

    if (input_path.empty()) {
        cerr << "Usage: vnc program.vn [-o program.vnm]" << endl;
        return 1;
    }
    if (output_path.empty()) output_path = output_name(input_path);

    ifstream in(input_path);
    if (!in) {
        cerr << "error: could not open '" << input_path << "'" << endl;
        return 1;
    }

    Compiler compiler;
    if (!compiler.compile(in)) return 1;

    ofstream out(output_path);
    if (!out) {
        cerr << "error: could not write '" << output_path << "'" << endl;
        return 1;
    }
    compiler.write_image(out, input_path);
    cout << "Wrote " << output_path << endl;
    return 0;
}
