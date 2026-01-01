#pragma once
#ifndef LEXER_H
#define LEXER_H

#include <string>
#include <vector>
#include <fstream>
#include <unordered_map>
#include <memory>

// 词法单元类型
enum class TokenType {
    // 关键字
    INT, FLOAT, VOID, IF, ELSE, WHILE, BREAK, CONTINUE, RETURN,
    // 标识符和常量
    IDENT, INT_CONST, FLOAT_CONST,
    // 运算符
    ASSIGN, PLUS, MINUS, MUL, DIV, MOD,
    EQ, NEQ, LT, GT, LEQ, GEQ,
    // 分隔符
    LPAREN, RPAREN, LBRACE, RBRACE, LBRACKET, RBRACKET,
    SEMICOLON, COMMA,
    // 其他
    END_OF_FILE, ERROR
};

// 词法单元结构
struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;

    // 添加默认构造函数
    Token() : type(TokenType::ERROR), value(""), line(0), column(0) {}

    // 现有的构造函数
    Token(TokenType t, const std::string& v, int l, int c)
        : type(t), value(v), line(l), column(c) {
    }

    std::string typeToString() const;
};

class Lexer {
private:
    std::ifstream file;
    std::string filename;
    int line;
    int column;
    char current_char;
    bool has_error;

    void advance();
    char peek();
    void skipWhitespace();
    void skipComment();

    Token parseNumber();
    Token parseIdentifier();
    Token parseString();
    Token parseOperator();

public:
    Lexer(const std::string& filename);
    ~Lexer();

    Token getNextToken();
    bool hasError() const { return has_error; }

    // 工具函数
    static bool isKeyword(const std::string& str);
    static TokenType getKeywordType(const std::string& str);

    // 删除复制构造函数和赋值运算符
    Lexer(const Lexer&) = delete;
    Lexer& operator=(const Lexer&) = delete;
};

#endif