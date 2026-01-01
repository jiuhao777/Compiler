#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"
#include <vector>
#include <memory>
#include <iostream>

// 语法树节点类型
enum class ASTNodeType {
    COMP_UNIT, FUNC_DEF, FUNC_TYPE, VAR_DECL, VAR_DEF,
    BLOCK, STMT, EXPR, LVAL, NUMBER,
    B_TYPE, INIT_VAL, ADD_EXP, MUL_EXP, PRIMARY_EXP,
    REL_EXP, FUNC_F_PARAMS, FUNC_F_PARAM, FUNC_R_PARAMS  // 新增：函数参数相关
};

// 语法树节点
struct ASTNode {
    ASTNodeType type;
    std::string name;
    Token token;  // 如果是词法单元
    int line;
    std::vector<std::shared_ptr<ASTNode>> children;

    ASTNode(ASTNodeType t, const std::string& n, int l)
        : type(t), name(n), line(l) {
    }

    ASTNode(ASTNodeType t, const Token& tok)
        : type(t), token(tok), line(tok.line) {
    }

    void addChild(std::shared_ptr<ASTNode> child) {
        children.push_back(child);
    }
};

class Parser {
private:
    Lexer& lexer;
    Token current_token;
    bool has_error;

    void advance();
    void error(const std::string& message);
    bool match(TokenType expected);

    // 语法规则
    std::shared_ptr<ASTNode> parseCompUnit();
    std::shared_ptr<ASTNode> parseFuncDef();
    std::shared_ptr<ASTNode> parseFuncType();
    std::shared_ptr<ASTNode> parseFuncFParams();    // 新增：函数形参
    std::shared_ptr<ASTNode> parseFuncFParam();     // 新增：单个形参
    std::shared_ptr<ASTNode> parseFuncRParams();    // 新增：函数实参
    std::shared_ptr<ASTNode> parseBlock();
    std::shared_ptr<ASTNode> parseBlockItem();
    std::shared_ptr<ASTNode> parseDecl();
    std::shared_ptr<ASTNode> parseVarDecl();
    std::shared_ptr<ASTNode> parseVarDef();
    std::shared_ptr<ASTNode> parseBType();
    std::shared_ptr<ASTNode> parseStmt();
    std::shared_ptr<ASTNode> parseExp();
    std::shared_ptr<ASTNode> parseRelExp();
    std::shared_ptr<ASTNode> parseAddExp();
    std::shared_ptr<ASTNode> parseMulExp();
    std::shared_ptr<ASTNode> parsePrimaryExp();
    std::shared_ptr<ASTNode> parseLVal();
    std::shared_ptr<ASTNode> parseNumber();
    std::shared_ptr<ASTNode> parseInitVal();

public:
    Parser(Lexer& lexer);

    std::shared_ptr<ASTNode> parse();
    bool hasError() const { return has_error; }

    // 打印语法树
    void printAST(std::shared_ptr<ASTNode> node, int depth = 0);
};

#endif