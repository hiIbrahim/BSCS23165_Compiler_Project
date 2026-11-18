
#include "../include/lexer.h"

#include <fstream>
#include <iostream>
#include <cctype>
#include <unordered_set>

using namespace std;

unordered_set<string> keywords = {
    "main",
    "int",
    "shuru",
    "khatam",
    "jabtak",
    "agar",
    "magar"
};


string tokenTypeToString(TokenType type) {

    switch (type) {

        case TokenType::KEYWORD: return "KEYWORD";
        case TokenType::IDENTIFIER: return "IDENTIFIER";
        case TokenType::INTEGER: return "INTEGER";

        case TokenType::ASSIGNMENT: return "ASSIGNMENT";
        case TokenType::EQUAL: return "EQUAL";

        case TokenType::PLUS: return "PLUS";
        case TokenType::MINUS: return "MINUS";
        case TokenType::MULTIPLY: return "MULTIPLY";
        case TokenType::DIVIDE: return "DIVIDE";
        case TokenType::MODULO: return "MODULO";

        case TokenType::LESS_THAN: return "LESS_THAN";
        case TokenType::GREATER_THAN: return "GREATER_THAN";
        case TokenType::LESS_EQUAL: return "LESS_EQUAL";
        case TokenType::GREATER_EQUAL: return "GREATER_EQUAL";
        case TokenType::NOT_EQUAL: return "NOT_EQUAL";

        case TokenType::LPAREN: return "LPAREN";
        case TokenType::RPAREN: return "RPAREN";

        case TokenType::EOF_TOKEN: return "EOF_TOKEN";
        case TokenType::INVALID: return "INVALID";

        default: return "UNKNOWN";
    }
}



// Constructor
Lexer::Lexer(string sourceCode) {
    source = sourceCode;
    position = 0;
    line = 1;
    column = 1;
}

// Returns the current character
char Lexer::currentChar() {
    if (position >= source.length())
        return '\0';

    return source[position];
}

// Moves to the next character
void Lexer::advance() {
    if (currentChar() == '\n') {
        line++;
        column = 1;
    }
    else {
        column++;
    }

    position++;
}

// Adds a token to the token list
void Lexer::addToken(TokenType type, string lexeme,
                     int tokenLine, int tokenColumn) {

    tokens.push_back({type, lexeme, tokenLine, tokenColumn});
}

// Skips spaces, tabs and newlines
void Lexer::skipWhitespace() {

    while (isspace(static_cast<unsigned char>(currentChar()))) {
        advance();
    }
}

// Identifies keywords and identifiers

void Lexer::readIdentifierOrKeyword() {

    int startLine = line;
    int startColumn = column;

    string word;

    // Read letters and digits
    while (isalnum(static_cast<unsigned char>(currentChar()))) {
        word += currentChar();
        advance();
    }

    // Check whether the word is a reserved keyword
    if (keywords.find(word) != keywords.end()) {

        addToken(TokenType::KEYWORD, word,
                 startLine, startColumn);
    }

    // Check assignment operator
    else if (word == "medalo") {

        addToken(TokenType::ASSIGNMENT, word,
                 startLine, startColumn);
    }

    // Otherwise, it is an identifier
    else {

        addToken(TokenType::IDENTIFIER, word,
                 startLine, startColumn);
    }
}


// Identifies integer constants
void Lexer::readNumber() {

    int startLine = line;
    int startColumn = column;

    string number;

    while (isdigit(static_cast<unsigned char>(currentChar()))) {
        number += currentChar();
        advance();
    }

    addToken(TokenType::INTEGER, number,
             startLine, startColumn);
}

// Performs lexical analysis
vector<Token> Lexer::tokenize() {

    while (currentChar() != '\0') {

        skipWhitespace();

        if (currentChar() == '\0')
            break;

        int startLine = line;
        int startColumn = column;

        char ch = currentChar();

        // Identifier or keyword
        if (isalpha(static_cast<unsigned char>(ch))) {
            readIdentifierOrKeyword();
        }

        // Integer
        else if (isdigit(static_cast<unsigned char>(ch))) {
            readNumber();
        }

        else {

            switch (ch) {

                case '+':
                    addToken(TokenType::PLUS, "+", startLine, startColumn);
                    advance();
                    break;

                case '-':
                    addToken(TokenType::MINUS, "-", startLine, startColumn);
                    advance();
                    break;

                case '*':
                    addToken(TokenType::MULTIPLY, "*", startLine, startColumn);
                    advance();
                    break;

                case '/':
                    addToken(TokenType::DIVIDE, "/", startLine, startColumn);
                    advance();
                    break;

                case '%':
                    addToken(TokenType::MODULO, "%", startLine, startColumn);
                    advance();
                    break;

                case '(':
                    addToken(TokenType::LPAREN, "(", startLine, startColumn);
                    advance();
                    break;

                case ')':
                    addToken(TokenType::RPAREN, ")", startLine, startColumn);
                    advance();
                    break;

                case '<':
                    advance();

                    if (currentChar() == '=') {
                        addToken(TokenType::LESS_EQUAL, "<=",
                                 startLine, startColumn);
                        advance();
                    }
                    else {
                        addToken(TokenType::LESS_THAN, "<",
                                 startLine, startColumn);
                    }
                    break;

                case '>':
                    advance();

                    if (currentChar() == '=') {
                        addToken(TokenType::GREATER_EQUAL, ">=",
                                 startLine, startColumn);
                        advance();
                    }
                    else {
                        addToken(TokenType::GREATER_THAN, ">",
                                 startLine, startColumn);
                    }
                    break;

                case '!':
                    advance();

                    if (currentChar() == '=') {
                        addToken(TokenType::NOT_EQUAL, "!=",
                                 startLine, startColumn);
                        advance();
                    }
                    else {
                        addToken(TokenType::INVALID, "!",
                                 startLine, startColumn);
                    }
                    break;

                case '=':
                    addToken(TokenType::EQUAL, "=",
                             startLine, startColumn);
                    advance();
                    break;

                default:
                    addToken(TokenType::INVALID, string(1, ch),
                             startLine, startColumn);
                    advance();
                    break;
            }
        }
    }

    // Add end-of-file token
    addToken(TokenType::EOF_TOKEN, "", line, column);

    return tokens;
}


void Lexer::saveTokens(const string& filename) {

    ofstream file(filename);

    if (!file.is_open()) {
        cerr << "Error: Cannot create token file: "
             << filename << endl;
        return;
    }

    for (const Token& token : tokens) {

        file << tokenTypeToString(token.type) << "|"
             << token.lexeme << "|"
             << token.line << "|"
             << token.column << "\n";
    }

    file.close();

    cout << "Tokens saved successfully to "
         << filename << endl;
}
