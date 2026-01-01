#include "lexer.h"
#include "parser.h"
#include <iostream>
#include <fstream>
#include <vector>

//给出项目用法
void printUsage(const std::string& programName) {
    std::cout << "Usage: " << programName << " <input_file.sy> [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --tokens    Only perform lexical analysis" << std::endl;
    std::cout << "  --ast       Perform both lexical and syntax analysis (default)" << std::endl;
    std::cout << "  --help      Show this help message" << std::endl;
}

//仅执行词法分析
void runLexicalAnalysisOnly(const std::string& filename) {
    try {
        Lexer lexer(filename);
        std::vector<Token> tokens;

        std::cout << "=== Lexical Analysis Results ===" << std::endl;

        while (true) {
            Token token = lexer.getNextToken();
            if (token.type == TokenType::END_OF_FILE) {
                break;
            }
            if (token.type != TokenType::ERROR) {
                std::cout << token.typeToString() << " " << token.value << std::endl;
            }
            tokens.push_back(token);
        }

        if (!lexer.hasError()) {
            std::cout << "=== No lexical errors found ===" << std::endl;
        }

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
}


//执行完整的词法 + 语法分析
void runFullAnalysis(const std::string& filename) {
    try {
        Lexer lexer(filename);
        Parser parser(lexer);

        std::cout << "=== Lexical and Syntax Analysis ===" << std::endl;

        // 先检查词法错误
        bool has_lexical_errors = false;
        std::vector<Token> tokens;

        // 预扫描检查词法错误
        Lexer pre_lexer(filename);
        while (true) {
            Token token = pre_lexer.getNextToken();
            if (token.type == TokenType::END_OF_FILE) {
                break;
            }
            if (token.type == TokenType::ERROR) {
                has_lexical_errors = true;
            }
            tokens.push_back(token);
        }

        if (has_lexical_errors || pre_lexer.hasError()) {
            std::cout << "=== Lexical errors found, stopping analysis ===" << std::endl;
            return;
        }

        // 进行语法分析
        auto ast = parser.parse();

        if (parser.hasError()) {
            std::cout << "=== Syntax errors found ===" << std::endl;
        }
        else {
            std::cout << "=== No syntax errors found ===" << std::endl;
            std::cout << "=== Abstract Syntax Tree ===" << std::endl;
            parser.printAST(ast);
        }

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    std::string filename;
    std::string mode = "--ast";  // 默认模式

    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--tokens" || arg == "--ast" || arg == "--help") {
            mode = arg;
        }
        else if (arg[0] != '-') {
            filename = arg;
        }
    }

    //文件名合法性校验
    // 防止用户只输入模式参数（比如4编译器.exe --tokens），但没指定要分析的文件，此时filename为空，触发错误提示并退出。
    if (filename.empty()) {
        std::cerr << "Error: No input file specified" << std::endl;
        printUsage(argv[0]);
        return 1;
    }

    // 检查文件扩展名
    if (filename.length() < 3 || filename.substr(filename.length() - 3) != ".sy") {
        std::cout << "Warning: Input file should have .sy extension" << std::endl;
    }

    // 读取文件内容并检查文件是否存在
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file '" << filename << "'" << std::endl;
        return 1;
    }
    file.close();

    if (mode == "--help") {
        printUsage(argv[0]);
        return 0;
    }
    else if (mode == "--tokens") {
        runLexicalAnalysisOnly(filename);// 仅运行词法分析（输出Token）
    }
    else {
        runFullAnalysis(filename);       // 运行完整分析（词法+语法，输出AST）
    }

    return 0;
}