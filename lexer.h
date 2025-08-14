#ifndef __LEXER_H__
#define __LEXER_H__
#include <string>
#include <vector>
#include <unordered_map>
#include <iostream>

enum class TokenType {
    IDENTIFIER,
    NUMBER,
    STRING,
    KEYWORD,
    OPERATOR,
    PUNCTUATION,
    PLUS,
    MINUS,
    MULTIPLY,
    DIVIDE,
    ASSIGN,
    EQUAL,
    NOT_EQUAL,
    LESS_THAN,
    GREATER_THAN,
    LESS_EQUAL,
    GREATER_EQUAL,
    LEFT_PAREN,
    RIGHT_PAREN,
    LEFT_BRACE,
    RIGHT_BRACE,
    SEMICOLON,
    COMMA,
    IF,
    ELSE,
    WHILE,
    FOR,
    RETURN,
    LET,
    WHITESPACE,
    COMMENT,
    ERROR,
    FUNCTION,
    INVALID,
    END_OF_FILE
};

struct Position {
    int line;
    int column;

    Position(int l = 1, int c = 1) : line(l), column(c) {}
};

struct token {
    TokenType type;
    std::string value;
    Position position;
    token(TokenType t, const std::string& v, Position pos): type(t), value(v), position(pos) {}
};

class lexer {
    private:
        std::string source_code;
        int size;
        Position position;
        int current;
        std::unordered_map<std::string, TokenType> keywords;

        void initKeywords() {
            keywords["if"] = TokenType::IF;
            keywords["else"] = TokenType::ELSE;
            keywords["while"] = TokenType::WHILE;
            keywords["for"] = TokenType::FOR;
            keywords["return"] = TokenType::RETURN;
            keywords["let"] = TokenType::LET;
            keywords["fn"] = TokenType::FUNCTION;
        }

        char advance() {
                if (current < size) {
                    char c = source_code[current];
                    current++;
                    if (c == '\n') {
                        position.line++;
                        position.column = 1;
                    } else {
                        position.column++;
                    }
                    return c;
                }else {
                    return '\0';
                }
        }

        char peek(int offset = 0) {
            if (current + offset < size) {
                return source_code[current + offset];
            }else {
                return '\0';
            }
        }

        token makeToken(TokenType type, const std::string& value) const {
                return token(type, value, position);
        }

        void skipWhitespace() {
            while (std::isspace(peek()) && peek() != '\0') {
                advance();
            }
        }

        token scanString() {
            Position startPos = position;
            std::string value;

            advance(); // Skip opening quote

            while (peek() != '"' && peek() != '\0') {
                if (peek() == '\\') {
                    advance(); // Skip backslash
                    char escaped = advance();
                    switch (escaped) {
                        case 'n': value += '\n'; break;
                        case 't': value += '\t'; break;
                        case 'r': value += '\r'; break;
                        case '\\': value += '\\'; break;
                        case '"': value += '"'; break;
                        default: value += escaped; break;
                    }
                } else {
                    value += advance();
                }
            }

            if (peek() == '"') {
                advance(); // Skip closing quote
            } else {
                return token(TokenType::INVALID, "Unterminated string", startPos);
            }

            return token(TokenType::STRING, value, startPos);
        }

        token scanNumber() {
            Position startPos = position;
            std::string value;

            while (std::isdigit(peek())) {
                value += advance();
            }

            if (peek() == '.' && std::isdigit(peek(1))) {
                value += advance();
                while (std::isdigit(peek())) {
                    value += advance();
                }
            }

            return token(TokenType::NUMBER, value, startPos);
        }

        token scanIdentifier() {
            Position startPos = position;
            std::string value;

            while (std::isalnum(peek()) || peek() == '_') {
                value += advance();
            }

            auto it = keywords.find(value);
            TokenType type = (it != keywords.end()) ? it->second : TokenType::IDENTIFIER;
            return token(type, value, startPos);
        }
        token scanComment() {
            Position startPos = position;
            std::string value;

            if (peek() == '/' && peek(1) == '/') {
                advance();
                advance();

                while (peek() != '\n' && peek() != '\0') {
                    value += advance();
                }

                return token(TokenType::COMMENT, value, startPos);
            }

            if (peek() == '/' && peek(1) == '*') {
                advance();
                advance();

                while (!(peek() == '*' && peek(1) == '/') && peek() != '\0') {
                    value += advance();
                }

                if (peek() == '*' && peek(1) == '/') {
                    advance();
                    advance();
                }

                return token(TokenType::COMMENT, value, startPos);
            }

            return token(TokenType::INVALID, "Invalid comment", startPos);
        }

    public:
        lexer(const std::string& input): source_code(input), position(1,1), current(0), size(input.length()){
            initKeywords();
        };

        token nextToken() {
            skipWhitespace();

            if (current >= size) {
                return makeToken(TokenType::END_OF_FILE, "");
            }

            Position startPos = position;
            char c = peek();

            if (std::isdigit(c)) {
                return scanNumber();
            }

            if (std::isalpha(c) || c == '_') {
                return scanIdentifier();
            }

            if (c == '"') {
                return scanString();
            }

            if (c == '/' && (peek(1) == '/' || peek(1) == '*')) {
                return scanComment();
            }

            advance();

            switch (c) {
                case '+': return makeToken(TokenType::PLUS, "+");
                case '-': return makeToken(TokenType::MINUS, "-");
                case '*': return makeToken(TokenType::MULTIPLY, "*");
                case '/': return makeToken(TokenType::DIVIDE, "/");
                case '(': return makeToken(TokenType::LEFT_PAREN, "(");
                case ')': return makeToken(TokenType::RIGHT_PAREN, ")");
                case '{': return makeToken(TokenType::LEFT_BRACE, "{");
                case '}': return makeToken(TokenType::RIGHT_BRACE, "}");
                case ';': return makeToken(TokenType::SEMICOLON, ";");
                case ',': return makeToken(TokenType::COMMA, ",");

                case '=':
                    if (peek() == '=') {
                        advance();
                        return makeToken(TokenType::EQUAL, "==");
                    }
                    return makeToken(TokenType::ASSIGN, "=");

                case '!':
                    if (peek() == '=') {
                        advance();
                        return makeToken(TokenType::NOT_EQUAL, "!=");
                    }
                    return makeToken(TokenType::INVALID, "!");

                case '<':
                    if (peek() == '=') {
                        advance();
                        return makeToken(TokenType::LESS_EQUAL, "<=");
                    }
                    return makeToken(TokenType::LESS_THAN, "<");

                case '>':
                    if (peek() == '=') {
                        advance();
                        return makeToken(TokenType::GREATER_EQUAL, ">=");
                    }
                    return makeToken(TokenType::GREATER_THAN, ">");

                default:
                    return makeToken(TokenType::INVALID, std::string(1, c));
            }
        }

        std::vector<token> tokenize() {
            std::vector<token> tokens;
            token token = nextToken();

            while (token.type != TokenType::END_OF_FILE) {
                if (token.type != TokenType::WHITESPACE && token.type != TokenType::COMMENT) {
                    tokens.push_back(token);
                }
                token = nextToken();
            }

            tokens.push_back(token);
            return tokens;
        }

        // Helper function to convert TokenType to string for debugging
        static std::string tokenTypeToString(TokenType type) {
            switch (type) {
                case TokenType::NUMBER: return "NUMBER";
                case TokenType::STRING: return "STRING";
                case TokenType::IDENTIFIER: return "IDENTIFIER";
                case TokenType::IF: return "IF";
                case TokenType::ELSE: return "ELSE";
                case TokenType::WHILE: return "WHILE";
                case TokenType::FOR: return "FOR";
                case TokenType::RETURN: return "RETURN";
                case TokenType::LET: return "LET";
                case TokenType::FUNCTION: return "FUNCTION";
                case TokenType::PLUS: return "PLUS";
                case TokenType::MINUS: return "MINUS";
                case TokenType::MULTIPLY: return "MULTIPLY";
                case TokenType::DIVIDE: return "DIVIDE";
                case TokenType::ASSIGN: return "ASSIGN";
                case TokenType::EQUAL: return "EQUAL";
                case TokenType::NOT_EQUAL: return "NOT_EQUAL";
                case TokenType::LESS_THAN: return "LESS_THAN";
                case TokenType::GREATER_THAN: return "GREATER_THAN";
                case TokenType::LESS_EQUAL: return "LESS_EQUAL";
                case TokenType::GREATER_EQUAL: return "GREATER_EQUAL";
                case TokenType::LEFT_PAREN: return "LEFT_PAREN";
                case TokenType::RIGHT_PAREN: return "RIGHT_PAREN";
                case TokenType::LEFT_BRACE: return "LEFT_BRACE";
                case TokenType::RIGHT_BRACE: return "RIGHT_BRACE";
                case TokenType::SEMICOLON: return "SEMICOLON";
                case TokenType::COMMA: return "COMMA";
                case TokenType::WHITESPACE: return "WHITESPACE";
                case TokenType::COMMENT: return "COMMENT";
                case TokenType::END_OF_FILE: return "END_OF_FILE";
                case TokenType::INVALID: return "INVALID";
                default: return "UNKNOWN";
            }
        }
};

#endif
