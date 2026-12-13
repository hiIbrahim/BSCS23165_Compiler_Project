
#ifndef SEMANTIC_ANALYZER_H
#define SEMANTIC_ANALYZER_H

#include "ast_node.h"
#include <string>
#include <vector>
#include <map>
#include <memory>

using namespace std;

class SemanticAnalyzer {

private:

    // Stores variable names and their data types
    map<string, string> symbolTable;

    // Stores semantic error messages
    vector<string> errors;

    // Stores the reconstructed AST
    shared_ptr<ASTNode> astRoot;

    bool addSymbol(const string& name, const string& type);
    void displaySymbolTable();
    void analyzeDeclarations(shared_ptr<ASTNode> node);

    // Analyzes statements in order
    void analyzeNode(shared_ptr<ASTNode> node);

    // Checks whether identifiers are declared
    void checkIdentifiers(shared_ptr<ASTNode> node);

public:

    // Loads AST from parser output file
    bool loadAST(const string& filename);

    // Performs semantic analysis
    void analyze();

    // Saves analysis results
    void saveResults(const string& filename);
    bool hasErrors() const;
};

#endif
