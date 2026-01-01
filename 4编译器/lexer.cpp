#include "lexer.h"
#include <cctype>
#include <iostream>
#include <sstream>

//将TokenType枚举值转换为可读字符串（如TokenType::INT → "INTTK"）
std::string Token::typeToString() const {
    static std::unordered_map<TokenType, std::string> typeMap = {
        {TokenType::INT, "INTTK"}, {TokenType::FLOAT, "FLOATTK"},
        {TokenType::VOID, "VOIDTK"}, {TokenType::IF, "IFTK"},
        {TokenType::ELSE, "ELSETK"}, {TokenType::WHILE, "WHILETK"},
        {TokenType::BREAK, "BREAKTK"}, {TokenType::CONTINUE, "CONTINUETK"},
        {TokenType::RETURN, "RETURNTK"}, {TokenType::IDENT, "ID"},
        {TokenType::INT_CONST, "INTCON"}, {TokenType::FLOAT_CONST, "FLOATCON"},
        {TokenType::ASSIGN, "ASSIGN"}, {TokenType::PLUS, "PLUS"},
        {TokenType::MINUS, "MINUS"}, {TokenType::MUL, "MUL"},
        {TokenType::DIV, "DIV"}, {TokenType::MOD, "MOD"},
        {TokenType::EQ, "EQL"}, {TokenType::NEQ, "NEQ"},
        {TokenType::LT, "LSS"}, {TokenType::GT, "GRE"},
        {TokenType::LEQ, "LEQ"}, {TokenType::GEQ, "GEQ"},
        {TokenType::LPAREN, "LPARENT"}, {TokenType::RPAREN, "RPARENT"},
        {TokenType::LBRACE, "LBRACE"}, {TokenType::RBRACE, "RBRACE"},
        {TokenType::LBRACKET, "LBRACKET"}, {TokenType::RBRACKET, "RBRACKET"},
        {TokenType::SEMICOLON, "SEMICN"}, {TokenType::COMMA, "COMMA"},
        {TokenType::END_OF_FILE, "EOF"}
    };
    return typeMap.count(type) ? typeMap.at(type) : "UNKNOWN";
}

//Lexer构造函数
Lexer::Lexer(const std::string& filename)
    : filename(filename), line(1), column(0), has_error(false) {
    file.open(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }
    advance();
}

//析构函数
Lexer::~Lexer() {
    if (file.is_open()) {
        file.close();
    }
}

//读取文件的下一个字符，更新行号 / 列号
void Lexer::advance() {
    if (file.get(current_char)) {
        column++;
        if (current_char == '\n') {
            line++;
            column = 0;
        }
    }
    else {
        current_char = '\0';
    }
}

//查看下一个字符，但不移动解析指针（“预读”）
char Lexer::peek() {
    char next = file.peek();
    return next != EOF ? next : '\0';
}

//跳过空白字符（空格、制表符、换行符等），不生成 Token
void Lexer::skipWhitespace() {
    while (isspace(current_char) && current_char != '\0') {
        advance();
    }
}

//跳过单行注释（//）和多行注释（/* */），处理未闭合注释的错误
void Lexer::skipComment() {
    if (current_char == '/') {
        if (peek() == '/') {
            // 单行注释
            while (current_char != '\n' && current_char != '\0') {
                advance();
            }
        }
        else if (peek() == '*') {
            // 多行注释
            advance(); // 跳过 '/'
            advance(); // 跳过 '*'
            while (true) {
                //// 分支1：文件结束（注释未闭合）
                if (current_char == '\0') {
                    has_error = true;
                    std::cout << "Error type A at line " << line
                        << ": Unclosed comment" << std::endl;
                    break;
                }
                if (current_char == '*' && peek() == '/') {
                    advance(); // 跳过 '*'
                    advance(); // 跳过 '/'
                    break;
                }
                advance();
            }
        }
    }
}

//解析数字（十六进制、八进制、十进制整数，浮点数），生成INT_CONST/FLOAT_CONST Token，处理数字格式错误
Token Lexer::parseNumber() {
    std::string number;
    int start_line = line;
    int start_column = column;

    // 处理十六进制
    if (current_char == '0' && (peek() == 'x' || peek() == 'X')) {
        number += current_char;
        advance(); // 跳过 '0'
        number += current_char;
        advance(); // 跳过 'x' 或 'X'

        // 检查第一个字符是否是有效的十六进制数字
        if (!isxdigit(current_char)) {
            has_error = true;
            // 收集所有无效字符用于错误信息
            while (isalnum(current_char) || current_char == '_') {
                number += current_char;
                advance();
            }
            std::cout << "Error type A at line " << start_line
                << ": Illegal hexadecimal number '" << number << "'" << std::endl;
            return Token(TokenType::ERROR, number, start_line, start_column);
        }

        // 收集有效的十六进制数字
        while (isxdigit(current_char)) {
            number += current_char;
            advance();
        }

        // 检查后面是否有无效字符
        if (isalnum(current_char) || current_char == '_') {
            has_error = true;
            // 收集所有无效字符
            std::string invalid_number = number;
            while (isalnum(current_char) || current_char == '_') {
                invalid_number += current_char;
                advance();
            }
            std::cout << "Error type A at line " << start_line
                << ": Illegal hexadecimal number '" << invalid_number << "'" << std::endl;
            return Token(TokenType::ERROR, invalid_number, start_line, start_column);
        }

        // 转换为十进制
        unsigned int value;
        std::stringstream ss;
        ss << std::hex << number.substr(2);
        ss >> value;
        return Token(TokenType::INT_CONST, std::to_string(value), start_line, start_column);
    }

    // 处理八进制或十进制
    while (isdigit(current_char)) {
        number += current_char;
        advance();
    }

    // 检查八进制有效性
    if (number.length() > 1 && number[0] == '0') {
        for (char c : number) {
            if (c >= '8') {
                has_error = true;
                std::cout << "Error type A at line " << line
                    << ": Illegal octal number '" << number << "'" << std::endl;
                return Token(TokenType::ERROR, number, start_line, start_column);
            }
        }
        // 转换为十进制
        unsigned int value;
        std::stringstream ss;
        ss << std::oct << number;
        ss >> value;
        return Token(TokenType::INT_CONST, std::to_string(value), start_line, start_column);
    }

    // 处理浮点数（选做）
    if (current_char == '.') {
        number += current_char;
        advance();

        while (isdigit(current_char)) {
            number += current_char;
            advance();
        }

        return Token(TokenType::FLOAT_CONST, number, start_line, start_column);
    }

    // 如果是纯十进制数字
    if (!number.empty()) {
        return Token(TokenType::INT_CONST, number, start_line, start_column);
    }

    // 如果没有识别到数字，返回错误
    has_error = true;
    return Token(TokenType::ERROR, "", start_line, start_column);
}

//解析标识符（变量名 / 函数名）或关键字，生成IDENT/ 关键字 Token
Token Lexer::parseIdentifier() {
    std::string identifier;
    int start_line = line;
    int start_column = column;

    while (isalnum(current_char) || current_char == '_') {
        identifier += current_char;
        advance();
    }

    if (isKeyword(identifier)) {
        return Token(getKeywordType(identifier), identifier, start_line, start_column);
    }

    return Token(TokenType::IDENT, identifier, start_line, start_column);
}

//解析运算符和分隔符，生成对应 Token（支持单 / 双字符运算符）
Token Lexer::parseOperator() {
    int start_line = line;
    int start_column = column;
    std::string op(1, current_char);

    switch (current_char) {
    case '=':
        advance();
        if (current_char == '=') {
            op += current_char;
            advance();
            return Token(TokenType::EQ, op, start_line, start_column);
        }
        return Token(TokenType::ASSIGN, op, start_line, start_column);

    case '!':
        advance();
        if (current_char == '=') {
            op += current_char;
            advance();
            return Token(TokenType::NEQ, op, start_line, start_column);
        }
        break;

    case '<':
        advance();
        if (current_char == '=') {
            op += current_char;
            advance();
            return Token(TokenType::LEQ, op, start_line, start_column);
        }
        return Token(TokenType::LT, op, start_line, start_column);

    case '>':
        advance();
        if (current_char == '=') {
            op += current_char;
            advance();
            return Token(TokenType::GEQ, op, start_line, start_column);
        }
        return Token(TokenType::GT, op, start_line, start_column);

    case '+': advance(); return Token(TokenType::PLUS, op, start_line, start_column);
    case '-': advance(); return Token(TokenType::MINUS, op, start_line, start_column);
    case '*': advance(); return Token(TokenType::MUL, op, start_line, start_column);
    case '/': advance(); return Token(TokenType::DIV, op, start_line, start_column);
    case '%': advance(); return Token(TokenType::MOD, op, start_line, start_column);

    case '(': advance(); return Token(TokenType::LPAREN, op, start_line, start_column);
    case ')': advance(); return Token(TokenType::RPAREN, op, start_line, start_column);
    case '{': advance(); return Token(TokenType::LBRACE, op, start_line, start_column);
    case '}': advance(); return Token(TokenType::RBRACE, op, start_line, start_column);
    case '[': advance(); return Token(TokenType::LBRACKET, op, start_line, start_column);
    case ']': advance(); return Token(TokenType::RBRACKET, op, start_line, start_column);
    case ';': advance(); return Token(TokenType::SEMICOLON, op, start_line, start_column);
    case ',': advance(); return Token(TokenType::COMMA, op, start_line, start_column);
    }

    return Token(TokenType::ERROR, op, start_line, start_column);
}

//词法分析器的核心入口，生成下一个合法 Token（或错误 Token）
Token Lexer::getNextToken() {
    while (current_char != '\0') {
        // 跳过空白字符
        if (isspace(current_char)) {
            skipWhitespace();
            continue;
        }

        // 处理注释
        if (current_char == '/') {
            if (peek() == '/' || peek() == '*') {
                skipComment();
                continue;
            }
        }

        // 数字
        if (isdigit(current_char)) {
            return parseNumber();
        }

        // 标识符或关键字
        if (isalpha(current_char) || current_char == '_') {
            return parseIdentifier();
        }

        // 运算符和分隔符
        if (strchr("=!<>+-*/%(){}[];,", current_char)) {
            return parseOperator();
        }

        // 非法字符
        has_error = true;
        std::string invalid_char(1, current_char);
        int error_line = line;
        int error_column = column;
        advance();
        std::cout << "Error type A at line " << error_line
            << ": Invalid character '" << invalid_char << "'" << std::endl;
        return Token(TokenType::ERROR, invalid_char, error_line, error_column);
    }

    return Token(TokenType::END_OF_FILE, "", line, column);
}

//判断字符串是否为 SysY 关键字
bool Lexer::isKeyword(const std::string& str) {
    static const std::unordered_map<std::string, TokenType> keywords = {
        {"int", TokenType::INT}, {"float", TokenType::FLOAT}, {"void", TokenType::VOID},
        {"if", TokenType::IF}, {"else", TokenType::ELSE}, {"while", TokenType::WHILE},
        {"break", TokenType::BREAK}, {"continue", TokenType::CONTINUE},
        {"return", TokenType::RETURN}
    };
    return keywords.count(str) > 0;
}

//根据关键字字符串返回对应的TokenType
TokenType Lexer::getKeywordType(const std::string& str) {
    static const std::unordered_map<std::string, TokenType> keywords = {
        {"int", TokenType::INT}, {"float", TokenType::FLOAT}, {"void", TokenType::VOID},
        {"if", TokenType::IF}, {"else", TokenType::ELSE}, {"while", TokenType::WHILE},
        {"break", TokenType::BREAK}, {"continue", TokenType::CONTINUE},
        {"return", TokenType::RETURN}
    };
    return keywords.at(str);
}