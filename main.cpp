#include "global.h"
#include "lexer.h"
#include "parser.h"
#include "optimizer.h"
#include <fstream>
#include <sstream>
#include <iomanip>

using namespace std;

// Definition of global symbol table
SymbolTable symTable;
std::map<std::string, StructType*> structRegistry;

// Get operand string for MASM
// e.g. "10", "[ebp-4]", "myVar"
std::string getOperand(std::string v) {
    if (v.empty()) return "";
    
    // Literal numbers (include negative)
    if (isdigit(v[0]) || (v.length() > 1 && v[0] == '-')) return v;
    
    // Look up in symbol registry (temps, locals, params)
    Symbol* s = symTable.getByUniqueName(v);
    if (s) {
        return s->asmName;
    }
    
    // Fallback: assume it's a global label or literal that wasn't caught
    return v;
}

// Token类型名称映射
string getTokenTypeName(TokenType type) {
    switch(type) {
        case TOK_INT: return "TYPE";
        case TOK_FLOAT: return "TYPE";
        case TOK_STRUCT: return "STRUCT";
        case TOK_IF: return "IF";
        case TOK_ELSE: return "ELSE";
        case TOK_WHILE: return "WHILE";
        case TOK_FOR: return "FOR";
        case TOK_BREAK: return "BREAK";
        case TOK_CONTINUE: return "CONTINUE";
        case TOK_READ: return "READ";
        case TOK_WRITE: return "WRITE";
        case TOK_RETURN: return "RETURN";
        case TOK_ID: return "ID";
        case TOK_INT_LIT: return "NUMBER";
        case TOK_FLOAT_LIT: return "FLOAT_NUM";
        case TOK_PLUS: return "ADD";
        case TOK_MINUS: return "MINUS";
        case TOK_STAR: return "MULTIPLY";
        case TOK_DIV: return "DIVIDE";
        case TOK_MOD: return "MOD";
        case TOK_XOR: return "XOR";
        case TOK_ASSIGN: return "ASSIGN";
        case TOK_EQ: return "EQUAL";
        case TOK_NEQ: return "NOT_EQUAL";
        case TOK_LT: return "LESS";
        case TOK_GT: return "GREATER";
        case TOK_LEQ: return "LESS_EQUAL";
        case TOK_GEQ: return "GREATER_EQUAL";
        case TOK_AND: return "AND";
        case TOK_OR: return "OR";
        case TOK_NOT: return "NOT";
        case TOK_ADDR: return "ADDRESS";
        case TOK_SEMI: return "SEMICOLON";
        case TOK_COMMA: return "COMMA";
        case TOK_LPAREN: return "LP";
        case TOK_RPAREN: return "RP";
        case TOK_LBRACE: return "LBRACE";
        case TOK_RBRACE: return "RBRACE";
        case TOK_LBRACKET: return "LBRACKET";
        case TOK_RBRACKET: return "RBRACKET";
        case TOK_DOT: return "DOT";
        case TOK_ARROW: return "ARROW";
        default: return "UNKNOWN";
    }
}

void printLexicalAnalysis(const string& source) {
    cout << "\n========================================" << endl;
    cout << "  词法分析结果 (Lexical Analysis)" << endl;
    cout << "========================================\n" << endl;
    
    cout << left << setw(20) << "单词(Token)" 
         << setw(15) << "词素(Lexeme)" 
         << setw(20) << "属性(Attribute)" << endl;
    cout << string(55, '-') << endl;
    
    Lexer lexer(source);
    Token tok;
    
    while ((tok = lexer.getNextToken()).type != TOK_EOF) {
        string tokenName = getTokenTypeName(tok.type);
        cout << left << setw(20) << tokenName 
             << setw(15) << tok.lexeme 
             << setw(20) << "" << endl;
    }
    cout << endl;
}

void genAssembly() {
    std::cout << "\n\n========================================" << endl;
    std::cout << "  x86 Assembly Generation (MASM)" << endl;
    std::cout << "========================================\n" << endl;

    std::cout << ".386\n.model flat, stdcall\noption casemap:none\n";
    std::cout << "include \\masm32\\include\\masm32.inc\n";
    std::cout << "include \\masm32\\include\\kernel32.inc\n";
    std::cout << "include \\masm32\\include\\msvcrt.inc\n"; 
    std::cout << "includelib \\masm32\\lib\\masm32.lib\n";
    std::cout << "includelib \\masm32\\lib\\kernel32.lib\n";
    std::cout << "includelib \\masm32\\lib\\msvcrt.lib\n\n";

    // 1. Data Section
    std::cout << ".DATA\n";
    for (const auto& var : symTable.allVariables) {
        std::cout << "    " << var << " DWORD 0\n";
    }
    std::cout << "    fmt_in db \"%d\", 0\n";
    std::cout << "    fmt_out db \"%d\", 0ah, 0\n";
    std::cout << "    tmp_buf DWORD ?\n";
    
    // 2. Code Section
    std::cout << "\n.CODE\nstart:\n";
    
    bool hasMain = false;
    for(const auto& q : quads) {
        if (q.op == "FUNC_BEGIN" && q.arg1 == "main") hasMain = true;
    }
    
    if (hasMain) {
        std::cout << "    call main\n";
        std::cout << "    invoke ExitProcess, 0\n";
    }

    for (const auto& q : quads) {
        std::cout << "; " << "(" << q.op << ", " << q.arg1 << ", " << q.arg2 << ", " << q.res << ")\n";

        if (q.op == "FUNC_BEGIN") {
            std::cout << q.arg1 << " PROC\n";
            std::cout << "    push ebp\n";
            std::cout << "    mov ebp, esp\n";
            int frameSize = std::stoi(q.arg2);
            if (frameSize > 0)
                std::cout << "    sub esp, " << frameSize << "\n";
        }
        else if (q.op == "FUNC_END") {
            std::cout << "    mov esp, ebp\n";
            std::cout << "    pop ebp\n";
            std::cout << "    ret\n";
            std::cout << q.arg1 << " ENDP\n";
        }
        else if (q.op == "RETURN") {
            if (q.arg1 != "_") {
                std::string op = getOperand(q.arg1);
                std::cout << "    mov eax, " << op << "\n";
            }
            std::cout << "    mov esp, ebp\n";
            std::cout << "    pop ebp\n";
            std::cout << "    ret\n";
        }
        else if (q.op == "PARAM") {
            std::string op = getOperand(q.arg1);
            std::cout << "    push " << op << "\n";
        }
        else if (q.op == "CALL") {
            std::string funcName = q.arg1;
            int argCount = std::stoi(q.arg2);
            std::cout << "    call " << funcName << "\n";
            if (argCount > 0)
                std::cout << "    add esp, " << (argCount * 4) << "\n";
            if (q.res != "_") {
                 std::string res = getOperand(q.res);
                 std::cout << "    mov " << res << ", eax\n";
            }
        }
        else if (q.op == "=") {
            std::string src = getOperand(q.arg1);
            std::string dst = getOperand(q.res);
            std::cout << "    mov eax, " << src << "\n";
            std::cout << "    mov " << dst << ", eax\n";
        }
        else if (q.op == "+") {
            std::cout << "    mov eax, " << getOperand(q.arg1) << "\n";
            std::cout << "    add eax, " << getOperand(q.arg2) << "\n";
            std::cout << "    mov " << getOperand(q.res) << ", eax\n";
        }
        else if (q.op == "-") {
            std::cout << "    mov eax, " << getOperand(q.arg1) << "\n";
            std::cout << "    sub eax, " << getOperand(q.arg2) << "\n";
            std::cout << "    mov " << getOperand(q.res) << ", eax\n";
        }
        else if (q.op == "*") {
            std::cout << "    mov eax, " << getOperand(q.arg1) << "\n";
            std::cout << "    imul eax, " << getOperand(q.arg2) << "\n";
            std::cout << "    mov " << getOperand(q.res) << ", eax\n";
        }
        else if (q.op == "/") {
            std::cout << "    mov eax, " << getOperand(q.arg1) << "\n";
            std::cout << "    cdq\n";
            std::cout << "    mov ebx, " << getOperand(q.arg2) << "\n";
            std::cout << "    idiv ebx\n";
            std::cout << "    mov " << getOperand(q.res) << ", eax\n";
        }
        else if (q.op == "LABEL") {
            std::cout << q.arg1 << ":\n";
        }
        else if (q.op == "JMP") {
            std::cout << "    jmp " << q.res << "\n";
        }
        else if (q.op == "JZ") {
            std::cout << "    mov eax, " << getOperand(q.arg1) << "\n";
            std::cout << "    cmp eax, 0\n";
            std::cout << "    je " << q.res << "\n";
        }
        else if (q.op == "WRITE") {
            std::cout << "    invoke crt_printf, addr fmt_out, " << getOperand(q.arg1) << "\n";
        }
        else if (q.op == "READ") {
             std::cout << "    invoke crt_scanf, addr fmt_in, addr tmp_buf\n";
             std::cout << "    mov eax, tmp_buf\n";
             std::cout << "    mov " << getOperand(q.arg1) << ", eax\n";
        }
        else if (q.op == ">" || q.op == "<" || q.op == "==" || q.op == "!=" || q.op == ">=" || q.op == "<=") {
             std::cout << "    mov eax, " << getOperand(q.arg1) << "\n";
             std::cout << "    cmp eax, " << getOperand(q.arg2) << "\n";
             std::string setOp = "setne";
             if (q.op == "==") setOp = "sete";
             if (q.op == "!=") setOp = "setne";
             if (q.op == ">") setOp = "setg";
             if (q.op == "<") setOp = "setl";
             if (q.op == ">=") setOp = "setge";
             if (q.op == "<=") setOp = "setle";
             std::cout << "    " << setOp << " al\n";
             std::cout << "    movzx eax, al\n";
             std::cout << "    mov " << getOperand(q.res) << ", eax\n";
        }
    }
    
    if (!hasMain) {
        std::cout << "    invoke ExitProcess, 0\n";
    }
    std::cout << "end start\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Usage: compiler <file>" << endl;
        return 1;
    }

    ifstream file(argv[1]);
    if (!file) {
        cerr << "Cannot open file: " << argv[1] << endl;
        return 1;
    }

    stringstream buffer;
    buffer << file.rdbuf();
    string source = buffer.str();

    try {
        printLexicalAnalysis(source);
        
        Lexer lexer(source);
        Parser parser(lexer);
        parser.parseProgram();
        
        cout << "\n========================================" << endl;
        cout << "  Intermediate Code (Quads)" << endl;
        cout << "========================================\n" << endl;
        
        for(const auto& q : quads) {
            cout << "(" << q.op << ", " << q.arg1 << ", " << q.arg2 << ", " << q.res << ")" << endl;
        }
        
        OptimizationStats stats = optimizeQuads();
        
        cout << "\n========================================" << endl;
        cout << "  Optimized Code" << endl;
        cout << "========================================\n" << endl;
        
         for(const auto& q : quads) {
            cout << "(" << q.op << ", " << q.arg1 << ", " << q.arg2 << ", " << q.res << ")" << endl;
        }

        genAssembly();
        
    } catch (const exception& e) {
        cerr << "\n[Error] " << e.what() << endl;
        return 1;
    }

    return 0;
}