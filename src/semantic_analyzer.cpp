#include "../include/semantic_analyzer.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <stack>
#include <utility>




bool SemanticAnalyzer::loadAST(const string& filename) {

    ifstream file(filename);

    if (!file.is_open()) {
        cout << "Error: Cannot open AST file!" << endl;
        return false;
    }

    // Stack stores indentation level and AST node
    stack<pair<int, shared_ptr<ASTNode>>> nodeStack;

    string line;
    int lineNumber = 0;

    astRoot = nullptr;

    while (getline(file, line)) {

        lineNumber++;

        // Skip empty lines
        if (line.empty()) {
            continue;
        }

        // Calculate indentation
        int spaces = 0;

        while (spaces < line.length() && line[spaces] == ' ') {
            spaces++;
        }

        // Every indentation level must have 4 spaces
        if (spaces % 4 != 0) {
            cout << "Error: Invalid indentation at line "
                 << lineNumber << endl;

            file.close();
            astRoot = nullptr;
            return false;
        }

        int level = spaces / 4;

        // Extract node information
        string content = line.substr(spaces);

        string nodeType;
        string nodeValue = "";

        size_t separator = content.find(": ");

        if (separator != string::npos) {

            nodeType = content.substr(0, separator);
            nodeValue = content.substr(separator + 2);

        }
        else {

            nodeType = content;

        }

        // Create a new AST node
        shared_ptr<ASTNode> newNode =
            make_shared<ASTNode>(nodeType, nodeValue);

        // Remove nodes that are at the same or deeper level
        while (!nodeStack.empty() &&
               nodeStack.top().first >= level) {

            nodeStack.pop();
        }

        // First node becomes the root
        if (level == 0) {

            if (astRoot != nullptr) {
                cout << "Error: Multiple root nodes found!" << endl;

                file.close();
                astRoot = nullptr;
                return false;
            }

            astRoot = newNode;

        }
        else {

            // A parent must exist at the previous level
            if (nodeStack.empty() ||
                nodeStack.top().first != level - 1) {

                cout << "Error: Invalid AST structure at line "
                     << lineNumber << endl;

                file.close();
                astRoot = nullptr;
                return false;
            }

            // Attach node to its parent
            nodeStack.top().second->children.push_back(newNode);

        }

        // Push current node onto stack
        nodeStack.push({level, newNode});

    }

    file.close();

    if (astRoot == nullptr) {
        cout << "Error: AST file is empty!" << endl;
        return false;
    }

    cout << "AST loaded and reconstructed successfully!" << endl;

    return true;
}



bool SemanticAnalyzer::addSymbol(const string& name, const string& type) {

    // Check whether the variable already exists
    if (symbolTable.find(name) != symbolTable.end()) {

        errors.push_back(
            "Semantic Error: Duplicate declaration of variable '" + name + "'"
        );

        return false;
    }

    // Add variable to symbol table
    symbolTable[name] = type;

    return true;
}


// Display all declared variables
void SemanticAnalyzer::displaySymbolTable() {

    cout << "\n========== SYMBOL TABLE ==========\n";

    cout << "Variable Name\tData Type" << endl;

    for (const auto& symbol : symbolTable) {

        cout << symbol.first << "\t\t"
             << symbol.second << endl;
    }

    cout << "==================================\n";
}


void SemanticAnalyzer::analyzeDeclarations(shared_ptr<ASTNode> node) {

    // Stop if the node is empty
    if (node == nullptr) {
        return;
    }

    // Check whether the current node is a declaration
    if (node->type == "DECLARATION") {

        // Get the declared variable name
        if (!node->children.empty()) {

            string variableName = node->children[0]->value;

            // Add variable to symbol table
            addSymbol(variableName, "int");
        }
    }

    // Recursively check all child nodes
    for (auto child : node->children) {

        analyzeDeclarations(child);
    }
}



void SemanticAnalyzer::analyze() {

    if (astRoot == nullptr) {
        cout << "Error: No AST available for semantic analysis!" << endl;
        return;
    }

    // Clear previous results
    symbolTable.clear();
    errors.clear();

    cout << "\nStarting semantic analysis..." << endl;

    // Analyze statements in their original order
    analyzeNode(astRoot);

    // Display symbol table
    displaySymbolTable();

    cout << "\n========== SEMANTIC ANALYSIS RESULT ==========" << endl;

    if (errors.empty()) {

        cout << "Semantic analysis successful!" << endl;
        cout << "No semantic errors found." << endl;

    }
    else {

        cout << "Semantic analysis failed!" << endl;

        cout << "Total semantic errors: "
             << errors.size() << endl;

        for (const string& error : errors) {
            cout << error << endl;
        }
    }
}


void SemanticAnalyzer::saveResults(const string& filename) {

    ofstream file(filename);

    if (!file.is_open()) {
        cout << "Error: Cannot create semantic output file!" << endl;
        return;
    }

    file << "========== SEMANTIC ANALYSIS RESULT ==========\n";

    if (errors.empty()) {

        file << "Semantic analysis successful!\n";
        file << "No semantic errors found.\n";

    }
    else {

        file << "Semantic analysis failed!\n";
        file << "Total semantic errors: " << errors.size() << "\n";

        file << "\n========== SEMANTIC ERRORS ==========\n";

        for (const string& error : errors) {
            file << error << "\n";
        }
    }

    file << "\n========== SYMBOL TABLE ==========\n";
    file << "Variable Name\tData Type\n";

    for (const auto& symbol : symbolTable) {

        file << symbol.first << "\t\t"
             << symbol.second << "\n";
    }

    file << "==================================\n";

    file.close();

    cout << "Semantic output saved successfully to "
         << filename << endl;
}

void SemanticAnalyzer::checkIdentifiers(shared_ptr<ASTNode> node) {

    if (node == nullptr) {
        return;
    }

    // Check whether the current node is an identifier
    if (node->type == "IDENTIFIER") {

        string variableName = node->value;

        // Check whether variable exists in symbol table
        if (symbolTable.find(variableName) == symbolTable.end()) {

            errors.push_back(
                "Semantic Error: Variable '" +
                variableName + "' is not declared."
            );
        }

        return;
    }

    // Recursively check child nodes
    for (auto child : node->children) {
        checkIdentifiers(child);
    }
}

void SemanticAnalyzer::analyzeNode(shared_ptr<ASTNode> node) {

    if (node == nullptr) {
        return;
    }

    // Handle variable declaration
    if (node->type == "DECLARATION") {

        if (!node->children.empty()) {

            string variableName = node->children[0]->value;

            addSymbol(variableName, "int");
        }

        return;
    }

    // Handle assignment
    if (node->type == "ASSIGNMENT") {

        if (node->children.size() >= 2) {

            // Check assignment's left-hand variable
            checkIdentifiers(node->children[0]);

            // Check identifiers in right-hand expression
            checkIdentifiers(node->children[1]);
        }

        return;
    }

    // Handle conditions
    if (node->type == "CONDITION") {

        checkIdentifiers(node);

        return;
    }

    // Handle program, blocks, and nested statements
    for (auto child : node->children) {

        analyzeNode(child);
    }
}
bool SemanticAnalyzer::hasErrors() const {

    return !errors.empty();
}