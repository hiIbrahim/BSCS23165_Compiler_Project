
#include <iostream>
#include <fstream>
#include <sstream>

#include "../include/lexer.h"
#include "../include/parser.h"
#include "../include/semantic_analyzer.h"
#include "../include/code_generator.h"

using namespace std;

int main() {

    // Read Citu source file
    ifstream inputFile("input/source.citu");

    if (!inputFile.is_open()) {
        cout << "Error: Cannot open source.citu" << endl;
        return 1;
    }

    stringstream buffer;
    buffer << inputFile.rdbuf();

    string sourceCode = buffer.str();

    inputFile.close();

    // Create lexer
    Lexer lexer(sourceCode);

    // Perform lexical analysis
    vector<Token> tokens = lexer.tokenize();

    // Save tokens
    lexer.saveTokens("output/01_lexer/tokens.txt");

    cout << "\nLexical analysis completed!" << endl;
    cout << "Total tokens: " << tokens.size() << endl;


    Parser parser;

    if (!parser.loadTokens("output/01_lexer/tokens.txt")) {
        return 1;
    }

    parser.parse();

    //parser.saveAST("output/02_parser/ast.txt");
    parser.saveParseTree("output/02_parser/parse_tree.txt");
    parser.saveAST("output/02_parser/ast.txt");

       // Semantic Analysis
    SemanticAnalyzer analyzer;

    if (analyzer.loadAST("output/02_parser/ast.txt")) {

        analyzer.analyze();

        analyzer.saveResults(
            "output/03_semantic/semantic_output.txt"
        );

        // Proceed only if semantic analysis succeeds
        if (!analyzer.hasErrors()) {

            cout << "\nSemantic analysis passed!"
                 << endl;

            // Code Generation
            CodeGenerator generator;

            if (generator.loadAST("output/02_parser/ast.txt")) {

                generator.generate();

                generator.saveCode(
                    "output/04_code_generation/three_address_code.txt"
                );
            }
        }
        else {

            cout << "\nCode generation skipped due to semantic errors."
                 << endl;
        }
    }
    return 0;
}
