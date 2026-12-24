#pragma once
#include<iostream>
#include<bits/stdc++.h>
#include<fstream>
#include<sstream>
#include<optional>

enum class TokenType {
    RETURN,
    INT_LIT,
    FLOAT_LIT,
    CHAR_LIT,
    STRING_LIT,
    VARIABLE,
    SPECIAL,
    COMMA,
    LEFT_OPEN,
    RIGHT_OPEN,
    LEFT_CURLY,
    RIGHT_CURLY,
    DOUBLE_QUOTE,
    ADD_OPERATOR,
    SUB_OPERATOR,
    MUL_OPERATOR,
    DIV_OPERATOR,
    ASSIGN_OPERATOR,
    EQUALITY_OPERATOR,
    GREATER_OPERATOR,
    GREATER_EQUAL_OPERATOR,
    SMALLER_OPERATOR,
    SMALLER_EQUAL_OPERATOR,
    NOT_EQUAL_OPERATOR,
    NOT_OPERATOR,
    AND_OPERATOR,
    OR_OPERATOR,
    XOR_OPERATOR,
    NAND_OPERATOR,
    FUNCTION_ARROW,
    INCREMENT_OPERATOR,
    DECREMENT_OPERATOR,
    ADD_ASSIGN_OPERATOR,
    SUB_ASSIGN_OPERATOR,
    MUL_ASSIGN_OPERATOR,
    DIV_ASSIGN_OPERATOR,
    SEMI,

    PRINT,
    INT,
    CH,
    FLT,
    STRING,
    VOID,
    IF,
    ELSEIF,
    ELSE,
    WHILE,
    FOR,
    FROM,
    TO,
    STEP,
    GETOUT,
    SKIP,

    NEW_LINE,
    TAB
};

const std::unordered_map<TokenType, TokenType> literals{
    {TokenType::INT_LIT,    TokenType::INT},
    {TokenType::FLOAT_LIT,  TokenType::FLT},
    {TokenType::CHAR_LIT,   TokenType::CH},
    {TokenType::STRING_LIT, TokenType::STRING}
};

const std::unordered_map<std::string, TokenType> keywords{
    {"int",    TokenType::INT},
    {"ch",     TokenType::CH},
    {"flt",    TokenType::FLT},
    {"void",   TokenType::VOID},

    {"return", TokenType::RETURN},
    {"if",     TokenType::IF},
    {"elseif", TokenType::ELSEIF},
    {"else",   TokenType::ELSE},

    {"while",  TokenType::WHILE},
    {"for",    TokenType::FOR},
    {"from",   TokenType::FROM},
    {"to",     TokenType::TO},
    {"step",   TokenType::STEP},
    {"getout", TokenType::GETOUT},
    {"skip",   TokenType::SKIP},

    {"OR",     TokenType::OR_OPERATOR},
    {"AND",    TokenType::AND_OPERATOR},
    {"XOR",    TokenType::XOR_OPERATOR},
    {"NAND",   TokenType::NAND_OPERATOR},
    {"NOT",    TokenType::NOT_OPERATOR},
};

const std::unordered_map<char, TokenType> singleOperators{
    {'+', TokenType::ADD_OPERATOR},
    {'-', TokenType::SUB_OPERATOR},
    {'*', TokenType::MUL_OPERATOR},
    {'/', TokenType::DIV_OPERATOR},
    {'=', TokenType::ASSIGN_OPERATOR},
    {'<', TokenType::SMALLER_OPERATOR},
    {'>', TokenType::GREATER_OPERATOR},

    {'(', TokenType::LEFT_OPEN},
    {')', TokenType::RIGHT_OPEN},
    {'{', TokenType::LEFT_CURLY},
    {'}', TokenType::RIGHT_CURLY},
    {',', TokenType::COMMA},
    {';', TokenType::SEMI},
};

const std::unordered_map<std::string, TokenType> doubleOperators{
    {"++", TokenType::INCREMENT_OPERATOR},
    {"--", TokenType::DECREMENT_OPERATOR},
    {"+=", TokenType::ADD_ASSIGN_OPERATOR},
    {"-=", TokenType::SUB_ASSIGN_OPERATOR},
    {"*=", TokenType::MUL_ASSIGN_OPERATOR},
    {"/=", TokenType::DIV_ASSIGN_OPERATOR},
    {"==", TokenType::EQUALITY_OPERATOR},
    {"!=", TokenType::NOT_EQUAL_OPERATOR},
    {">=", TokenType::GREATER_EQUAL_OPERATOR},
    {"<=", TokenType::SMALLER_EQUAL_OPERATOR},
    {"->", TokenType::FUNCTION_ARROW},
};

std::string tokenTypeName(TokenType type) {
    switch (type) {
        case TokenType::INT_LIT:    return "INT_LIT";
        case TokenType::FLOAT_LIT:  return "FLOAT_LIT";
        case TokenType::CHAR_LIT:   return "CHAR_LIT";
        case TokenType::STRING_LIT: return "STRING_LIT";
        case TokenType::STRING:     return "STRING";
        case TokenType::VARIABLE:   return "VARIABLE";
        case TokenType::SPECIAL:    return "SPECIAL";

        case TokenType::COMMA:        return "COMMA";
        case TokenType::LEFT_OPEN:    return "LEFT_OPEN";
        case TokenType::RIGHT_OPEN:   return "RIGHT_OPEN";
        case TokenType::LEFT_CURLY:   return "LEFT_CURLY";
        case TokenType::RIGHT_CURLY:  return "RIGHT_CURLY";
        case TokenType::DOUBLE_QUOTE: return "DOUBLE_QUOTE";
        case TokenType::SEMI:         return "SEMI";

        case TokenType::ADD_OPERATOR:           return "ADD_OPERATOR";
        case TokenType::SUB_OPERATOR:           return "SUB_OPERATOR";
        case TokenType::MUL_OPERATOR:           return "MUL_OPERATOR";
        case TokenType::DIV_OPERATOR:           return "DIV_OPERATOR";
        case TokenType::ASSIGN_OPERATOR:        return "ASSIGN_OPERATOR";
        case TokenType::EQUALITY_OPERATOR:      return "EQUALITY_OPERATOR";
        case TokenType::GREATER_OPERATOR:       return "GREATER_OPERATOR";
        case TokenType::GREATER_EQUAL_OPERATOR: return "GREATER_EQUAL_OPERATOR";
        case TokenType::SMALLER_OPERATOR:       return "SMALLER_OPERATOR";
        case TokenType::SMALLER_EQUAL_OPERATOR: return "SMALLER_EQUAL_OPERATOR";
        case TokenType::NOT_EQUAL_OPERATOR:     return "NOT_EQUAL_OPERATOR";
        case TokenType::NOT_OPERATOR:           return "NOT_OPERATOR";
        case TokenType::AND_OPERATOR:           return "AND_OPERATOR";
        case TokenType::OR_OPERATOR:            return "OR_OPERATOR";
        case TokenType::XOR_OPERATOR:           return "XOR_OPERATOR";
        case TokenType::NAND_OPERATOR:          return "NAND_OPERATOR";
        case TokenType::FUNCTION_ARROW:         return "FUNCTION_ARROW";

        case TokenType::INCREMENT_OPERATOR:  return "INCREMENT_OPERATOR";
        case TokenType::DECREMENT_OPERATOR:  return "DECREMENT_OPERATOR";
        case TokenType::ADD_ASSIGN_OPERATOR: return "ADD_ASSIGN_OPERATOR";
        case TokenType::SUB_ASSIGN_OPERATOR: return "SUB_ASSIGN_OPERATOR";
        case TokenType::MUL_ASSIGN_OPERATOR: return "MUL_ASSIGN_OPERATOR";
        case TokenType::DIV_ASSIGN_OPERATOR: return "DIV_ASSIGN_OPERATOR";

        case TokenType::RETURN: return "RETURN";
        case TokenType::PRINT:  return "PRINT";
        case TokenType::INT:    return "INT";
        case TokenType::CH:     return "CH";
        case TokenType::FLT:    return "FLT";
        case TokenType::VOID:   return "VOID";

        case TokenType::IF:     return "IF";
        case TokenType::ELSEIF: return "ELSEIF";
        case TokenType::ELSE:   return "ELSE";

        case TokenType::WHILE:  return "WHILE";
        case TokenType::FOR:    return "FOR";
        case TokenType::FROM:   return "FROM";
        case TokenType::TO:     return "TO";
        case TokenType::STEP:   return "STEP";
        case TokenType::GETOUT: return "GETOUT";
        case TokenType::SKIP:   return "SKIP";

        case TokenType::NEW_LINE: return "NEW_LINE";
        case TokenType::TAB:      return "TAB";
    }

    return "UNKNOWN";
}
struct Token {
    TokenType type;
    int line;
    std::optional<std::string> value;

    Token(TokenType type, int currentLine, std::optional<std::string> value = std::nullopt){
        this->type = type;
        this->line = currentLine;
        this->value = value;   // will keep it epmty if nullopt
    }
};