#pragma once
#include<bits/stdc++.h>
#include<iostream>

#include "tokens.hpp"
#include "ast.hpp"

struct functionSignature {
    const Function* ptr;   // this will point to the node directly to avoid duplication of the same thing
};

struct variableNode {
    int scope_number;
    TokenType type;
    int line;
};

class SymbolTable{
private:
    std::unordered_map<std::string, functionSignature> functionTable;
    std::unordered_map<std::string, std::vector<variableNode>> identifierTable;  // but only store variables, not literals
    // vector is there to support shadowing

    std::unordered_map<int, std::vector<std::string>> scopeToNode;  // to remove the scope wise variable
    int currentScope = 0;

public:

void fillFunctionTable(const Program& program){
        // traverse the AST and if you come accross the function node
        // map it's name to the node itself

    }

    const functionSignature* findFunction(const std::string& name) const{

    }

    void enterScope(){
        // increase scope

    }

    void leaveScope(int scope){
        // identifier table need to be updated dynamically
        // remove the last entries to this scope

    }

    const variableNode* findVariable(const std::string& name) const{

    }

    void declareVariable(std::string name, TokenType type, int line){
        
    }
};