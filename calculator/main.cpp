#include <cctype>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

constexpr char tokQuit = 'q';
constexpr char tokPrint = ';';
constexpr char tokNum = '8';
constexpr char tokIdent = 'a';
constexpr char tokLet = 'L';

const std::string promptStr = "> ";
const std::string resultStr = "= ";
const std::string declKeyword = "let";
const std::string quitKeyword = "quit";

struct Lexeme {
    char type;
    long long numVal;
    std::string ident;

    Lexeme(char ch) : type{ch}, numVal{0} {}
    Lexeme(char ch, long long val) : type{ch}, numVal{val} {}
    Lexeme(char ch, std::string id) : type{ch}, numVal{0}, ident{std::move(id)} {}
};

struct Symbol {
    std::string ident;
    long long val;
};

class Lexer {
private:
    bool hasBuffered = false;
    Lexeme cached{'\0'};

public:
    void putBack(Lexeme item) {
        if (hasBuffered) {
            throw std::runtime_error("Буфер токенов уже заполнен");
        }
        cached = std::move(item);
        hasBuffered = true;
    }

    void skipUntil(char target) {
        if (hasBuffered && cached.type == target) {
            hasBuffered = false;
            return;
        }
        hasBuffered = false;

        char ch = '\0';
        while (std::cin >> ch) {
            if (ch == target) {
                return;
            }
        }
    }

    Lexeme next() {
        if (hasBuffered) {
            hasBuffered = false;
            return cached;
        }

        char ch = '\0';
        if (!(std::cin >> ch)) {
            return Lexeme{tokQuit};
        }

        switch (ch) {
        case '(':
        case ')':
        case '=':
        case '&':
        case '|':
        case '^':
        case '~':
        case '-':
        case '+':
        case tokPrint:
            return Lexeme{ch};

        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9': {
            std::cin.putback(ch);
            long long val = 0;
            std::cin >> val;
            return Lexeme{tokNum, val};
        }

        default:
            if (std::isalpha(static_cast<unsigned char>(ch)) || ch == '_') {
                std::string word;
                word += ch;
                while (std::cin.get(ch) &&
                       (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_')) {
                    word += ch;
                }
                if (std::cin) {
                    std::cin.putback(ch);
                }

                if (word == declKeyword) {
                    return Lexeme{tokLet};
                }
                if (word == quitKeyword) {
                    return Lexeme{tokQuit};
                }
                return Lexeme{tokIdent, word};
            }
            throw std::runtime_error("Некорректный символ во вводе");
        }
    }
};

class BitwiseParser {
private:
    Lexer lexer;
    std::vector<Symbol> symbols;

    bool exists(const std::string& id) const {
        for (const Symbol& sym : symbols) {
            if (sym.ident == id) {
                return true;
            }
        }
        return false;
    }

    long long lookup(const std::string& id) const {
        for (const Symbol& sym : symbols) {
            if (sym.ident == id) {
                return sym.val;
            }
        }
        throw std::runtime_error("Неизвестная переменная: " + id);
    }

    void define(const std::string& id, long long val) {
        if (exists(id)) {
            throw std::runtime_error("Переменная '" + id + "' уже объявлена");
        }
        symbols.push_back(Symbol{id, val});
    }

    long long factor() {
        Lexeme item = lexer.next();
        switch (item.type) {
        case '(': {
            long long inner = bitwiseOr();
            item = lexer.next();
            if (item.type != ')') {
                throw std::runtime_error("Ожидалась ')'");
            }
            return inner;
        }
        case tokNum:
            return item.numVal;
        case tokIdent:
            return lookup(item.ident);
        case '~':
            return ~factor();
        case '-':
            return -factor();
        case '+':
            return +factor();
        default:
            throw std::runtime_error("Ожидалось число, переменная или '('");
        }
    }

    long long bitwiseAnd() {
        long long acc = factor();
        while (true) {
            Lexeme item = lexer.next();
            if (item.type == '&') {
                acc &= factor();
            } else {
                lexer.putBack(item);
                return acc;
            }
        }
    }

    long long bitwiseXor() {
        long long acc = bitwiseAnd();
        while (true) {
            Lexeme item = lexer.next();
            if (item.type == '^') {
                acc ^= bitwiseAnd();
            } else {
                lexer.putBack(item);
                return acc;
            }
        }
    }

    long long bitwiseOr() {
        long long acc = bitwiseXor();
        while (true) {
            Lexeme item = lexer.next();
            if (item.type == '|') {
                acc |= bitwiseXor();
            } else {
                lexer.putBack(item);
                return acc;
            }
        }
    }

    long long varDecl() {
        Lexeme item = lexer.next();
        if (item.type != tokIdent) {
            throw std::runtime_error("Ожидалось имя переменной после 'let'");
        }

        std::string id = item.ident;
        if (exists(id)) {
            throw std::runtime_error("Переменная '" + id + "' уже объявлена");
        }

        item = lexer.next();
        if (item.type != '=') {
            throw std::runtime_error("Ожидался знак '=' в объявлении " + id);
        }

        long long val = bitwiseOr();
        define(id, val);
        return val;
    }

    long long evalStatement() {
        Lexeme item = lexer.next();
        if (item.type == tokLet) {
            return varDecl();
        }
        lexer.putBack(item);
        return bitwiseOr();
    }

public:
    BitwiseParser() {
        define("true", 1);
        define("false", 0);
    }

    void execute() {
        while (true) {
            try {
                std::cout << promptStr;
                Lexeme item = lexer.next();
                while (item.type == tokPrint) {
                    item = lexer.next();
                }
                if (item.type == tokQuit) {
                    return;
                }

                lexer.putBack(item);
                long long result = evalStatement();

                Lexeme trailing = lexer.next();
                if (trailing.type == tokPrint) {
                    std::cout << resultStr << result << '\n';
                } else {
                    lexer.putBack(trailing);
                    throw std::runtime_error("Ожидалась ';' в конце выражения");
                }
            } catch (const std::runtime_error& err) {
                std::cerr << "Ошибка: " << err.what() << '\n';
                lexer.skipUntil(tokPrint);
            }
        }
    }
};

int main() {
    BitwiseParser parser;
    parser.execute();
    return 0;
}