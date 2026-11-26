#ifndef AST_NODE_H
#define AST_NODE_H

#include <string>
#include <vector>
#include <memory>

using namespace std;

struct ASTNode {

    string type;
    string value;

    vector<shared_ptr<ASTNode>> children;

    ASTNode(string nodeType, string nodeValue = "") {
        type = nodeType;
        value = nodeValue;
    }
};

#endif