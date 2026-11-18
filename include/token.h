
#ifndef TOKEN_H
#define TOKEN_H

#include <string>
using namespace std;

// Different types of tokens in Citu
enum class TokenType {
    KEYWORD,
    IDENTIFIER,
    INTEGER,

    ASSIGNMENT,
    EQUAL,

    PLUS,
    MINUS,
    MULTIPLY,
    DIVIDE,
    MODULO,

    LESS_THAN,
    GREATER_THAN,
    LESS_EQUAL,
    GREATER_EQUAL,
    NOT_EQUAL,

    LPAREN,
    RPAREN,

    EOF_TOKEN,
    INVALID
};

// Structure to store information about each token
struct Token {
    TokenType type;
    string lexeme;
    int line;
    int column;
};

#endif
