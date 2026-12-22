#pragma once
#include<bits/stdc++.h>
#include<optional>
#include<memory>

#include "tokens.hpp"

struct Unit{  // a literal or variable, just one thing, smallest unit
    Token token;

    Unit(const Token& token) : token(token) {}
};

struct Assignment{
    Token target;
    std::unique_ptr<Expression> value;
    
    Assignment(const Token& token, std::unique_ptr<Expression> exp) : target(token), value(std::move(exp)) {}
};

struct Expression{
    Token token;

    std::unique_ptr<Expression> left;
    std::unique_ptr<Expression> right;

    explicit Expression(const Token& token) : token(token) {}  // explicit let C++ to directly take the reference without converting
};

struct Statement{

};

struct ReturnStatement{
    
};

struct Literal{
    static bool matches(TokenType type){
        return type == TokenType::INT_LIT || type == TokenType::FLOAT_LIT ||
               type == TokenType::CHAR_LIT || type == TokenType::STRING_LIT;
    }
};

struct BinaryOperator{
    static bool matches(TokenType type){
        return type == TokenType::ADD_OPERATOR || type == TokenType::SUB_OPERATOR ||
               type == TokenType::MUL_OPERATOR || type == TokenType::DIV_OPERATOR;
    }
};

struct UnaryOperator{

};

