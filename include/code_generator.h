
#ifndef CODE_GENERATOR_H
#define CODE_GENERATOR_H

#include "ast_node.h"
#include <string>
#include <vector>
#include <memory>

using namespace std;

class CodeGenerator {

private:

    // Stores the generated intermediate code
    vector<string> intermediateCode;

    // Generates temporary variable names (t1, t2, ...)
    int tempCount;

    // Generates labels for conditions and loops (L1, L2, ...)
    int labelCount;

    // Reconstructed AST
    shared_ptr<ASTNode> astRoot;

    // Creates a new temporary variable
    string newTemp();

    // Creates a new label
    string newLabel();

    // Traverses AST nodes and generates code
    void generateNode(shared_ptr<ASTNode> node);

    // Generates code for expressions
    string generateExpression(shared_ptr<ASTNode> node);

    // Generates code for conditional statements
    void generateIfElse(shared_ptr<ASTNode> node);

    // Generates code for while loops
    void generateWhile(shared_ptr<ASTNode> node);

public:

    CodeGenerator();

    // Loads AST from the parser output file
    bool loadAST(const string& filename);

    // Performs code generation
    void generate();

    // Saves generated TAC to a file
    void saveCode(const string& filename);

};

#endif
