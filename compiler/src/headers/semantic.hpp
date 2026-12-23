// Produces annotated syntax tree

#pragma once
#include<bits/stdc++.h>
#include<iostream>

#include "tokens.hpp"
#include "abstract.hpp"
#include "error.hpp"
#include "symbol.hpp"

class SemanticAnalyzer{
private:


public:
    void analyzeProgram(const Program& program, SymbolTable& st){
        st.fillFunctionTable(program);  // store at once all the funcitons

        // check each function
        for(const auto& func: program.functions) checkFunction(func, st);
    }

    void checkFunction(const Function& function, SymbolTable& st){
        // check the function by entering it's scope and validating return type, parameters and all
        int scope = st.enterScope();
        
        for(auto& p : function.parameters) st.declareVariable(p.name.value.value(), p.type.type, p.name.line);
        
        checkBlock(function.body, function.returnType, st);

        st.leaveScope(scope);
    }
    
    void checkBlock(const Block& block, const Token& returnType, SymbolTable& st){
        for(const auto& stmt : block.statements) checkStatement(*stmt, returnType, st);
    }

    void checkStatement(const Statement& stmt, const Token& returnType, SymbolTable& st){
        // check return type, use dynamic cast to get to know does it points to ReturnStatement or not, else nullptr
        if(auto ret = dynamic_cast<const ReturnStatement*>(&stmt)) checkReturn(*ret, returnType, st);
        else if(auto dec = dynamic_cast<const Declaration*>(&stmt)) checkDeclaration(*dec, st);
        else if(auto ass = dynamic_cast<const Assignment*>(&stmt)) checkAssignment(*ass, st);
        else throw CompileError("Statement checking is not implemented yet", returnType.line);
    }

    void checkReturn(const ReturnStatement& ret, const Token& returnType, SymbolTable& st){
        TokenType type = checkExpression(ret.value, st);
        if(returnType.type != type) throw CompileError("Expected same return type as the function return type", ret.token.line);
    }

    void checkDeclaration(const Declaration& dec, SymbolTable& st){
        if(dec.initializer){
            TokenType type = checkExpression(dec.initializer, st);
            if(dec.type.type != type) throw CompileError( "Initializer type does not match the variable's declared type", dec.target.line);
        }
        // update the symbol table, even if not initialized, we will assign a default value
        st.declareVariable(dec.target.value.value(), dec.type.type, dec.target.line);
    }

    void checkAssignment(const Assignment& ass, SymbolTable& st){
        auto name = ass.target.value.value();
        auto it = st.findVariable(name);

        // means the value does not exist and you are assigning it
        if(!it) throw CompileError("Variable is not declared " , ass.target.line);

        TokenType type = checkExpression(ass.value, st);
        if(it->type != type)
            throw CompileError("Assigned value does not match the variable's declared type", ass.target.line);
    }
    
    TokenType checkExpression(const std::unique_ptr<Expression>& exp, SymbolTable& st){
        const Token& token = exp->token;
        if(auto it = literals.find(token.type); it != literals.end()) return it->second;
        
        if(dynamic_cast<const CallExpression*>(exp.get()))   // before because the built-in also carries type variable
        throw CompileError("Function call checking is not implemented yet", token.line);
        
        if(token.type == TokenType::VARIABLE){
            const auto& name = token.value.value();  // look for variablein the symbol table
            if(const auto* variable = st.findVariable(name)) return variable->type;
            throw CompileError("Undeclared variable: " + name, token.line);
        }

        // Precedence is already built in the AST by parser, now at most two are there
        const bool comparison = BinaryOperator::matchesComparison(token.type);

        if(comparison || BinaryOperator::matchesSum(token.type) || BinaryOperator::matchesProduct(token.type)){
            TokenType leftType = checkExpression(exp->left, st);
            TokenType rightType = checkExpression(exp->right, st);

            const bool numeric = leftType == TokenType::INT || leftType == TokenType::FLT;
            if(leftType != rightType || (!numeric && !(comparison && leftType == TokenType::CH))){
                throw CompileError(comparison
                    ? "Comparison requires two operands of the same type: int, flt, or ch"
                    : "Arithmetic requires two operands of the same type: int or flt", token.line);
            }
            return comparison ? TokenType::INT : leftType;
        }
        throw CompileError("Unsupported expression", token.line);
    }
    
};