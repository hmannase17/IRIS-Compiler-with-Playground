#pragma once
#include<bits/stdc++.h>
#include<optional>
#include<memory>

#include "tokens.hpp"
struct Literal{
    static bool matches(TokenType type){
        return type == TokenType::INT_LIT || type == TokenType::FLOAT_LIT ||
               type == TokenType::CHAR_LIT || type == TokenType::STRING_LIT;
    }
};

struct Datatype{
    static bool matches(TokenType type){
        return type == TokenType::INT || type == TokenType::FLT ||
               type == TokenType::CH || type == TokenType::VOID;
    }
};

struct BinaryOperator{
    static constexpr bool matchesProduct(TokenType type){
        return type == TokenType::MUL_OPERATOR || type == TokenType::DIV_OPERATOR;
    }

    static constexpr bool matchesSum(TokenType type){
        return type == TokenType::ADD_OPERATOR || type == TokenType::SUB_OPERATOR;
    }

    static constexpr bool matchesComparison(TokenType type){
        return type == TokenType::EQUALITY_OPERATOR || type == TokenType::NOT_EQUAL_OPERATOR ||
               type == TokenType::SMALLER_OPERATOR || type == TokenType::SMALLER_EQUAL_OPERATOR ||
               type == TokenType::GREATER_OPERATOR || type == TokenType::GREATER_EQUAL_OPERATOR;
    }

    static constexpr bool matches(TokenType type){
        return matchesProduct(type) || matchesSum(type);
    }
};

struct UnaryOperator{
    static constexpr bool matchesPostfix(TokenType type){
        return type == TokenType::INCREMENT_OPERATOR || type == TokenType::DECREMENT_OPERATOR;
    }
};

struct Unit{  // a literal or variable, just one thing, smallest unit
    Token token;

    explicit Unit(const Token& token) : token(token) {}
};

struct Expression{
    Token token;
    std::optional<TokenType> resultType;  // resolved during semantic analysis
    
    std::unique_ptr<Expression> left;
    std::unique_ptr<Expression> right;
    
    explicit Expression(const Token& token) : token(token) {}  // explicit let C++ to directly take the reference without converting
    virtual ~Expression(){}  // destructor, virtual makes the children destructor run first
};

struct CallExpression : Expression {
    std::vector<std::unique_ptr<Expression>> arguments;

    explicit CallExpression(const Token& token) : Expression(token) {}
};

struct Statement{  
    virtual ~Statement(){} 
};

// Derived Structs of the Statement ---

struct Assignment : Statement{
    Token target;
    std::unique_ptr<Expression> value;
    TokenType op = TokenType::ASSIGN_OPERATOR;
    
    explicit Assignment(const Token& token, std::unique_ptr<Expression> exp) : target(token), value(std::move(exp)) {}
};

struct ReturnStatement : Statement{
    Token token;
    std::unique_ptr<Expression> value;

    explicit ReturnStatement(const Token& token, std::unique_ptr<Expression> value) : token(token), value(std::move(value)) {}
};

struct ExpressionStatement : Statement{
    std::unique_ptr<Expression> value;

    explicit ExpressionStatement(std::unique_ptr<Expression> exp) : value(std::move(exp)) {}
};

struct Declaration : Statement{
    Token type;
    Token target;
    std::unique_ptr<Expression> initializer;

    Declaration(const Token& type, const Token& target) : type(type), target(target) {}
};

struct UpdateStatement : Statement{
    Token target;
    Token op;

    UpdateStatement(const Token& target, const Token& op) : target(target), op(op) {}
};

struct LoopControlStatement : Statement{
    Token token;

    explicit LoopControlStatement(const Token& token) : token(token) {}
};

struct Block{
    std::vector<std::unique_ptr<Statement>> statements;
};

struct IfBranch{
    std::unique_ptr<Expression> condition;
    Block body;
};

struct IfStatement : Statement{
    std::vector<IfBranch> branches;
    std::optional<Block> elseBody;
};

struct WhileStatement : Statement{
    std::unique_ptr<Expression> condition;
    Block body;
};

struct ForStatement : Statement{
    std::unique_ptr<Statement> initializer;
    std::unique_ptr<Expression> condition;
    std::unique_ptr<Statement> update;
    Block body;
};

struct FromStatement : Statement{  // derived type of Statemenet
    std::unique_ptr<Declaration> initializer;
    std::unique_ptr<Expression> end;
    std::unique_ptr<Expression> step;
    Block body;
};

struct Parameter{
    Token type;
    Token name;

    Parameter(const Token& type, const Token& name) : type(type), name(name) {}
};

struct Function{
    Token name;
    Token returnType;
    std::vector<Parameter> parameters;
    Block body;

    Function(const Token& name, const Token& returnType) : name(name), returnType(returnType) {}
};

struct Program{
    std::vector<Function> functions;
};

