#pragma once
#include <string>
#include <unordered_map>
#include <vector>

#include "tokens.hpp"

struct BuiltinSignature{
    TokenType returnType;
    std::vector<TokenType> parameterTypes;  // parameter types in call order
};

inline const std::unordered_map<std::string, std::vector<BuiltinSignature>> builtInFunction{
    {"get", {
        {TokenType::INT, {}},  // default when no type is expected
        {TokenType::FLT, {}},
        {TokenType::CH, {}},
    }},

    {"print", {
        {TokenType::VOID, {TokenType::INT}},
        {TokenType::VOID, {TokenType::CH}},
        {TokenType::VOID, {TokenType::FLT}},
        {TokenType::VOID, {TokenType::STRING}},
    }},

    {"max", {
        {TokenType::INT, {TokenType::INT, TokenType::INT}},
        {TokenType::FLT, {TokenType::FLT, TokenType::FLT}},
    }},

    {"min", {
        {TokenType::INT, {TokenType::INT, TokenType::INT}},
        {TokenType::FLT, {TokenType::FLT, TokenType::FLT}},
    }},
};

// We are maintaining all the allowed signatures of inbuilt functions