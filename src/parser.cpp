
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

    ofstream outputFile(filename);

    if (!outputFile.is_open()) {
        cout << "Error: Cannot create AST file!" << endl;
        return;
    }

    outputFile << "AST generation is not implemented yet.\n";

    outputFile.close();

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

    stack<string> parsingStack;

    // Initialize stack
    parsingStack.push("$");
    parsingStack.push("PROGRAM");

    int errorCount = 0;

    cout << "\n========== PREDICTIVE PARSING ==========\n";

    while (!parsingStack.empty()) {

        string top = parsingStack.top();

        string currentInput;

        if (position < tokens.size()) {
            currentInput = getInputSymbol(tokens[position]);
        }
        else {
            currentInput = "$";
        }

        // Case 1: Both stack and input have $
        if (top == "$" && currentInput == "$") {
            parsingStack.pop();
            break;
        }

        // Case 2: Stack top is a terminal
        if (terminals.find(top) != terminals.end()) {

            if (top == currentInput) {

                parsingStack.pop();
                position++;
            }
            else {

                cout << "Syntax Error: Expected '"
                     << top << "' but found '"
                     << currentInput << "'"
                     << endl;

                errorCount++;

                // Assume the expected terminal was missing
                parsingStack.pop();
            }
        }

        // Case 3: Stack top is a non-terminal
        else if (nonTerminals.find(top) != nonTerminals.end()) {

            auto entry = parsingTable.find({top, currentInput});

            // A production exists in the parsing table
            if (entry != parsingTable.end()) {

                int productionIndex = entry->second;

                Production production = grammar[productionIndex];

                parsingStack.pop();

                // Push RHS in reverse order
                for (int i = production.right.size() - 1; i >= 0; i--) {

                    if (production.right[i] != "epsilon") {
                        parsingStack.push(production.right[i]);
                    }
                }
            }

            // No production exists: syntax error
            else {

                cout << "Syntax Error: Unexpected '"
                     << currentInput
                     << "' while parsing "
                     << top << endl;

                errorCount++;

                // Synchronize using FOLLOW set
                if (currentInput == "$" ||
                    followSets[top].find(currentInput) != followSets[top].end()) {

                    parsingStack.pop();
                }
                else {

                    // Discard unexpected input token
                    position++;
                }
            }
        }

        // Case 4: Invalid symbol
        else {

            cout << "Parser Error: Unknown grammar symbol: "
                 << top << endl;

            errorCount++;
            parsingStack.pop();
        }
    }

    // Final result
    cout << "\n========== PARSING RESULT ==========\n";

    if (errorCount == 0 && parsingStack.empty()) {
        cout << "Syntax analysis successful!" << endl;
        cout << "Program is syntactically valid." << endl;
    }
    else {
        cout << "Syntax analysis failed!" << endl;
        cout << "Total syntax errors: " << errorCount << endl;
    }
}