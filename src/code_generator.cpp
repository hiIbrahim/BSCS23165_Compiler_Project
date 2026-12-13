
#include "../include/code_generator.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <stack>
#include <utility>

using namespace std;


// Constructor
CodeGenerator::CodeGenerator() {

    tempCount = 0;
    labelCount = 0;
    astRoot = nullptr;
}


// Generate temporary variable names
string CodeGenerator::newTemp() {

    tempCount++;

    return "t" + to_string(tempCount);
}


// Generate label names
string CodeGenerator::newLabel() {

    labelCount++;

    return "L" + to_string(labelCount);
}


// Load AST from file
bool CodeGenerator::loadAST(const string& filename) {

    ifstream file(filename);

    if (!file.is_open()) {

        cout << "Error: Cannot open AST file!" << endl;

        return false;
    }

    stack<pair<int, shared_ptr<ASTNode>>> nodeStack;

    string line;
    int lineNumber = 0;

    astRoot = nullptr;

    while (getline(file, line)) {

        lineNumber++;

        if (line.empty()) {
            continue;
        }

        int spaces = 0;

        while (spaces < line.length() && line[spaces] == ' ') {
            spaces++;
        }

        if (spaces % 4 != 0) {

            cout << "Error: Invalid AST indentation at line "
                 << lineNumber << endl;

            astRoot = nullptr;
            file.close();

            return false;
        }

        int level = spaces / 4;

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

        shared_ptr<ASTNode> newNode =
            make_shared<ASTNode>(nodeType, nodeValue);

        while (!nodeStack.empty() &&
               nodeStack.top().first >= level) {

            nodeStack.pop();
        }

        if (level == 0) {

            if (astRoot != nullptr) {

                cout << "Error: Multiple root nodes found!" << endl;

                astRoot = nullptr;
                file.close();

                return false;
            }

            astRoot = newNode;
        }
        else {

            if (nodeStack.empty() ||
                nodeStack.top().first != level - 1) {

                cout << "Error: Invalid AST structure at line "
                     << lineNumber << endl;

                astRoot = nullptr;
                file.close();

                return false;
            }

            nodeStack.top().second->children.push_back(newNode);
        }

        nodeStack.push({level, newNode});
    }

    file.close();

    if (astRoot == nullptr) {

        cout << "Error: AST file is empty!" << endl;

        return false;
    }

    cout << "AST loaded successfully for code generation!" << endl;

    return true;
}


// Generate code for arithmetic expressions

string CodeGenerator::generateExpression(shared_ptr<ASTNode> node) {

    if (node == nullptr) {
        return "";
    }

    // Integer literal
    if (node->type == "INTEGER") {
        return node->value;
    }

    // Variable
    if (node->type == "IDENTIFIER") {
        return node->value;
    }

    // Binary arithmetic operator
    if (node->type == "OPERATOR") {

        if (node->children.size() != 2) {
            return "";
        }

        // Generate left operand
        string left = generateExpression(node->children[0]);

        // Generate right operand
        string right = generateExpression(node->children[1]);

        // Create temporary variable
        string temp = newTemp();

        // Generate TAC instruction
        intermediateCode.push_back(
            temp + " = " + left + " " +
            node->value + " " + right
        );

        return temp;
    }

    // Handle other nodes containing one child
    if (node->children.size() == 1) {
        return generateExpression(node->children[0]);
    }

    return "";
}


// Generate code for AST nodes
void CodeGenerator::generateNode(shared_ptr<ASTNode> node) {

    if (node == nullptr) {
        return;
    }

    // Variable declaration
    if (node->type == "DECLARATION") {

        if (!node->children.empty()) {

            string variableName = node->children[0]->value;

            intermediateCode.push_back(
                "DECLARE " + variableName
            );
        }

        return;
    }

    // Assignment statement
    if (node->type == "ASSIGNMENT") {

        if (node->children.size() >= 2) {

            string variableName = node->children[0]->value;

            string result =
                generateExpression(node->children[1]);

            intermediateCode.push_back(
                variableName + " = " + result
            );
        }

        return;
    }

    // Conditional statement
    if (node->type == "IF_ELSE") {
        generateIfElse(node);
        return;
    }

    // While loop
    if (node->type == "WHILE_LOOP") {
        generateWhile(node);
        return;
    }

    // Process children of other nodes
    for (auto child : node->children) {
        generateNode(child);
    }
}

void CodeGenerator::generateIfElse(shared_ptr<ASTNode> node) {

    if (node == nullptr || node->children.size() < 3) {
        return;
    }

    shared_ptr<ASTNode> condition = node->children[0];
    shared_ptr<ASTNode> thenBlock = node->children[1];
    shared_ptr<ASTNode> elseBlock = node->children[2];

    // Generate labels
    string trueLabel = newLabel();
    string falseLabel = newLabel();
    string endLabel = newLabel();

    // Extract condition components
    if (condition->children.size() < 3) {
        return;
    }

    string left = generateExpression(condition->children[0]);
    string op = condition->children[1]->value;
    string right = generateExpression(condition->children[2]);

    // Generate conditional jump
    intermediateCode.push_back(
        "IF " + left + " " + op + " " + right +
        " GOTO " + trueLabel
    );

    intermediateCode.push_back(
        "GOTO " + falseLabel
    );

    // THEN block
    intermediateCode.push_back(trueLabel + ":");

    generateNode(thenBlock);

    intermediateCode.push_back(
        "GOTO " + endLabel
    );

    // ELSE block
    intermediateCode.push_back(falseLabel + ":");

    generateNode(elseBlock);

    // End of IF-ELSE
    intermediateCode.push_back(endLabel + ":");
}

void CodeGenerator::generateWhile(shared_ptr<ASTNode> node) {

    if (node == nullptr || node->children.size() < 2) {
        return;
    }

    shared_ptr<ASTNode> condition = node->children[0];
    shared_ptr<ASTNode> body = node->children[1];

    // Generate labels
    string startLabel = newLabel();
    string bodyLabel = newLabel();
    string endLabel = newLabel();

    // Beginning of loop
    intermediateCode.push_back(startLabel + ":");

    // Extract condition components
    if (condition->children.size() < 3) {
        return;
    }

    string left = generateExpression(condition->children[0]);
    string op = condition->children[1]->value;
    string right = generateExpression(condition->children[2]);

    // Check loop condition
    intermediateCode.push_back(
        "IF " + left + " " + op + " " + right +
        " GOTO " + bodyLabel
    );

    intermediateCode.push_back(
        "GOTO " + endLabel
    );

    // Loop body
    intermediateCode.push_back(bodyLabel + ":");

    generateNode(body);

    // Jump back to condition
    intermediateCode.push_back(
        "GOTO " + startLabel
    );

    // End of loop
    intermediateCode.push_back(endLabel + ":");
}

void CodeGenerator::generate() {

    if (astRoot == nullptr) {
        cout << "Error: No AST available for code generation!" << endl;
        return;
    }

    // Clear previous generated code
    intermediateCode.clear();

    // Reset counters
    tempCount = 0;
    labelCount = 0;

    cout << "\nStarting code generation..." << endl;

    generateNode(astRoot);

    cout << "\nCode generation completed!" << endl;

    cout << "\n========== THREE ADDRESS CODE ==========\n";

    for (const string& instruction : intermediateCode) {
        cout << instruction << endl;
    }

    cout << "========================================\n";
}


// Save generated code to file
void CodeGenerator::saveCode(const string& filename) {

    ofstream file(filename);

    if (!file.is_open()) {
        cout << "Error: Cannot create TAC output file!" << endl;
        return;
    }

    for (const string& instruction : intermediateCode) {
        file << instruction << endl;
    }

    file.close();

    cout << "Three Address Code saved successfully to "
         << filename << endl;
}
