
#ifndef LEXER_H
#define LEXER_H

#include "token.h"
#include <string>
#include <vector>

using namespace std;

class Lexer {
private:
    string source;
    vector<Token> tokens;

    int position;
    int line;
    int column;

    char currentChar();
    void advance();
    void skipWhitespace();

    void readIdentifierOrKeyword();
    void readNumber();

    void addToken(TokenType type, string lexeme,
                  int tokenLine, int tokenColumn);

public:
    Lexer(string sourceCode);

    vector<Token> tokenize();

    void saveTokens(const string& filename);
};

#endif
