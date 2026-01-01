#include "parser.h"
#include <sstream>
#include <iostream>
#include <unordered_map>

// Token类型转字符串的辅助函数
std::string tokenTypeToString(TokenType type) {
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

//构造函数
Parser::Parser(Lexer& lexer_ref)
    : lexer(lexer_ref), has_error(false) {
    current_token = lexer.getNextToken();
}

//读取下一个 Token，更新current_token（语法分析的 “Token 指针移动” 核心）
void Parser::advance() {
    current_token = lexer.getNextToken();
}

//标记语法错误，输出标准化的错误提示
void Parser::error(const std::string& message) {
    has_error = true;
    std::cout << "Error type B at line " << current_token.line
        << ": " << message << std::endl;
}

//判断当前 Token 是否符合预期类型
bool Parser::match(TokenType expected) {
    return current_token.type == expected;
}

//语法分析的总入口，触发顶层语法规则解析，校验文件结束
std::shared_ptr<ASTNode> Parser::parse() {
    auto root = parseCompUnit();

    if (!match(TokenType::END_OF_FILE)) {
        error("Unexpected tokens at end of file");
    }

    return root;
}

//解析 SysY 的顶层规则CompUnit → {FuncDef}（编译单元由一个或多个函数定义组成）
std::shared_ptr<ASTNode> Parser::parseCompUnit() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::COMP_UNIT, "CompUnit", current_token.line);

    // CompUnit → {FuncDef}
    // 解析至少一个函数定义
    if (match(TokenType::INT) || match(TokenType::FLOAT) || match(TokenType::VOID)) {
        node->addChild(parseFuncDef());
    }
    else {
        error("Expected function definition");
        return node;
    }

    // 继续解析其他函数定义
    while (match(TokenType::INT) || match(TokenType::FLOAT) || match(TokenType::VOID)) {
        node->addChild(parseFuncDef());
    }

    return node;
}

//解析函数定义规则FuncDef → FuncType Ident '(' [FuncFParams] ')' Block
//解析函数并创建函数的结构树
std::shared_ptr<ASTNode> Parser::parseFuncDef() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::FUNC_DEF, "FuncDef", current_token.line);

    // FuncType Ident '(' [FuncFParams] ')' Block
    //FuncType（返回类型）
    node->addChild(parseFuncType());

    //Ident（函数名）
    if (match(TokenType::IDENT)) {
        auto ident_node = std::make_shared<ASTNode>(ASTNodeType::LVAL, "Ident", current_token.line);
        ident_node->addChild(std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token));
        node->addChild(ident_node);
        advance();
    }
    else {
        error("Expected function name");
    }

    //(（左括号）
    if (match(TokenType::LPAREN)) {
        auto lparen_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(lparen_node);
        advance();
    }
    else {
        error("Expected '('");
    }

    // 解析函数形参（可能为空）；FuncFParams（参数列表，可选）
    if (match(TokenType::INT) || match(TokenType::FLOAT)) {
        node->addChild(parseFuncFParams());
    }
    // 如果没有参数，什么都不做

    //   )（右括号）
    if (match(TokenType::RPAREN)) {
        auto rparen_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(rparen_node);
        advance();
    }
    else {
        error("Expected ')'");
    }

    node->addChild(parseBlock());

    return node;
}

//解析函数（返回）类型规则FuncType → int | float | void
std::shared_ptr<ASTNode> Parser::parseFuncType() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::FUNC_TYPE, "FuncType", current_token.line);

    if (match(TokenType::INT) || match(TokenType::FLOAT) || match(TokenType::VOID)) {
        auto btype_node = std::make_shared<ASTNode>(ASTNodeType::B_TYPE, "BType", current_token.line);
        btype_node->addChild(std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token));
        node->addChild(btype_node);
        advance();
    }
    else {
        error("Expected type specifier (int, float, or void)");
    }

    return node;
}

//解析函数形参列表FuncFParams → FuncFParam { ',' FuncFParam }
std::shared_ptr<ASTNode> Parser::parseFuncFParams() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::FUNC_F_PARAMS, "FuncFParams", current_token.line);

    // FuncFParams → FuncFParam { ',' FuncFParam }
    node->addChild(parseFuncFParam());

    while (match(TokenType::COMMA)) {
        auto comma_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(comma_node);
        advance();
        node->addChild(parseFuncFParam());
    }

    return node;
}

//解析单个函数形参FuncFParam → BType Ident
std::shared_ptr<ASTNode> Parser::parseFuncFParam() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::FUNC_F_PARAM, "FuncFParam", current_token.line);

    // FuncFParam → BType Ident
    node->addChild(parseBType());

    if (match(TokenType::IDENT)) {
        auto ident_node = std::make_shared<ASTNode>(ASTNodeType::LVAL, "Ident", current_token.line);
        ident_node->addChild(std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token));
        node->addChild(ident_node);
        advance();
    }
    else {
        error("Expected parameter name");
    }

    return node;
}

//解析函数实参列表FuncRParams → Exp { ',' Exp }
std::shared_ptr<ASTNode> Parser::parseFuncRParams() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::FUNC_R_PARAMS, "FuncRParams", current_token.line);

    // FuncRParams → Exp { ',' Exp }
    node->addChild(parseExp());

    while (match(TokenType::COMMA)) {
        auto comma_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(comma_node);
        advance();
        node->addChild(parseExp());
    }

    return node;
}

//解析代码块规则Block → '{' BlockItem * '}'
std::shared_ptr<ASTNode> Parser::parseBlock() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::BLOCK, "Block", current_token.line);

    //匹配  ‘{’
    if (match(TokenType::LBRACE)) {
        auto lbrace_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(lbrace_node);
        advance();
    }
    else {
        error("Expected '{'");
        return node;
    }

    // 循环遍历里面的代码，Block → '{' BlockItem* '}'
    while (!match(TokenType::RBRACE) && !match(TokenType::END_OF_FILE)) {
        node->addChild(parseBlockItem());
    }

    //匹配  ‘}’
    if (match(TokenType::RBRACE)) {
        auto rbrace_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(rbrace_node);
        advance();
    }
    else {
        error("Expected '}'");
    }

    return node;
}

//解析代码块元素BlockItem → Decl | Stmt
std::shared_ptr<ASTNode> Parser::parseBlockItem() {
    // BlockItem → Decl | Stmt
    //代码块中的单个元素（BlockItem），要么是一个声明（Decl），要么是一个语句（Stmt）
    if (match(TokenType::INT) || match(TokenType::FLOAT)) {
        return parseDecl();
    }
    else {
        return parseStmt();
    }
}

//解析声明规则Decl → VarDecl（简化版，只支持变量声明）
std::shared_ptr<ASTNode> Parser::parseDecl() {
    // Decl → VarDecl
    return parseVarDecl();
}

//解析变量定义 VarDef → Ident [ '=' InitVal ]
std::shared_ptr<ASTNode> Parser::parseVarDecl() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::VAR_DECL, "VarDecl", current_token.line);

    // BType VarDef { ',' VarDef } ';'
    node->addChild(parseBType());
    node->addChild(parseVarDef());

    while (match(TokenType::COMMA)) {
        auto comma_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(comma_node);
        advance();
        node->addChild(parseVarDef());
    }

    if (match(TokenType::SEMICOLON)) {
        auto semicolon_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(semicolon_node);
        advance();
    }
    else {
        error("Expected ';'");
    }

    return node;
}

//解析变量定义VarDef → Ident [ '=' InitVal ]
std::shared_ptr<ASTNode> Parser::parseVarDef() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::VAR_DEF, "VarDef", current_token.line);

    if (match(TokenType::IDENT)) {
        auto ident_node = std::make_shared<ASTNode>(ASTNodeType::LVAL, "Ident", current_token.line);
        ident_node->addChild(std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token));
        node->addChild(ident_node);
        advance();
    }
    else {
        error("Expected variable name");
    }

    // 可选的初始化
    if (match(TokenType::ASSIGN)) {
        auto assign_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(assign_node);
        advance();
        node->addChild(parseInitVal());
    }

    return node;
}

//解析基本类型BType → int | float
std::shared_ptr<ASTNode> Parser::parseBType() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::B_TYPE, "BType", current_token.line);

    if (match(TokenType::INT) || match(TokenType::FLOAT)) {
        auto type_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(type_node);
        advance();
    }
    else {
        error("Expected type (int or float)");
    }

    return node;
}

//解析所有语句类型（SysY 的核心流程控制逻辑），覆盖：代码块（{ ... }）、if 语句、while 语句、return 语句、赋值语句、空语句、表达式语句；
std::shared_ptr<ASTNode> Parser::parseStmt() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::STMT, "Stmt", current_token.line);

    //{ → 解析代码块（parseBlock()）
    if (match(TokenType::LBRACE)) {
        // Block
        node->addChild(parseBlock());
    }
    //if → 解析if (Exp) Stmt [else Stmt]，递归解析条件表达式和分支语句
    else if (match(TokenType::IF)) {
        // 'if' '(' Exp ')' Stmt ['else' Stmt]
        auto if_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(if_node);
        advance();

        if (match(TokenType::LPAREN)) {
            auto lparen_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
            node->addChild(lparen_node);
            advance();
        }
        else {
            error("Expected '(' after if");
        }

        node->addChild(parseExp());

        if (match(TokenType::RPAREN)) {
            auto rparen_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
            node->addChild(rparen_node);
            advance();
        }
        else {
            error("Expected ')' after if condition");
        }

        node->addChild(parseStmt());

        if (match(TokenType::ELSE)) {
            auto else_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
            node->addChild(else_node);
            advance();
            node->addChild(parseStmt());
        }
    }
    //while → 解析while (Exp) Stmt，递归解析循环条件和循环体
    else if (match(TokenType::WHILE)) {
        // 'while' '(' Exp ')' Stmt
        auto while_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(while_node);
        advance();

        if (match(TokenType::LPAREN)) {
            auto lparen_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
            node->addChild(lparen_node);
            advance();
        }
        else {
            error("Expected '(' after while");
        }

        node->addChild(parseExp());

        if (match(TokenType::RPAREN)) {
            auto rparen_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
            node->addChild(rparen_node);
            advance();
        }
        else {
            error("Expected ')' after while condition");
        }

        node->addChild(parseStmt());
    }
    //return → 解析return [Exp];，支持无返回值（如return;）
    else if (match(TokenType::RETURN)) {
        // 'return' [Exp] ';'
        auto return_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(return_node);
        advance();

        if (!match(TokenType::SEMICOLON)) {
            node->addChild(parseExp());
        }

        if (match(TokenType::SEMICOLON)) {
            auto semicolon_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
            node->addChild(semicolon_node);
            advance();
        }
        else {
            error("Expected ';' after return");
        }
    }
    //IDENT → 解析赋值语句（Ident = Exp;）或表达式语句
    else if (match(TokenType::IDENT)) {
        // 简化处理：假设标识符开头的都是赋值语句或表达式语句
        node->addChild(parseLVal());

        // 检查是否是赋值语句
        if (match(TokenType::ASSIGN)) {
            auto assign_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
            node->addChild(assign_node);
            advance();
            node->addChild(parseExp());
        }
        // 否则就是表达式语句（只有LVal）

        if (match(TokenType::SEMICOLON)) {
            auto semicolon_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
            node->addChild(semicolon_node);
            advance();
        }
        else {
            error("Expected ';'");
        }
    }
    //; → 解析空语句
    else if (match(TokenType::SEMICOLON)) {
        // 空语句
        auto semicolon_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(semicolon_node);
        advance();
    }
    //其他 → 解析表达式语句（Exp;）
    else {
        // 表达式语句
        if (!match(TokenType::SEMICOLON)) {
            node->addChild(parseExp());
        }

        if (match(TokenType::SEMICOLON)) {
            auto semicolon_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
            node->addChild(semicolon_node);
            advance();
        }
        else {
            error("Expected ';'");
        }
    }

    return node;
}

//表达式解析入口，直接调用parseRelExp()
std::shared_ptr<ASTNode> Parser::parseExp() {
    return parseRelExp();
}

//解析关系表达式（优先级最低）：RelExp → AddExp { ( < | > | <= | >= | == | != ) AddExp }
std::shared_ptr<ASTNode> Parser::parseRelExp() {
    auto left = parseAddExp();

    // 检查关系运算符
    while (match(TokenType::LT) || match(TokenType::GT) ||
        match(TokenType::LEQ) || match(TokenType::GEQ) ||
        match(TokenType::EQ) || match(TokenType::NEQ)) {
        auto node = std::make_shared<ASTNode>(ASTNodeType::REL_EXP, "RelExp", current_token.line);
        node->addChild(left);
        auto op_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(op_node);
        advance();
        node->addChild(parseAddExp());
        left = node;
    }

    return left;
}

//解析加法表达式：AddExp → MulExp { ( + | - ) MulExp }
std::shared_ptr<ASTNode> Parser::parseAddExp() {
    auto node = parseMulExp();

    while (match(TokenType::PLUS) || match(TokenType::MINUS)) {
        auto op_node = std::make_shared<ASTNode>(ASTNodeType::ADD_EXP, "AddExp", current_token.line);
        op_node->addChild(node);
        auto op_token_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        op_node->addChild(op_token_node);
        advance();
        op_node->addChild(parseMulExp());
        node = op_node;
    }

    return node;
}

//解析乘法表达式：MulExp → PrimaryExp { ( * | / | % ) PrimaryExp }
std::shared_ptr<ASTNode> Parser::parseMulExp() {
    auto node = parsePrimaryExp();

    while (match(TokenType::MUL) || match(TokenType::DIV) || match(TokenType::MOD)) {
        auto op_node = std::make_shared<ASTNode>(ASTNodeType::MUL_EXP, "MulExp", current_token.line);
        op_node->addChild(node);
        auto op_token_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        op_node->addChild(op_token_node);
        advance();
        op_node->addChild(parsePrimaryExp());
        node = op_node;
    }

    return node;
}

//解析基本表达式（优先级最高）：PrimaryExp → ( Exp ) | Ident [ ( FuncRParams ) ] | Number
std::shared_ptr<ASTNode> Parser::parsePrimaryExp() {
    //(→ 解析括号内的表达式（递归调用parseExp()），匹配)
    if (match(TokenType::LPAREN)) {
        auto node = std::make_shared<ASTNode>(ASTNodeType::PRIMARY_EXP, "PrimaryExp", current_token.line);
        auto lparen_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(lparen_node);
        advance();
        node->addChild(parseExp());

        if (match(TokenType::RPAREN)) {
            auto rparen_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
            node->addChild(rparen_node);
            advance();
        }
        else {
            error("Expected ')'");
        }

        return node;
    }
    //IDENT → 若后续是(，解析函数调用（Ident(FuncRParams)）；否则解析普通标识符（变量）
    else if (match(TokenType::IDENT)) {
        // 保存标识符token
        Token ident_token = current_token;
        advance();

        // 检查后面是否是 '('，如果是就是函数调用
        if (match(TokenType::LPAREN)) {
            // 函数调用
            auto node = std::make_shared<ASTNode>(ASTNodeType::PRIMARY_EXP, "FuncCall", ident_token.line);

            // 添加函数名
            auto func_name_node = std::make_shared<ASTNode>(ASTNodeType::LVAL, "Ident", ident_token.line);
            func_name_node->addChild(std::make_shared<ASTNode>(ASTNodeType::EXPR, ident_token));
            node->addChild(func_name_node);

            // 左括号
            auto lparen_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
            node->addChild(lparen_node);
            advance();

            // 函数实参（可能为空）
            if (!match(TokenType::RPAREN)) {
                node->addChild(parseFuncRParams());
            }

            // 右括号
            if (match(TokenType::RPAREN)) {
                auto rparen_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
                node->addChild(rparen_node);
                advance();
            }
            else {
                error("Expected ')'");
            }

            return node;
        }
        else {
            // 普通标识符，创建LVal节点
            auto node = std::make_shared<ASTNode>(ASTNodeType::LVAL, "LVal", ident_token.line);
            auto ident_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, ident_token);
            node->addChild(ident_node);
            return node;
        }
    }
    //INT_CONST/FLOAT_CONST → 解析数字常量（parseNumber()）
    else if (match(TokenType::INT_CONST) || match(TokenType::FLOAT_CONST)) {
        auto node = std::make_shared<ASTNode>(ASTNodeType::PRIMARY_EXP, "PrimaryExp", current_token.line);
        node->addChild(parseNumber());
        return node;
    }
    //无匹配则标记 “Expected expression” 错误。
    else {
        error("Expected expression");
        return std::make_shared<ASTNode>(ASTNodeType::PRIMARY_EXP, "PrimaryExp", current_token.line);
    }
}

//解析左值（变量 / 标识符）：LVal → Ident
std::shared_ptr<ASTNode> Parser::parseLVal() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::LVAL, "LVal", current_token.line);

    if (match(TokenType::IDENT)) {
        auto ident_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(ident_node);
        advance();
    }

    return node;
}

//解析数字常量（整数 / 浮点数）
std::shared_ptr<ASTNode> Parser::parseNumber() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::NUMBER, "Number", current_token.line);
    auto const_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
    node->addChild(const_node);
    advance();
    return node;
}

//解析变量初始化值：InitVal → Exp | { InitValList }
std::shared_ptr<ASTNode> Parser::parseInitVal() {
    auto node = std::make_shared<ASTNode>(ASTNodeType::INIT_VAL, "InitVal", current_token.line);

    // 解析数组初始化（封装{ → 循环解析嵌套的InitVal + 逗号 → 封装}
    if (match(TokenType::LBRACE)) {
        // 数组初始化 { InitValList }
        auto lbrace_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
        node->addChild(lbrace_node);
        advance();

        while (!match(TokenType::RBRACE) && !match(TokenType::END_OF_FILE)) {
            node->addChild(parseInitVal());

            if (match(TokenType::COMMA)) {
                auto comma_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
                node->addChild(comma_node);
                advance();
            }
            else {
                break;
            }
        }
        
        if (match(TokenType::RBRACE)) {
            auto rbrace_node = std::make_shared<ASTNode>(ASTNodeType::EXPR, current_token);
            node->addChild(rbrace_node);
            advance();
        }
        else {
            error("Expected '}'");
        }
    }
    //解析简单初始化（调用parseExp()解析表达式）
    else {
        // 简单初始化 Exp
        node->addChild(parseExp());
    }

    return node;
}

//递归打印 AST 结构，按缩进展示节点层级（用户友好的可视化）
void Parser::printAST(std::shared_ptr<ASTNode> node, int depth) {
    if (!node) return;

    // 缩进
    for (int i = 0; i < depth; i++) {
        std::cout << "  ";
    }

    // 打印节点信息
    if (node->type == ASTNodeType::EXPR) {
        // 词法单元节点
        std::cout << tokenTypeToString(node->token.type);

        // 额外信息
        if (node->token.type == TokenType::IDENT) {
            std::cout << ": " << node->token.value;
        }
        else if (node->token.type == TokenType::INT_CONST ||
            node->token.type == TokenType::FLOAT_CONST) {
            std::cout << ": " << node->token.value;
        }
        else if (node->token.type == TokenType::INT ||
            node->token.type == TokenType::FLOAT ||
            node->token.type == TokenType::VOID) {
            std::cout << ": " << node->token.value;
        }
    }
    else {
        // 语法单元节点
        std::cout << node->name << " (" << node->line << ")";
    }

    std::cout << std::endl;

    // 递归打印子节点
    for (auto& child : node->children) {
        printAST(child, depth + 1);
    }
}