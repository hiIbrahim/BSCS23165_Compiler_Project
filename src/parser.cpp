
#include "../include/parser.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <stack>

using namespace std;

// Constructor
Parser::Parser() {
    position = 0;
}

bool Parser::loadTokens(const string& filename) {

    ifstream file(filename);

    if (!file.is_open()) {
        cout << "Error: Cannot open token file!" << endl;
        return false;
    }

    tokens.clear();

    string line;

    while (getline(file, line)) {

        if (line.empty()) {
            continue;
        }

        stringstream ss(line);

        string typeName;
        string lexeme;
        string lineText;
        string columnText;

        getline(ss, typeName, '|');
        getline(ss, lexeme, '|');
        getline(ss, lineText, '|');
        getline(ss, columnText, '|');

        TokenType type = stringToTokenType(typeName);

        int tokenLine = stoi(lineText);
        int tokenColumn = stoi(columnText);

        Token token = {
            type,
            lexeme,
            tokenLine,
            tokenColumn
        };

        tokens.push_back(token);
    }

    file.close();

    position = 0;

    cout << "Tokens loaded successfully from " << filename << endl;
    cout << "Total tokens loaded: " << tokens.size() << endl;

    return true;
}

void Parser::parse() {

    cout << "\nStarting syntax analysis..." << endl;

    if (tokens.empty()) {
        cout << "Error: No tokens received!" << endl;
        return;
    }

    initializeGrammar();

    identifyTerminals();

    calculateFirstSets();
    displayFirstSets();

    calculateFollowSets();
    displayFollowSets();

    constructParsingTable();
    displayParsingTable();

    parseTokens();
}

// Save AST
void Parser::saveAST(const string& filename) {

    if (astRoot == nullptr) {
        cout << "No AST available to save." << endl;
        return;
    }

    ofstream file(filename);

    if (!file.is_open()) {
        cout << "Error: Cannot create AST file!" << endl;
        return;
    }

    printAST(astRoot, file, 0);

    file.close();

    cout << "AST saved successfully to " << filename << endl;
}

void Parser::initializeGrammar() {

    // Register non-terminals
    nonTerminals = {
        "PROGRAM",
        "BLOCK",
        "STATEMENT_LIST",
        "STATEMENT",
        "DECLARATION",
        "ASSIGNMENT_STMT",
        "WHILE_LOOP",
        "IF_ELSE",
        "CONDITION",
        "REL_OP",
        "EXPRESSION",
        "EXPRESSION_TAIL",
        "TERM",
        "TERM_TAIL",
        "FACTOR"
    };

    // Helper to add a production
    auto addProduction = [&](string left, vector<string> right) {
        grammar.push_back({left, right});
    };

    // PROGRAM -> main ( ) BLOCK
    addProduction("PROGRAM", {"main", "(", ")", "BLOCK"});

    // BLOCK -> shuru STATEMENT_LIST khatam
    addProduction("BLOCK", {"shuru", "STATEMENT_LIST", "khatam"});

    // STATEMENT_LIST -> STATEMENT STATEMENT_LIST
    addProduction("STATEMENT_LIST", {"STATEMENT", "STATEMENT_LIST"});

    // STATEMENT_LIST -> epsilon
    addProduction("STATEMENT_LIST", {"epsilon"});

    // STATEMENT productions
    addProduction("STATEMENT", {"DECLARATION"});
    addProduction("STATEMENT", {"ASSIGNMENT_STMT"});
    addProduction("STATEMENT", {"WHILE_LOOP"});
    addProduction("STATEMENT", {"IF_ELSE"});

    // DECLARATION -> int IDENTIFIER
    addProduction("DECLARATION", {"int", "IDENTIFIER"});

    // ASSIGNMENT_STMT -> IDENTIFIER medalo EXPRESSION
    addProduction("ASSIGNMENT_STMT", {"IDENTIFIER", "medalo", "EXPRESSION"});

    // WHILE_LOOP -> jabtak ( CONDITION ) BLOCK
    addProduction("WHILE_LOOP", {"jabtak", "(", "CONDITION", ")", "BLOCK"});

    // IF_ELSE production
    addProduction("IF_ELSE", {
        "agar", "(", "CONDITION", ")", "shuru",
        "STATEMENT_LIST", "magar",
        "STATEMENT_LIST", "khatam"
    });

    // CONDITION -> EXPRESSION REL_OP EXPRESSION
    addProduction("CONDITION", {"EXPRESSION", "REL_OP", "EXPRESSION"});

    // REL_OP productions
    addProduction("REL_OP", {"="});
    addProduction("REL_OP", {"<"});
    addProduction("REL_OP", {">"});
    addProduction("REL_OP", {"<="});
    addProduction("REL_OP", {">="});
    addProduction("REL_OP", {"!="});

    // EXPRESSION -> TERM EXPRESSION_TAIL
    addProduction("EXPRESSION", {"TERM", "EXPRESSION_TAIL"});

    // EXPRESSION_TAIL productions
    addProduction("EXPRESSION_TAIL", {"+", "TERM", "EXPRESSION_TAIL"});
    addProduction("EXPRESSION_TAIL", {"-", "TERM", "EXPRESSION_TAIL"});
    addProduction("EXPRESSION_TAIL", {"epsilon"});

    // TERM -> FACTOR TERM_TAIL
    addProduction("TERM", {"FACTOR", "TERM_TAIL"});

    // TERM_TAIL productions
    addProduction("TERM_TAIL", {"*", "FACTOR", "TERM_TAIL"});
    addProduction("TERM_TAIL", {"/", "FACTOR", "TERM_TAIL"});
    addProduction("TERM_TAIL", {"%", "FACTOR", "TERM_TAIL"});
    addProduction("TERM_TAIL", {"epsilon"});

    // FACTOR productions
    addProduction("FACTOR", {"IDENTIFIER"});
    addProduction("FACTOR", {"INTEGER"});
    addProduction("FACTOR", {"(", "EXPRESSION", ")"});

    cout << "Grammar initialized successfully!" << endl;
}

void Parser::identifyTerminals() {

    terminals.clear();

    for (const auto& production : grammar) {

        for (const string& symbol : production.right) {

            // A symbol is a terminal if it is not a non-terminal
            // and is not epsilon
            if (nonTerminals.find(symbol) == nonTerminals.end()
                && symbol != "epsilon") {

                terminals.insert(symbol);
            }
        }
    }

    terminals.insert("$");

    cout << "Terminals identified successfully!" << endl;
}

void Parser::calculateFirstSets() {

    // Initially, all FIRST sets are empty
    firstSets.clear();

    for (const string& nonTerminal : nonTerminals) {
        firstSets[nonTerminal] = {};
    }

    bool changed = true;

    while (changed) {

        changed = false;

        for (const auto& production : grammar) {

            string left = production.left;

            // Handle epsilon production
            if (production.right[0] == "epsilon") {

                if (firstSets[left].insert("epsilon").second) {
                    changed = true;
                }

                continue;
            }

            bool allCanProduceEpsilon = true;

            for (const string& symbol : production.right) {

                // Terminal: add it and stop
                if (nonTerminals.find(symbol) == nonTerminals.end()) {

                    if (firstSets[left].insert(symbol).second) {
                        changed = true;
                    }

                    allCanProduceEpsilon = false;
                    break;
                }

                // Non-terminal: add its FIRST except epsilon
                for (const string& item : firstSets[symbol]) {

                    if (item != "epsilon") {

                        if (firstSets[left].insert(item).second) {
                            changed = true;
                        }
                    }
                }

                // If this non-terminal cannot produce epsilon,
                // stop checking this production
                if (firstSets[symbol].find("epsilon") == firstSets[symbol].end()) {

                    allCanProduceEpsilon = false;
                    break;
                }
            }

            // If every symbol can produce epsilon
            if (allCanProduceEpsilon) {

                if (firstSets[left].insert("epsilon").second) {
                    changed = true;
                }
            }
        }
    }

    cout << "\nFIRST sets calculated successfully!" << endl;
}
void Parser::calculateFollowSets() {

    followSets.clear();

    // Initialize empty FOLLOW sets
    for (const string& nonTerminal : nonTerminals) {
        followSets[nonTerminal] = {};
    }

    // PROGRAM is the start symbol
    followSets["PROGRAM"].insert("$");

    bool changed = true;

    while (changed) {

        changed = false;

        // Examine every production
        for (const auto& production : grammar) {

            string left = production.left;

            // Examine every symbol on the right side
            for (int i = 0; i < production.right.size(); i++) {

                string current = production.right[i];

                // FOLLOW is calculated only for non-terminals
                if (nonTerminals.find(current) == nonTerminals.end()) {
                    continue;
                }

                // Collect symbols after the current non-terminal
                vector<string> remaining;

                for (int j = i + 1; j < production.right.size(); j++) {
                    remaining.push_back(production.right[j]);
                }

                // Calculate FIRST of the remaining sequence
                set<string> firstRemaining = firstOfSequence(remaining);

                // Add FIRST(remaining) except epsilon
                for (const string& symbol : firstRemaining) {

                    if (symbol != "epsilon") {

                        if (followSets[current].insert(symbol).second) {
                            changed = true;
                        }
                    }
                }

                // If nothing follows, or remaining can produce epsilon,
                // add FOLLOW of the production's left side
                if (remaining.empty() ||
                    firstRemaining.find("epsilon") != firstRemaining.end()) {

                    for (const string& symbol : followSets[left]) {

                        if (followSets[current].insert(symbol).second) {
                            changed = true;
                        }
                    }
                }
            }
        }
    }

    cout << "\nFOLLOW sets calculated successfully!" << endl;
}


void Parser::displayFirstSets() {

    cout << "\n========== FIRST SETS ==========\n";

    for (const string& nonTerminal : nonTerminals) {

        cout << "FIRST(" << nonTerminal << ") = { ";

        for (const string& symbol : firstSets[nonTerminal]) {
            cout << symbol << " ";
        }

        cout << "}\n";
    }
}



set<string> Parser::firstOfSequence(vector<string> symbols) {

    set<string> result;

    // Empty sequence produces epsilon
    if (symbols.empty()) {
        result.insert("epsilon");
        return result;
    }

    bool allCanProduceEpsilon = true;

    for (const string& symbol : symbols) {

        // Terminal symbol
        if (nonTerminals.find(symbol) == nonTerminals.end()) {

            result.insert(symbol);
            allCanProduceEpsilon = false;
            break;
        }

        // Add FIRST of non-terminal except epsilon
        for (const string& item : firstSets[symbol]) {

            if (item != "epsilon") {
                result.insert(item);
            }
        }

        // Stop if this symbol cannot produce epsilon
        if (firstSets[symbol].find("epsilon") == firstSets[symbol].end()) {

            allCanProduceEpsilon = false;
            break;
        }
    }

    if (allCanProduceEpsilon) {
        result.insert("epsilon");
    }

    return result;
}

void Parser::displayFollowSets() {

    cout << "\n========== FOLLOW SETS ==========\n";

    for (const string& nonTerminal : nonTerminals) {

        cout << "FOLLOW(" << nonTerminal << ") = { ";

        for (const string& symbol : followSets[nonTerminal]) {
            cout << symbol << " ";
        }

        cout << "}\n";
    }
}


void Parser::constructParsingTable() {

    parsingTable.clear();

    cout << "\nConstructing LL(1) parsing table..." << endl;

    // Examine every production
    for (int i = 0; i < grammar.size(); i++) {

        string left = grammar[i].left;

        set<string> firstAlpha;

        // Handle epsilon production separately
        if (grammar[i].right.size() == 1 &&
            grammar[i].right[0] == "epsilon") {

            firstAlpha.insert("epsilon");

        }
        else {

            firstAlpha = firstOfSequence(grammar[i].right);

        }

        // Add production under FIRST(alpha)
        for (const string& symbol : firstAlpha) {

            if (symbol != "epsilon") {

                pair<string, string> key = {left, symbol};

                if (parsingTable.find(key) != parsingTable.end()) {
                    cout << "LL(1) CONFLICT at ["
                         << left << ", " << symbol << "]" << endl;
                }
                else {
                    parsingTable[key] = i;
                }
            }
        }

        // If epsilon belongs to FIRST(alpha),
        // use FOLLOW(left) to place the production
        if (firstAlpha.find("epsilon") != firstAlpha.end()) {

            for (const string& symbol : followSets[left]) {

                pair<string, string> key = {left, symbol};

                if (parsingTable.find(key) != parsingTable.end()) {
                    cout << "LL(1) CONFLICT at ["
                         << left << ", " << symbol << "]" << endl;
                }
                else {
                    parsingTable[key] = i;
                }
            }
        }
    }

    cout << "Parsing table constructed successfully!" << endl;
}

void Parser::displayParsingTable() {

    cout << "\n========== LL(1) PARSING TABLE ==========\n";

    for (const auto& entry : parsingTable) {

        string nonTerminal = entry.first.first;
        string terminal = entry.first.second;

        int productionIndex = entry.second;

        cout << "[" << nonTerminal << ", " << terminal << "] = ";

        cout << grammar[productionIndex].left << " -> ";

        for (const string& symbol : grammar[productionIndex].right) {
            cout << symbol << " ";
        }

        cout << endl;
    }
}

TokenType Parser::stringToTokenType(const string& name) {

    if (name == "KEYWORD") return TokenType::KEYWORD;
    if (name == "IDENTIFIER") return TokenType::IDENTIFIER;
    if (name == "INTEGER") return TokenType::INTEGER;

    if (name == "ASSIGNMENT") return TokenType::ASSIGNMENT;
    if (name == "EQUAL") return TokenType::EQUAL;

    if (name == "PLUS") return TokenType::PLUS;
    if (name == "MINUS") return TokenType::MINUS;
    if (name == "MULTIPLY") return TokenType::MULTIPLY;
    if (name == "DIVIDE") return TokenType::DIVIDE;
    if (name == "MODULO") return TokenType::MODULO;

    if (name == "LESS_THAN") return TokenType::LESS_THAN;
    if (name == "GREATER_THAN") return TokenType::GREATER_THAN;
    if (name == "LESS_EQUAL") return TokenType::LESS_EQUAL;
    if (name == "GREATER_EQUAL") return TokenType::GREATER_EQUAL;
    if (name == "NOT_EQUAL") return TokenType::NOT_EQUAL;

    if (name == "LPAREN") return TokenType::LPAREN;
    if (name == "RPAREN") return TokenType::RPAREN;

    if (name == "EOF_TOKEN") return TokenType::EOF_TOKEN;

    return TokenType::INVALID;
}

string Parser::getInputSymbol(const Token& token) {

    switch (token.type) {

        case TokenType::KEYWORD:
            return token.lexeme;

        case TokenType::IDENTIFIER:
            return "IDENTIFIER";

        case TokenType::INTEGER:
            return "INTEGER";

        case TokenType::ASSIGNMENT:
            return "medalo";

        case TokenType::EQUAL:
        case TokenType::PLUS:
        case TokenType::MINUS:
        case TokenType::MULTIPLY:
        case TokenType::DIVIDE:
        case TokenType::MODULO:
        case TokenType::LESS_THAN:
        case TokenType::GREATER_THAN:
        case TokenType::LESS_EQUAL:
        case TokenType::GREATER_EQUAL:
        case TokenType::NOT_EQUAL:
            return token.lexeme;

        case TokenType::LPAREN:
        case TokenType::RPAREN:
            return token.lexeme;

        case TokenType::EOF_TOKEN:
            return "$";

        default:
            return "INVALID";
    }
}

void Parser::parseTokens() {

    struct StackEntry {
        string symbol;
        shared_ptr<ASTNode> node;
    };

    stack<StackEntry> parsingStack;

    int errorCount = 0;
    position = 0;

    // Create root node
    parseTreeRoot = make_shared<ASTNode>("PROGRAM");

    // Initialize stack
    parsingStack.push({"$", nullptr});
    parsingStack.push({"PROGRAM", parseTreeRoot});

    cout << "\n========== PREDICTIVE PARSING ==========\n";

    while (!parsingStack.empty()) {

        string top = parsingStack.top().symbol;

        shared_ptr<ASTNode> currentNode =
            parsingStack.top().node;

        string currentInput;

        if (position < tokens.size()) {
            currentInput = getInputSymbol(tokens[position]);
        }
        else {
            currentInput = "$";
        }

        // Both stack and input have reached $
        if (top == "$" && currentInput == "$") {
            parsingStack.pop();
            break;
        }

        // Case 1: Terminal
        if (terminals.find(top) != terminals.end()) {

            if (top == currentInput) {

                // Store actual token value in the tree
                if (currentNode != nullptr) {
                    currentNode->value = tokens[position].lexeme;
                }

                parsingStack.pop();
                position++;
            }
            else {

                cout << "Syntax Error: Expected '"
                     << top << "' but found '"
                     << currentInput << "'" << endl;

                errorCount++;
                parsingStack.pop();
            }
        }

        // Case 2: Non-terminal
        else if (nonTerminals.find(top) != nonTerminals.end()) {

            auto entry = parsingTable.find({top, currentInput});

            if (entry != parsingTable.end()) {

                int productionIndex = entry->second;

                Production production = grammar[productionIndex];

                parsingStack.pop();

                vector<shared_ptr<ASTNode>> children;

                // Create child nodes in original RHS order
                for (const string& symbol : production.right) {

                    auto child = make_shared<ASTNode>(symbol);

                    children.push_back(child);
                }

                // Attach children to parent
                if (currentNode != nullptr) {
                    currentNode->children = children;
                }

                // Push children in reverse order
                for (int i = children.size() - 1; i >= 0; i--) {

                    if (production.right[i] != "epsilon") {

                        parsingStack.push({
                            production.right[i],
                            children[i]
                        });
                    }
                }
            }
            else {

                cout << "Syntax Error: Unexpected '"
                     << currentInput
                     << "' while parsing "
                     << top << endl;

                errorCount++;

                // Error recovery using FOLLOW
                if (currentInput == "$" ||
                    followSets[top].find(currentInput)
                    != followSets[top].end()) {

                    parsingStack.pop();
                }
                else {
                    position++;
                }
            }
        }

        // Case 3: Unknown symbol
        else {

            cout << "Parser Error: Unknown grammar symbol: "
                 << top << endl;

            errorCount++;
            parsingStack.pop();
        }
    }

    cout << "\n========== PARSING RESULT ==========\n";

    if (errorCount == 0 && parsingStack.empty()) {

        cout << "Syntax analysis successful!" << endl;
        cout << "Program is syntactically valid." << endl;

        astRoot = generateAST(parseTreeRoot);

        cout << "AST generated successfully!" << endl;
    }
    else {

        cout << "Syntax analysis failed!" << endl;
        cout << "Total syntax errors: " << errorCount << endl;

        parseTreeRoot = nullptr;
        astRoot = nullptr;
    }
}

void Parser::printAST(
    shared_ptr<ASTNode> node,
    ofstream& file,
    int depth
) {

    if (node == nullptr) {
        return;
    }

    // Indentation
    for (int i = 0; i < depth; i++) {
        file << "    ";
    }

    file << node->type;

    if (!node->value.empty()) {
        file << ": " << node->value;
    }

    file << endl;

    // Print children recursively
    for (auto child : node->children) {
        printAST(child, file, depth + 1);
    }
}
void Parser::saveParseTree(const string& filename) {

    if (parseTreeRoot == nullptr) {
        cout << "No parse tree available to save." << endl;
        return;
    }

    ofstream file(filename);

    if (!file.is_open()) {
        cout << "Error: Cannot create parse tree file!" << endl;
        return;
    }

    printAST(parseTreeRoot, file, 0);

    file.close();

    cout << "Parse tree saved successfully to "
         << filename << endl;
}

shared_ptr<ASTNode> Parser::generateStatement(shared_ptr<ASTNode> node) {

    if (node == nullptr) {
        return nullptr;
    }

    // 1. Declaration: int age
    if (node->type == "DECLARATION") {

        auto declaration = make_shared<ASTNode>("DECLARATION");

        auto identifier = node->children[1];

        declaration->children.push_back(
            make_shared<ASTNode>("IDENTIFIER", identifier->value)
        );

        return declaration;
    }

    // 2. Assignment: age medalo 20
    if (node->type == "ASSIGNMENT_STMT") {

        auto assignment = make_shared<ASTNode>("ASSIGNMENT");

        auto identifier = node->children[0];

        assignment->children.push_back(
            make_shared<ASTNode>("IDENTIFIER", identifier->value)
        );

        auto expression = generateExpression(node->children[2]);

        if (expression != nullptr) {
            assignment->children.push_back(expression);
        }

        return assignment;
    }

    // 3. IF-ELSE statement
    if (node->type == "IF_ELSE") {

        auto ifElse = make_shared<ASTNode>("IF_ELSE");

        // Condition
        auto conditionNode = node->children[2];

        auto condition = make_shared<ASTNode>("CONDITION");

        auto left = generateExpression(conditionNode->children[0]);
        auto relOperator = conditionNode->children[1]->children[0];
        auto right = generateExpression(conditionNode->children[2]);

        condition->children.push_back(left);

        condition->children.push_back(
            make_shared<ASTNode>("OPERATOR", relOperator->value)
        );

        condition->children.push_back(right);

        ifElse->children.push_back(condition);

        // Then block
        auto thenBlock = make_shared<ASTNode>("THEN_BLOCK");

        auto thenStatements = generateAST(node->children[5]);

        if (thenStatements != nullptr) {
            thenBlock->children = thenStatements->children;
        }

        ifElse->children.push_back(thenBlock);

        // Else block
        auto elseBlock = make_shared<ASTNode>("ELSE_BLOCK");

        auto elseStatements = generateAST(node->children[7]);

        if (elseStatements != nullptr) {
            elseBlock->children = elseStatements->children;
        }

        ifElse->children.push_back(elseBlock);

        return ifElse;
    }

    // 4. WHILE loop
    if (node->type == "WHILE_LOOP") {

        auto whileLoop = make_shared<ASTNode>("WHILE_LOOP");

        // Condition
        auto conditionNode = node->children[2];

        auto condition = make_shared<ASTNode>("CONDITION");

        auto left = generateExpression(conditionNode->children[0]);
        auto relOperator = conditionNode->children[1]->children[0];
        auto right = generateExpression(conditionNode->children[2]);

        condition->children.push_back(left);

        condition->children.push_back(
            make_shared<ASTNode>("OPERATOR", relOperator->value)
        );

        condition->children.push_back(right);

        whileLoop->children.push_back(condition);

        // Loop body
        auto body = generateAST(node->children[4]);

        if (body != nullptr) {
            whileLoop->children.push_back(body);
        }

        return whileLoop;
    }

    return nullptr;
}
shared_ptr<ASTNode> Parser::generateExpression(shared_ptr<ASTNode> node) {

    if (node == nullptr) {
        return nullptr;
    }

    // EXPRESSION -> TERM EXPRESSION_TAIL
    if (node->type == "EXPRESSION") {

        auto left = generateExpression(node->children[0]);
        auto tail = node->children[1];

        // Process all + and - operators
        while (!tail->children.empty() &&
               tail->children[0]->type != "epsilon") {

            auto operation = tail->children[0];

            auto right = generateExpression(tail->children[1]);

            auto result = make_shared<ASTNode>(
                "OPERATOR", operation->value
            );

            result->children.push_back(left);
            result->children.push_back(right);

            left = result;

            tail = tail->children[2];
        }

        return left;
    }

    // TERM -> FACTOR TERM_TAIL
    if (node->type == "TERM") {

        auto left = generateExpression(node->children[0]);
        auto tail = node->children[1];

        // Process all *, / and % operators
        while (!tail->children.empty() &&
               tail->children[0]->type != "epsilon") {

            auto operation = tail->children[0];

            auto right = generateExpression(tail->children[1]);

            auto result = make_shared<ASTNode>(
                "OPERATOR", operation->value
            );

            result->children.push_back(left);
            result->children.push_back(right);

            left = result;

            tail = tail->children[2];
        }

        return left;
    }

    // FACTOR
    if (node->type == "FACTOR") {

        auto child = node->children[0];

        if (child->type == "IDENTIFIER" ||
            child->type == "INTEGER") {

            return make_shared<ASTNode>(
                child->type, child->value
            );
        }

        // Parenthesized expression
        if (child->type == "(") {
            return generateExpression(node->children[1]);
        }
    }

    return nullptr;
}

shared_ptr<ASTNode> Parser::generateAST(shared_ptr<ASTNode> node) {

    if (node == nullptr) {
        return nullptr;
    }

    // PROGRAM
    if (node->type == "PROGRAM") {

        auto program = make_shared<ASTNode>("PROGRAM");

        auto block = generateAST(node->children[3]);

        if (block != nullptr) {
            program->children.push_back(block);
        }

        return program;
    }

    // BLOCK
    if (node->type == "BLOCK") {

        auto block = make_shared<ASTNode>("BLOCK");

        auto statements = generateAST(node->children[1]);

        if (statements != nullptr) {
            block->children = statements->children;
        }

        return block;
    }

    // STATEMENT_LIST
    if (node->type == "STATEMENT_LIST") {

        auto statementList = make_shared<ASTNode>("STATEMENT_LIST");

        // Empty statement list
        if (node->children.empty() ||
            node->children[0]->type == "epsilon") {

            return statementList;
        }

        // First statement
        auto statement = generateStatement(node->children[0]->children[0]);

        if (statement != nullptr) {
            statementList->children.push_back(statement);
        }

        // Remaining statements
        auto remaining = generateAST(node->children[1]);

        if (remaining != nullptr) {

            for (auto child : remaining->children) {
                statementList->children.push_back(child);
            }
        }

        return statementList;
    }

    return nullptr;
}