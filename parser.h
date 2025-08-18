#ifndef __PARSER_FIXED_H__
#define __PARSER_FIXED_H__

#include "lexer.h"
#include <memory>
#include <vector>
#include <string>

class ASTNode;
class Expression;
class Statement;
class Type;

using ASTNodePtr = std::unique_ptr<ASTNode>;
using ExpressionPtr = std::unique_ptr<Expression>;
using StatementPtr = std::unique_ptr<Statement>;
using TypePtr = std::unique_ptr<Type>;

class ASTNode {
public:
    virtual ~ASTNode() = default;
    virtual std::string toString() const = 0;
};

class Type : public ASTNode {
public:
    enum TypeKind { INT, STRING, BOOL, ARRAY, MIXED_ARRAY, VOID };
    TypeKind kind;
    std::vector<TypePtr> elementTypes;
    TypePtr elementType;

    Type(TypeKind k) : kind(k) {}
    Type(TypeKind k, TypePtr elemType) : kind(k), elementType(std::move(elemType)) {}
    Type(TypeKind k, std::vector<TypePtr> elemTypes) : kind(k), elementTypes(std::move(elemTypes)) {}

    std::string toString() const override {
        switch (kind) {
            case INT: return "int";
            case STRING: return "string";
            case BOOL: return "bool";
            case VOID: return "void";
            case ARRAY: return elementType->toString() + "[]";
            case MIXED_ARRAY: {
                std::string result = "{";
                for (size_t i = 0; i < elementTypes.size(); ++i) {
                    result += elementTypes[i]->toString();
                    if (i < elementTypes.size() - 1) result += ",";
                }
                result += "}";
                return result;
            }
        }
        return "unknown";
    }
};

class Expression : public ASTNode {
public:
    virtual ~Expression() = default;
};

class IntegerLiteral : public Expression {
public:
    int value;
    IntegerLiteral(int v) : value(v) {}
    std::string toString() const override { return std::to_string(value); }
};

class StringLiteral : public Expression {
public:
    std::string value;
    StringLiteral(const std::string& v) : value(v) {}
    std::string toString() const override { return "\"" + value + "\""; }
};

class BooleanLiteral : public Expression {
public:
    bool value;
    BooleanLiteral(bool v) : value(v) {}
    std::string toString() const override { return value ? "true" : "false"; }
};

class Identifier : public Expression {
public:
    std::string name;
    Identifier(const std::string& n) : name(n) {}
    std::string toString() const override { return name; }
};

// Binary expression
class BinaryExpression : public Expression {
public:
    enum Operator {
        ADD, SUB, MUL, DIV,
        EQ, NE, LT, GT, LE, GE,
        AND, OR
    };

    ExpressionPtr left;
    Operator op;
    ExpressionPtr right;

    BinaryExpression(ExpressionPtr l, Operator o, ExpressionPtr r)
        : left(std::move(l)), op(o), right(std::move(r)) {}

    std::string toString() const override {
        std::string opStr;
        switch (op) {
            case ADD: opStr = "+"; break;
            case SUB: opStr = "-"; break;
            case MUL: opStr = "*"; break;
            case DIV: opStr = "/"; break;
            case EQ: opStr = "=="; break;
            case NE: opStr = "!="; break;
            case LT: opStr = "<"; break;
            case GT: opStr = ">"; break;
            case LE: opStr = "<="; break;
            case GE: opStr = ">="; break;
            case AND: opStr = "&&"; break;
            case OR: opStr = "||"; break;
        }
        return "(" + left->toString() + " " + opStr + " " + right->toString() + ")";
    }
};

class UnaryExpression : public Expression {
public:
    enum Operator { NOT, MINUS, PLUS, POST_INCREMENT, POST_DECREMENT };
    Operator op;
    ExpressionPtr operand;

    UnaryExpression(Operator o, ExpressionPtr operand) : op(o), operand(std::move(operand)) {}

    std::string toString() const override {
        std::string opStr;
        switch (op) {
            case NOT: opStr = "!"; return opStr + operand->toString();
            case MINUS: opStr = "-"; return opStr + operand->toString();
            case PLUS: opStr = "+"; return opStr + operand->toString();
            case POST_INCREMENT: return operand->toString() + "++";
            case POST_DECREMENT: return operand->toString() + "--";
        }
        return opStr + operand->toString();
    }
};

class ArrayLiteral : public Expression {
public:
    std::vector<ExpressionPtr> elements;

    ArrayLiteral(std::vector<ExpressionPtr> elems) : elements(std::move(elems)) {}

    std::string toString() const override {
        std::string result = "[";
        for (size_t i = 0; i < elements.size(); ++i) {
            result += elements[i]->toString();
            if (i < elements.size() - 1) result += ", ";
        }
        result += "]";
        return result;
    }
};

class ArrayAccess : public Expression {
public:
    ExpressionPtr array;
    ExpressionPtr index;

    ArrayAccess(ExpressionPtr arr, ExpressionPtr idx) : array(std::move(arr)), index(std::move(idx)) {}

    std::string toString() const override {
        return array->toString() + "[" + index->toString() + "]";
    }
};

class FunctionCall : public Expression {
public:
    std::string functionName;
    std::vector<ExpressionPtr> arguments;

    FunctionCall(const std::string& name, std::vector<ExpressionPtr> args)
        : functionName(name), arguments(std::move(args)) {}

    std::string toString() const override {
        std::string result = functionName + "(";
        for (size_t i = 0; i < arguments.size(); ++i) {
            result += arguments[i]->toString();
            if (i < arguments.size() - 1) result += ", ";
        }
        result += ")";
        return result;
    }
};

class Statement : public ASTNode {
public:
    virtual ~Statement() = default;
};

class VariableDeclaration : public Statement {
public:
    TypePtr type;
    std::string name;
    ExpressionPtr initializer;

    VariableDeclaration(TypePtr t, const std::string& n, ExpressionPtr init = nullptr)
        : type(std::move(t)), name(n), initializer(std::move(init)) {}

    std::string toString() const override {
        std::string result = type->toString() + " " + name;
        if (initializer) {
            result += " = " + initializer->toString();
        }
        result += ";";
        return result;
    }
};

class AssignmentStatement : public Statement {
public:
    std::string variable;
    ExpressionPtr value;
    ExpressionPtr index; // null if not array assignment

    AssignmentStatement(const std::string& var, ExpressionPtr val, ExpressionPtr idx = nullptr)
        : variable(var), value(std::move(val)), index(std::move(idx)) {}

    std::string toString() const override {
        std::string result = variable;
        if (index) {
            result += "[" + index->toString() + "]";
        }
        result += " = " + value->toString() + ";";
        return result;
    }
};

class ExpressionStatement : public Statement {
public:
    ExpressionPtr expression;

    ExpressionStatement(ExpressionPtr expr) : expression(std::move(expr)) {}

    std::string toString() const override {
        return expression->toString() + ";";
    }
};

class Block : public Statement {
public:
    std::vector<StatementPtr> statements;

    Block(std::vector<StatementPtr> stmts) : statements(std::move(stmts)) {}

    std::string toString() const override {
        std::string result = "{\n";
        for (const auto& stmt : statements) {
            result += "  " + stmt->toString() + "\n";
        }
        result += "}";
        return result;
    }
};

class IfStatement : public Statement {
public:
    ExpressionPtr condition;
    StatementPtr thenBranch;
    StatementPtr elseBranch;

    IfStatement(ExpressionPtr cond, StatementPtr then, StatementPtr elseBr = nullptr)
        : condition(std::move(cond)), thenBranch(std::move(then)), elseBranch(std::move(elseBr)) {}

    std::string toString() const override {
        return "if " + condition->toString() + " " + thenBranch->toString() +
               (elseBranch ? " else " + elseBranch->toString() : "");
    }
};

class WhileStatement : public Statement {
public:
    ExpressionPtr condition;
    StatementPtr body;

    WhileStatement(ExpressionPtr cond, StatementPtr b) : condition(std::move(cond)), body(std::move(b)) {}

    std::string toString() const override {
        return "while " + condition->toString() + " " + body->toString();
    }
};

class ForStatement : public Statement {
public:
    StatementPtr init;
    ExpressionPtr condition;
    ExpressionPtr update;
    StatementPtr body;

    ForStatement(StatementPtr i, ExpressionPtr cond, ExpressionPtr upd, StatementPtr b)
        : init(std::move(i)), condition(std::move(cond)), update(std::move(upd)), body(std::move(b)) {}

    std::string toString() const override {
        return "for " + (init ? init->toString() : "") + " " +
               (condition ? condition->toString() : "") + "; " +
               (update ? update->toString() : "") + " " + body->toString();
    }
};

class ReturnStatement : public Statement {
public:
    ExpressionPtr value;

    ReturnStatement(ExpressionPtr val = nullptr) : value(std::move(val)) {}

    std::string toString() const override {
        if (value) {
            return "return " + value->toString() + ";";
        }
        return "return;";
    }
};

class Parameter : public ASTNode {
public:
    TypePtr type;
    std::string name;

    Parameter(TypePtr t, const std::string& n) : type(std::move(t)), name(n) {}

    std::string toString() const override {
        return type->toString() + " " + name;
    }
};

class FunctionDeclaration : public ASTNode {
public:
    std::string name;
    std::vector<std::unique_ptr<Parameter>> parameters;
    TypePtr returnType;
    std::unique_ptr<Block> body;

    FunctionDeclaration(const std::string& n, std::vector<std::unique_ptr<Parameter>> params,
                       TypePtr retType, std::unique_ptr<Block> b)
        : name(n), parameters(std::move(params)), returnType(std::move(retType)), body(std::move(b)) {}

    std::string toString() const override {
        std::string result = "fn " + name + "(";
        for (size_t i = 0; i < parameters.size(); ++i) {
            result += parameters[i]->toString();
            if (i < parameters.size() - 1) result += ", ";
        }
        result += ")";
        if (returnType && returnType->kind != Type::VOID) {
            result += ": " + returnType->toString();
        }
        result += " " + body->toString();
        return result;
    }
};

class Program : public ASTNode {
public:
    std::vector<std::unique_ptr<FunctionDeclaration>> functions;

    Program(std::vector<std::unique_ptr<FunctionDeclaration>> funcs) : functions(std::move(funcs)) {}

    std::string toString() const override {
        std::string result;
        for (const auto& func : functions) {
            result += func->toString() + "\n\n";
        }
        return result;
    }
};

class Parser {
private:
    std::vector<token> tokens;
    size_t current;

    token peek() {
        if (current >= tokens.size()) {
            return token(TokenType::END_OF_FILE, "", Position());
        }
        return tokens[current];
    }

    token advance() {
        if (current < tokens.size()) {
            return tokens[current++];
        }
        return token(TokenType::END_OF_FILE, "", Position());
    }

    bool match(TokenType type) {
        if (peek().type == type) {
            advance();
            return true;
        }
        return false;
    }

    bool check(TokenType type) {
        return peek().type == type;
    }

    token consume(TokenType type, const std::string& message) {
        if (check(type)) {
            return advance();
        }
        std::cerr << message << " at line " << peek().position.line << std::endl;
        std::exit(1);
    }

public:
    Parser(const std::vector<token>& tokens) : tokens(tokens), current(0) {}

    std::unique_ptr<Program> parse() {
        std::vector<std::unique_ptr<FunctionDeclaration>> functions;

        while (!check(TokenType::END_OF_FILE)) {
            functions.push_back(parseFunction());
        }

        return std::make_unique<Program>(std::move(functions));
    }

private:
    std::unique_ptr<FunctionDeclaration> parseFunction() {
        consume(TokenType::FUNCTION, "Expected 'fn'");
        token name = consume(TokenType::IDENTIFIER, "Expected function name");
        consume(TokenType::LEFT_PAREN, "Expected '('");

        std::vector<std::unique_ptr<Parameter>> parameters;
        if (!check(TokenType::RIGHT_PAREN)) {
            do {
                TypePtr paramType = parseType();
                token paramName = consume(TokenType::IDENTIFIER, "Expected parameter name");
                parameters.push_back(std::make_unique<Parameter>(std::move(paramType), paramName.value));
            } while (match(TokenType::COMMA));
        }

        consume(TokenType::RIGHT_PAREN, "Expected ')'");

        TypePtr returnType = std::make_unique<Type>(Type::VOID);
        if (match(TokenType::COLON)) {
            returnType = parseType();
        }

        std::unique_ptr<Block> body = parseBlock();

        return std::make_unique<FunctionDeclaration>(name.value, std::move(parameters),
                                                   std::move(returnType), std::move(body));
    }

    TypePtr parseType() {
        if (match(TokenType::INT_TYPE)) {
            if (match(TokenType::LEFT_SQUARE)) {
                consume(TokenType::RIGHT_SQUARE, "Expected ']'");
                return std::make_unique<Type>(Type::ARRAY, std::make_unique<Type>(Type::INT));
            }
            return std::make_unique<Type>(Type::INT);
        }

        if (match(TokenType::STRING_TYPE)) {
            if (match(TokenType::LEFT_SQUARE)) {
                consume(TokenType::RIGHT_SQUARE, "Expected ']'");
                return std::make_unique<Type>(Type::ARRAY, std::make_unique<Type>(Type::STRING));
            }
            return std::make_unique<Type>(Type::STRING);
        }

        if (match(TokenType::BOOL_TYPE)) {
            if (match(TokenType::LEFT_SQUARE)) {
                consume(TokenType::RIGHT_SQUARE, "Expected ']'");
                return std::make_unique<Type>(Type::ARRAY, std::make_unique<Type>(Type::BOOL));
            }
            return std::make_unique<Type>(Type::BOOL);
        }

        if (match(TokenType::LEFT_BRACE)) {
            std::vector<TypePtr> types;
            do {
                types.push_back(parseType());
            } while (match(TokenType::COMMA));
            consume(TokenType::RIGHT_BRACE, "Expected '}'");
            return std::make_unique<Type>(Type::MIXED_ARRAY, std::move(types));
        }

        std::cerr << "Expected type at line " << peek().position.line << std::endl;
        std::exit(1);
    }

    std::unique_ptr<Block> parseBlock() {
        consume(TokenType::LEFT_BRACE, "Expected '{'");
        std::vector<StatementPtr> statements;

        while (!check(TokenType::RIGHT_BRACE) && !check(TokenType::END_OF_FILE)) {
            statements.push_back(parseStatement());
        }

        consume(TokenType::RIGHT_BRACE, "Expected '}'");
        return std::make_unique<Block>(std::move(statements));
    }

    StatementPtr parseArrayDeclaration() {
        token name = consume(TokenType::IDENTIFIER, "Expected variable name");

        TypePtr type = nullptr;

        if (match(TokenType::LEFT_BRACE)) {
            std::vector<TypePtr> elementTypes;

            do {
                elementTypes.push_back(parseType());
            } while (match(TokenType::COMMA));

            consume(TokenType::RIGHT_BRACE, "Expected '}'");
            type = std::make_unique<Type>(Type::MIXED_ARRAY, std::move(elementTypes));
        } else {
            type = nullptr; // Will be inferred
        }

        consume(TokenType::ASSIGN, "Expected '='");
        ExpressionPtr initializer = parseExpression();

        if (!type) {
            if (auto arrayLit = dynamic_cast<ArrayLiteral*>(initializer.get())) {
                if (!arrayLit->elements.empty()) {
                    if (dynamic_cast<StringLiteral*>(arrayLit->elements[0].get())) {
                        type = std::make_unique<Type>(Type::ARRAY, std::make_unique<Type>(Type::STRING));
                    } else if (dynamic_cast<IntegerLiteral*>(arrayLit->elements[0].get())) {
                        type = std::make_unique<Type>(Type::ARRAY, std::make_unique<Type>(Type::INT));
                    } else if (dynamic_cast<BooleanLiteral*>(arrayLit->elements[0].get())) {
                        type = std::make_unique<Type>(Type::ARRAY, std::make_unique<Type>(Type::BOOL));
                    } else {
                        std::vector<TypePtr> elementTypes;
                        elementTypes.push_back(std::make_unique<Type>(Type::STRING)); // Default mixed
                        elementTypes.push_back(std::make_unique<Type>(Type::INT));
                        type = std::make_unique<Type>(Type::MIXED_ARRAY, std::move(elementTypes));
                    }
                } else {
                    type = std::make_unique<Type>(Type::ARRAY, std::make_unique<Type>(Type::INT));
                }
            } else {
                // Not an array literal, treat as mixed
                std::vector<TypePtr> elementTypes;
                elementTypes.push_back(std::make_unique<Type>(Type::STRING));
                elementTypes.push_back(std::make_unique<Type>(Type::INT));
                type = std::make_unique<Type>(Type::MIXED_ARRAY, std::move(elementTypes));
            }
        }

        consume(TokenType::SEMICOLON, "Expected ';'");
        return std::make_unique<VariableDeclaration>(std::move(type), name.value, std::move(initializer));
    }

    StatementPtr parseStatement() {
        if (check(TokenType::INT_TYPE) || check(TokenType::STRING_TYPE) ||
            check(TokenType::BOOL_TYPE)) {
            return parseVariableDeclaration();
        }

        if (check(TokenType::IF)) {
            return parseIfStatement();
        }

        if (check(TokenType::WHILE)) {
            return parseWhileStatement();
        }

        if (check(TokenType::FOR)) {
            return parseForStatement();
        }

        if (check(TokenType::RETURN)) {
            return parseReturnStatement();
        }

        if (check(TokenType::LEFT_BRACE)) {
            return parseBlock();
        }
        // Check for assignment vs expression statement
        if (check(TokenType::IDENTIFIER)) {
            size_t saved = current;
            advance();

            bool isArrayDeclaration = check(TokenType::LEFT_BRACE);
            bool isSimpleAssignment = check(TokenType::ASSIGN);
            bool isIndexAssignment = check(TokenType::LEFT_SQUARE);

            current = saved;

            if (isArrayDeclaration) {
                return parseArrayDeclaration();
            } else if (isSimpleAssignment) {
                size_t saved2 = current;
                advance();
                advance();

                bool isArrayLiteralAssignment = check(TokenType::LEFT_SQUARE);
                current = saved2;

                if (isArrayLiteralAssignment) {
                    return parseArrayDeclaration();
                } else {
                    return parseAssignmentStatement();
                }
            } else if (isIndexAssignment) {
                return parseAssignmentStatement();
            }
        }
        return parseExpressionStatement();
    }


    StatementPtr parseVariableDeclaration() {
        TypePtr type = parseType();
        token name = consume(TokenType::IDENTIFIER, "Expected variable name");

        ExpressionPtr initializer = nullptr;
        if (match(TokenType::ASSIGN)) {
            initializer = parseExpression();
        }

        consume(TokenType::SEMICOLON, "Expected ';'");
        return std::make_unique<VariableDeclaration>(std::move(type), name.value, std::move(initializer));
    }

    StatementPtr parseAssignmentStatement() {
        token name = consume(TokenType::IDENTIFIER, "Expected variable name");

        ExpressionPtr index = nullptr;
        if (match(TokenType::LEFT_SQUARE)) {
            index = parseExpression();
            consume(TokenType::RIGHT_SQUARE, "Expected ']'");
        }

        consume(TokenType::ASSIGN, "Expected '='");
        ExpressionPtr value = parseExpression();
        consume(TokenType::SEMICOLON, "Expected ';'");

        return std::make_unique<AssignmentStatement>(name.value, std::move(value), std::move(index));
    }

    StatementPtr parseIfStatement() {
        consume(TokenType::IF, "Expected 'if'");
        ExpressionPtr condition = parseExpression();

        StatementPtr thenBranch = parseStatement();
        StatementPtr elseBranch = nullptr;

        if (match(TokenType::ELSE)) {
            elseBranch = parseStatement();
        }

        return std::make_unique<IfStatement>(std::move(condition), std::move(thenBranch), std::move(elseBranch));
    }

    StatementPtr parseWhileStatement() {
        consume(TokenType::WHILE, "Expected 'while'");
        ExpressionPtr condition = parseExpression();
        StatementPtr body = parseStatement();

        return std::make_unique<WhileStatement>(std::move(condition), std::move(body));
    }

    StatementPtr parseForStatement() {
        consume(TokenType::FOR, "Expected 'for'");

        StatementPtr init = nullptr;
        if (check(TokenType::INT_TYPE) || check(TokenType::STRING_TYPE) || check(TokenType::BOOL_TYPE)) {
            init = parseVariableDeclaration();
        } else {
            token name = consume(TokenType::IDENTIFIER, "Expected variable name");
            consume(TokenType::ASSIGN, "Expected '='");
            ExpressionPtr value = parseExpression();
            consume(TokenType::SEMICOLON, "Expected ';'");
            init = std::make_unique<AssignmentStatement>(name.value, std::move(value));
        }

        ExpressionPtr condition = parseExpression();
        consume(TokenType::SEMICOLON, "Expected ';'");

        ExpressionPtr update = parseExpression();

        StatementPtr body = parseStatement();

        return std::make_unique<ForStatement>(std::move(init), std::move(condition), std::move(update), std::move(body));
    }

    StatementPtr parseReturnStatement() {
        consume(TokenType::RETURN, "Expected 'return'");

        ExpressionPtr value = nullptr;
        if (!check(TokenType::SEMICOLON)) {
            value = parseExpression();
        }

        consume(TokenType::SEMICOLON, "Expected ';'");
        return std::make_unique<ReturnStatement>(std::move(value));
    }

    StatementPtr parseExpressionStatement() {
        ExpressionPtr expr = parseExpression();
        consume(TokenType::SEMICOLON, "Expected ';'");
        return std::make_unique<ExpressionStatement>(std::move(expr));
    }

    // Expression parsing with proper precedence
    ExpressionPtr parseExpression() {
        return parseLogicalOr();
    }

    ExpressionPtr parseLogicalOr() {
        ExpressionPtr expr = parseLogicalAnd();

        while (match(TokenType::LOGICAL_OR)) {
            ExpressionPtr right = parseLogicalAnd();
            expr = std::make_unique<BinaryExpression>(std::move(expr), BinaryExpression::OR, std::move(right));
        }

        return expr;
    }

    ExpressionPtr parseLogicalAnd() {
        ExpressionPtr expr = parseEquality();

        while (match(TokenType::LOGICAL_AND)) {
            ExpressionPtr right = parseEquality();
            expr = std::make_unique<BinaryExpression>(std::move(expr), BinaryExpression::AND, std::move(right));
        }

        return expr;
    }

    ExpressionPtr parseEquality() {
        ExpressionPtr expr = parseComparison();

        while (true) {
            if (match(TokenType::EQUAL)) {
                ExpressionPtr right = parseComparison();
                expr = std::make_unique<BinaryExpression>(std::move(expr), BinaryExpression::EQ, std::move(right));
            } else if (match(TokenType::NOT_EQUAL)) {
                ExpressionPtr right = parseComparison();
                expr = std::make_unique<BinaryExpression>(std::move(expr), BinaryExpression::NE, std::move(right));
            } else {
                break;
            }
        }

        return expr;
    }

    ExpressionPtr parseComparison() {
        ExpressionPtr expr = parseAddition();

        while (true) {
            if (match(TokenType::LESS_THAN)) {
                ExpressionPtr right = parseAddition();
                expr = std::make_unique<BinaryExpression>(std::move(expr), BinaryExpression::LT, std::move(right));
            } else if (match(TokenType::GREATER_THAN)) {
                ExpressionPtr right = parseAddition();
                expr = std::make_unique<BinaryExpression>(std::move(expr), BinaryExpression::GT, std::move(right));
            } else if (match(TokenType::LESS_EQUAL)) {
                ExpressionPtr right = parseAddition();
                expr = std::make_unique<BinaryExpression>(std::move(expr), BinaryExpression::LE, std::move(right));
            } else if (match(TokenType::GREATER_EQUAL)) {
                ExpressionPtr right = parseAddition();
                expr = std::make_unique<BinaryExpression>(std::move(expr), BinaryExpression::GE, std::move(right));
            } else {
                break;
            }
        }

        return expr;
    }

    ExpressionPtr parseAddition() {
        ExpressionPtr expr = parseMultiplication();

        while (true) {
            if (match(TokenType::PLUS)) {
                ExpressionPtr right = parseMultiplication();
                expr = std::make_unique<BinaryExpression>(std::move(expr), BinaryExpression::ADD, std::move(right));
            } else if (match(TokenType::MINUS)) {
                ExpressionPtr right = parseMultiplication();
                expr = std::make_unique<BinaryExpression>(std::move(expr), BinaryExpression::SUB, std::move(right));
            } else {
                break;
            }
        }

        return expr;
    }

    ExpressionPtr parseMultiplication() {
        ExpressionPtr expr = parseUnary();

        while (true) {
            if (match(TokenType::MULTIPLY)) {
                ExpressionPtr right = parseUnary();
                expr = std::make_unique<BinaryExpression>(std::move(expr), BinaryExpression::MUL, std::move(right));
            } else if (match(TokenType::DIVIDE)) {
                ExpressionPtr right = parseUnary();
                expr = std::make_unique<BinaryExpression>(std::move(expr), BinaryExpression::DIV, std::move(right));
            } else {
                break;
            }
        }

        return expr;
    }

    ExpressionPtr parseUnary() {
        if (match(TokenType::LOGICAL_NOT)) {
            ExpressionPtr operand = parseUnary();
            return std::make_unique<UnaryExpression>(UnaryExpression::NOT, std::move(operand));
        }

        if (match(TokenType::MINUS)) {
            ExpressionPtr operand = parseUnary();
            return std::make_unique<UnaryExpression>(UnaryExpression::MINUS, std::move(operand));
        }

        if (match(TokenType::PLUS)) {
            ExpressionPtr operand = parseUnary();
            return std::make_unique<UnaryExpression>(UnaryExpression::PLUS, std::move(operand));
        }

        return parsePostfix();
    }

    ExpressionPtr parsePostfix() {
        ExpressionPtr expr = parsePrimary();

        while (true) {
            if (match(TokenType::LEFT_SQUARE)) {
                ExpressionPtr index = parseExpression();
                consume(TokenType::RIGHT_SQUARE, "Expected ']'");
                expr = std::make_unique<ArrayAccess>(std::move(expr), std::move(index));
            } else if (match(TokenType::LEFT_PAREN)) {
                if (auto identifier = dynamic_cast<Identifier*>(expr.get())) {
                    std::string funcName = identifier->name;
                    delete expr.release(); // Release ownership

                    std::vector<ExpressionPtr> arguments;
                    if (!check(TokenType::RIGHT_PAREN)) {
                        do {
                            arguments.push_back(parseExpression());
                        } while (match(TokenType::COMMA));
                    }
                    consume(TokenType::RIGHT_PAREN, "Expected ')'");
                    expr = std::make_unique<FunctionCall>(funcName, std::move(arguments));
                } else {
                    std::cerr << "Invalid function call" << std::endl;
                    std::exit(1);
                }
            } else if (match(TokenType::INCREMENT)) {
                expr = std::make_unique<UnaryExpression>(UnaryExpression::POST_INCREMENT, std::move(expr));
            } else if (match(TokenType::DECREMENT)) {
                expr = std::make_unique<UnaryExpression>(UnaryExpression::POST_DECREMENT, std::move(expr));
            } else {
                break;
            }
        }

        return expr;
    }

    ExpressionPtr parsePrimary() {
        if (match(TokenType::TRUE)) {
            return std::make_unique<BooleanLiteral>(true);
        }

        if (match(TokenType::FALSE)) {
            return std::make_unique<BooleanLiteral>(false);
        }

        if (match(TokenType::NUMBER)) {
            int value = std::stoi(tokens[current - 1].value);
            return std::make_unique<IntegerLiteral>(value);
        }

        if (match(TokenType::STRING)) {
            return std::make_unique<StringLiteral>(tokens[current - 1].value);
        }

        if (match(TokenType::IDENTIFIER)) {
            return std::make_unique<Identifier>(tokens[current - 1].value);
        }

        if (match(TokenType::LEFT_SQUARE)) {
            // Array literal
            std::vector<ExpressionPtr> elements;
            if (!check(TokenType::RIGHT_SQUARE)) {
                do {
                    elements.push_back(parseExpression());
                } while (match(TokenType::COMMA));
            }
            consume(TokenType::RIGHT_SQUARE, "Expected ']'");
            return std::make_unique<ArrayLiteral>(std::move(elements));
        }

        if (match(TokenType::LEFT_PAREN)) {
            ExpressionPtr expr = parseExpression();
            consume(TokenType::RIGHT_PAREN, "Expected ')'");
            return expr;
        }

        std::cerr << "Expected expression at line " << peek().position.line << std::endl;
        std::exit(1);
    }
};

#endif
