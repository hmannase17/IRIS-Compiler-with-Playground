#pragma once
#include<bits/stdc++.h>

class CompileError : public std::runtime_error {  // extend class for custom line 
public:
    int line;
    CompileError(const std::string& message, int line) : std::runtime_error(message), line(line) {}

    void printError() const{
        std::cerr << "Error in Line: " << line << "  ";
        std::cerr << what() << std::endl;
    }
};
