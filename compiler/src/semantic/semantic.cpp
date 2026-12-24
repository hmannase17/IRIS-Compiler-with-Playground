// Produces annotated syntax tree
#pragma once
#include<bits/stdc++.h>
#include<iostream>

#include "tokens.hpp"
#include "abstract.hpp"
#include "error.hpp"
#include "symbol.hpp"
#include "builtIn.hpp"

class SemanticAnalyzer{
public:
void analyzeProgram(const Program& program, SymbolTable& st){
    for(const auto& func : program.functions){
        const auto& name = func.name.value.value();
        if(builtInFunction.find(name) != builtInFunction.end())
        throw CompileError("Cannot define a function with the built-in name " + name, func.name.line);
    }
    
    st.fillFunctionTable(program);  // store at once all the funcitons
    
    // check each function
    for(const auto& func: program.functions) checkFunction(func, st);
}

void checkFunction(const Function& function, SymbolTable& st){  // checks the definition
    // check the function by entering it's scope and validating return type, parameters and all
    int scope = st.enterScope();
    
    for(const auto& p : function.parameters){
        checkVariableDeclaration(p.name, p.type, st);
        st.declareVariable(p.name.value.value(), p.type.type, p.name.line);
    }
    
    checkBlock(function.body, function.returnType, st);
    
    st.leaveScope(scope);
    
    if(function.returnType.type != TokenType::VOID && !checkReturnPaths(function.body)){
        throw CompileError("Function " + function.name.value.value() + " may reach the end without returning a value", function.name.line);
    }
}

void checkVariableDeclaration(const Token& nameToken, const Token& typeToken, const SymbolTable& st){
    const auto& name = nameToken.value.value();

    if(typeToken.type == TokenType::VOID) 
        throw CompileError("Variable or parameter " + name + " cannot have type VOID", nameToken.line);
    
    if(st.findFunction(name) || builtInFunction.find(name) != builtInFunction.end())
        throw CompileError("Variable or parameter " + name + " conflicts with a function name", nameToken.line);
}

void checkBlock(const Block& block, const Token& returnType, SymbolTable& st, bool inLoop = false){
    for(const auto& stmt : block.statements) checkStatement(*stmt, returnType, st, inLoop);
}

void checkStatement(const Statement& stmt, const Token& returnType, SymbolTable& st, bool inLoop = false){
    // check return type, use dynamic cast to get to know does it points to ReturnStatement or not, else nullptr
    if(auto ret = dynamic_cast<const ReturnStatement*>(&stmt)) checkReturn(*ret, returnType, st);
    else if(auto dec = dynamic_cast<const Declaration*>(&stmt)) checkDeclaration(*dec, st);
    else if(auto ass = dynamic_cast<const Assignment*>(&stmt)) checkAssignment(*ass, st);
        else if(auto expStmt = dynamic_cast<const ExpressionStatement*>(&stmt)) checkExpressionStatement(*expStmt, st);
        else if(auto ifStmt = dynamic_cast<const IfStatement*>(&stmt)) checkIf(*ifStmt, returnType, st, inLoop);
        else if(auto whileStmt = dynamic_cast<const WhileStatement*>(&stmt)) checkWhile(*whileStmt, returnType, st);
        else if(auto forStmt = dynamic_cast<const ForStatement*>(&stmt)) checkFor(*forStmt, returnType, st);
        else if(auto fromStmt = dynamic_cast<const FromStatement*>(&stmt)) checkFrom(*fromStmt, returnType, st);
        else if(auto update = dynamic_cast<const UpdateStatement*>(&stmt)) checkUpdate(*update, st);
        else if(auto control = dynamic_cast<const LoopControlStatement*>(&stmt)) checkLoopControl(*control, inLoop);
        else throw CompileError("Unsupported statement", returnType.line);
    }

    void checkReturn(const ReturnStatement& ret, const Token& returnType, SymbolTable& st){
        TokenType type = checkExpression(ret.value, st);
        if(returnType.type != type) throw CompileError("Expected same return type as the function return type", ret.token.line);
    }

    void checkDeclaration(const Declaration& dec, SymbolTable& st){
        checkVariableDeclaration(dec.target, dec.type, st);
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

    void checkExpressionStatement(const ExpressionStatement& stmt, SymbolTable& st){
        checkExpression(stmt.value, st);  // it's return value is not needed
    }
    
    // Most tricky and important function
    TokenType checkExpression(const std::unique_ptr<Expression>& exp, SymbolTable& st){
        // Check for two cases, literal and variable (Function name or Variable Name)
        
        const Token& token = exp->token;
        if(auto it = literals.find(token.type); it != literals.end()) return it->second;
        
        // tells how the name is used, as a function or variable
        // check before because the built-in also carries type variable
        if(auto call = dynamic_cast<const CallExpression*>(exp.get())) return checkCall(*call, st);

        if(token.type == TokenType::VARIABLE){
            const auto& name = token.value.value();  // look for variable in the symbol table
            if(const auto* variable = st.findVariable(name)) return variable->type;
            throw CompileError("Undeclared variable: " + name, token.line);
        }

        if(token.type == TokenType::OR_OPERATOR || token.type == TokenType::XOR_OPERATOR
            || token.type == TokenType::AND_OPERATOR || token.type == TokenType::NAND_OPERATOR){ // Logical operators
                return checkLogicalExpression(*exp, st);  // must be int
        }
        else if(token.type == TokenType::NOT_OPERATOR){
            if(checkExpression(exp->right, st) != TokenType::INT) throw CompileError("NOT requires an INT operand", token.line);
            return TokenType::INT;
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
    
    TokenType checkCall(const CallExpression& exp, SymbolTable& st){
        const Token& token = exp.token;
        const auto& name = token.value.value();
        auto it = builtInFunction.find(name);   // check the function is builtIn or not

        if(it != end(builtInFunction)) return checkBuiltinCall(exp, it->second, st);

        // this is not a builtIn function
        auto func = st.findFunction(name);
        if(!func) throw CompileError("Function is not defined properly" , token.line);

        // Check whether call arguments are same as that in the symbol table
        // User-defined functions can have only one signature
        std::vector<TokenType> argumentTypes;
        argumentTypes.reserve(exp.arguments.size());
        for(const auto& argument : exp.arguments) argumentTypes.push_back(checkExpression(argument, st));  // crucial, checkExpression() tells the type

        const auto& parameters = func->ptr->parameters;

        if(argumentTypes.size() != parameters.size()) throw CompileError("Wrong number of arguments for " + name, token.line);

        for(std::size_t i = 0; i<parameters.size(); i++){
            if(parameters[i].type.type != argumentTypes[i]) throw CompileError("Wrong type for argument " + std::to_string(i + 1) + " of " + name, token.line);
        }
    
        // just return the returnType, checkExpresion will handle the matching of return type
        return func->ptr->returnType.type;
    }

    TokenType checkBuiltinCall(const CallExpression& exp, const std::vector<BuiltinSignature>& signatures, SymbolTable& st){ // returns the matched signature type
        // if builtIn match the allowed return type and signature
        std::vector<TokenType> argumentTypes;
        argumentTypes.reserve(exp.arguments.size());
        for(const auto& argument : exp.arguments) argumentTypes.push_back(checkExpression(argument, st));  // crucial, checkExpression() tells the type
        
        // match the order of parameters as well, match signature
        for(const auto& signature : signatures)
        if(signature.parameterTypes == argumentTypes) return signature.returnType;  // found a match
        
        throw CompileError("Wrong signature for the built-in function " + exp.token.value.value() , exp.token.line);
    }

    TokenType checkLogicalExpression(const Expression& exp, SymbolTable& st){
        // Both operands must be int
        TokenType leftType = checkExpression(exp.left, st);
        TokenType rightType = checkExpression(exp.right, st);

        if(leftType != TokenType::INT || rightType != TokenType::INT) throw CompileError("Logical operations require both operands to be INT", exp.token.line);
        return TokenType::INT;
    }
    
    void checkCondition(const std::unique_ptr<Expression>& condition, SymbolTable& st){
        if(checkExpression(condition, st) != TokenType::INT) throw CompileError("Condition must have type INT", condition->token.line);
    }
    
    void checkScopedBlock(const Block& block, const Token& returnType, SymbolTable& st, bool inLoop = false){
        int scope = st.enterScope();
        try {
            checkBlock(block, returnType, st, inLoop);
        }
        // catch(const CompileError&){  // only handles CompileError
        catch(...){  // this handles any type or error
            st.leaveScope(scope);
            throw;  // passes error above
        }
        st.leaveScope(scope);
    }
    
    void checkIf(const IfStatement& stmt, const Token& returnType, SymbolTable& st, bool inLoop = false){
        for(auto& branch: stmt.branches){
            checkCondition(branch.condition, st);
            checkScopedBlock(branch.body, returnType, st, inLoop);
        }
        if(stmt.elseBody) checkScopedBlock(*stmt.elseBody, returnType, st, inLoop);
    }
    
    void checkWhile(const WhileStatement& stmt, const Token& returnType, SymbolTable& st){
        checkCondition(stmt.condition, st);
        checkScopedBlock(stmt.body, returnType, st, true);
    }

    // Unary ++ or --
    void checkUpdate(const UpdateStatement& stmt, SymbolTable& st){
        const auto& name = stmt.target.value.value();
        const auto* variable = st.findVariable(name);
        if(!variable) throw CompileError("Undeclared variable: " + name, stmt.target.line);

        if(variable->type != TokenType::INT && variable->type != TokenType::FLT)
            throw CompileError("Update requires a variable of type INT or FLT", stmt.op.line);
    }

    void checkLoopControl(const LoopControlStatement& stmt, bool inLoop){
        if(!inLoop)
            throw CompileError(std::string(tokenTypeName(stmt.token.type)) + " is only allowed inside a loop", stmt.token.line);
    }

    void checkFor(const ForStatement& stmt, const Token& returnType, SymbolTable& st){
        int scope = st.enterScope();
        try {
            checkStatement(*stmt.initializer, returnType, st);
            checkCondition(stmt.condition, st);
            checkStatement(*stmt.update, returnType, st);
            checkScopedBlock(stmt.body, returnType, st, true);
        }
        catch(...){
            st.leaveScope(scope);
            throw;
        }
        st.leaveScope(scope);
    }

    void checkFrom(const FromStatement& stmt, const Token& returnType, SymbolTable& st){
        int scope = st.enterScope();
        try {
            if(stmt.initializer->type.type != TokenType::INT)
                throw CompileError("FROM requires an INT variable", stmt.initializer->target.line);
            checkDeclaration(*stmt.initializer, st);

            if(checkExpression(stmt.end, st) != TokenType::INT)
                throw CompileError("TO requires an INT expression", stmt.end->token.line);

            if(checkExpression(stmt.step, st) != TokenType::INT)
                throw CompileError("STEP requires an INT expression", stmt.step->token.line);

            checkScopedBlock(stmt.body, returnType, st, true);
        }
        catch(...){
            st.leaveScope(scope);
            throw;
        }
        st.leaveScope(scope);
    }
    
    // checks whether the ending returns anything or not
    bool checkReturnPaths(const Block& block) const{
        // Loops may run zero times, so a return inside a loop does not guarantee a return.
        for(const auto& stmt : block.statements){
            if(dynamic_cast<const ReturnStatement*>(stmt.get())) return true;

            if(const auto* conditional = dynamic_cast<const IfStatement*>(stmt.get());
               conditional && conditional->elseBody && checkReturnPaths(*conditional->elseBody)){
                if(std::all_of(conditional->branches.begin(), conditional->branches.end(),
                               [this](const IfBranch& branch){ return checkReturnPaths(branch.body); })){
                    return true;
                }
            }
        }

        return false;
    }
};