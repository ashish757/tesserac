#include "lexer.h"
#include "parser.h"
#include "codegenerator.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cerrno>
#include <cstring>

#include <filesystem>
#include <set>

void loadProgram(const std::filesystem::path& path, ProgramNode& program,
                 std::set<std::filesystem::path>& loading, std::set<std::filesystem::path>& loaded) {
    auto fileName = std::filesystem::weakly_canonical(path);
    if (loaded.contains(fileName)) return;
    if (!loading.insert(fileName).second) {
        std::cerr << "Compilation Error: Circular import: " << fileName << "\n";
        exit(1);
    }
    std::ifstream inputFile(fileName);

    if (!inputFile.is_open()) {
        std::cerr << "Error: could not open file " << fileName << " - " << std::strerror(errno) << "\n";
        exit(1);
    }

    std::stringstream fileBuffer;
    fileBuffer << inputFile.rdbuf();
    std::string sourceCode = fileBuffer.str();
    inputFile.close();

    Lexer myLexer(sourceCode);
    std::vector<Token> lexedTokens = myLexer.tokenize();

    size_t index = 0;
    while (lexedTokens[index].type == TokenType::identifier && lexedTokens[index].value == "import") {
        if (index + 2 >= lexedTokens.size() || lexedTokens[index + 1].type != TokenType::stringLiteral ||
            lexedTokens[index + 2].type != TokenType::semicolon) {
            std::cerr << "Syntax Error: Expected import with quoted path and semicolon in " << fileName << "\n";
            exit(1);
        }
        loadProgram(fileName.parent_path() / lexedTokens[index + 1].value, program, loading, loaded);
        index += 3;
    }

    lexedTokens.erase(lexedTokens.begin(), lexedTokens.begin() + index);
    Parser myParser(std::move(lexedTokens), sourceCode, fileName.string());
    auto parsed = myParser.parseProgram();
    for (auto& statement : static_cast<ProgramNode*>(parsed.get())->statements) {
        program.statements.push_back(std::move(statement));
    }
    loading.erase(fileName);
    loaded.insert(fileName);
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: tesserac <file.ash>\n";
        return 1;
    }

    std::string fileName = argv[1];
    ProgramNode program;
    std::set<std::filesystem::path> loading, loaded;
    loadProgram(fileName, program, loading, loaded);

    CodeGenerator myGenerator;
    std::string generatedCode = myGenerator.generateAssembly(&program);

    std::ofstream outputFile("output.s");
    if (outputFile.is_open()) {
        outputFile << generatedCode;
        outputFile.close();
    } else {
        std::cerr << "Error: Failed to open output.s for writing\n";
        return 1;
    }

    int compileResult = std::system("clang output.s -o tesserac_out");
    if (compileResult != 0) {
        std::cerr << "Error: Assembly compilation failed\n";
        return 1;
    }

    std::system("./tesserac_out");

    return 0;
}