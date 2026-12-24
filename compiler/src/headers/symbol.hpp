#pragma once
#include<bits/stdc++.h>
#include<iostream>

#include "tokens.hpp"
#include "abstract.hpp"
#include "error.hpp"

struct functionSignature {
    const Function* ptr;   // this will point to the node directly to avoid duplication of the same thing

    functionSignature(const Function* ptr): ptr(ptr) {}
};

struct variableNode {
    TokenType type;
    int scope_number;
    int line;
    std::optional<int> offset;

    variableNode(TokenType type, int scope, int line) : type(type), scope_number(scope), line(line) {}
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
        // traverse the AST and if you come accross the function node map it's name to the node itself
        // CRUCIAL: All the functions will be at the second level just below the program
        for(const auto& func: program.functions) declareFunction(func.name.value.value(), &func);
    }

    void declareFunction(std::string name, const Function* ptr){
        // duplicate, we do not allow nested functions
        if(const auto it = findFunction(name)) throw CompileError(name + " already declared before " , ptr->name.line);

        functionSignature f(ptr);

        functionTable.emplace(name, f);
    }

    const functionSignature* findFunction(const std::string& name) const{
        auto it = functionTable.find(name);
        if(it != end(functionTable)) return &it->second;
        return nullptr;
    }

    int enterScope(){
        return ++currentScope;
    }

    // identifier table need to be updated dynamically, remove the last entries to this scope
    void leaveScope(int scope){
        if(scope <= 0 || scope != currentScope) return;

        for(const auto& s : scopeToNode[scope]){
            auto it = identifierTable.find(s);
            if(it == end(identifierTable)) continue;

            auto& bindings = it->second;

            if(bindings.back().scope_number == scope) {
                if(bindings.size() == 1) identifierTable.erase(s);
                else bindings.pop_back();
            }
        }
        scopeToNode.erase(scope);
        currentScope--;
    }

    const variableNode* findVariable(const std::string& name) const{
        auto it = identifierTable.find(name);
        if(it == end(identifierTable)) return nullptr;

        return &it->second.back();  // latest value
    }

    void declareVariable(std::string name, TokenType type, int line, std::optional<int> offset = std::nullopt){
        if(const auto it = findVariable(name)){  // duplicate, check scope 
            if(it->scope_number == currentScope) throw CompileError(name + " already declared before " , line);
        }
        
        variableNode node(type, currentScope, line);
        node.offset = offset;
        identifierTable[name].push_back(node);
        scopeToNode[currentScope].push_back(name);
    }
};