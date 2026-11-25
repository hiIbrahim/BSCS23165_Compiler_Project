
#ifndef PARSER_H
#define PARSER_H

#include "token.h"
#include <string>
#include <vector>
#include <map>
#include <set>

using namespace std;

class Parser {

private:

    // Tokens received from lexer
    vector<Token> tokens;

    // Current token position
    int position;

    // Grammar representation
    struct Production {
        string left;
        vector<string> right;
    };

    vector<Production> grammar;

    // Grammar symbols
    set<string> nonTerminals;
    set<string> terminals;

    // FIRST and FOLLOW sets
    map<string, set<string>> firstSets;
    map<string, set<string>> followSets;

    // Initialize grammar
    void initializeGrammar();

    // Identify grammar terminals
    void identifyTerminals();

    // Calculate FIRST sets
    void calculateFirstSets();
    
    void displayFirstSets();
    // Calculate FIRST of a sequence of symbols
    set<string> firstOfSequence(vector<string> symbols);

    // Calculate FOLLOW sets
    void calculateFollowSets();

    // Display FOLLOW sets
    void displayFollowSets();

    // LL(1) parsing table
    map<pair<string, string>, int> parsingTable;

    // Construct parsing table
    void constructParsingTable();

    // Display parsing table
    void displayParsingTable();

    TokenType stringToTokenType(const string& name);

    string getInputSymbol(const Token& token);
    void parseTokens();

public:
    Parser();

    bool loadTokens(const string& filename);

    void parse();
    void saveAST(const string& filename);


};

#endif
