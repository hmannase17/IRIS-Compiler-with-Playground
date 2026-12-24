#include<bits/stdc++.h>
#include<fstream>
#include<sstream>
#include<optional>

#include "./headers/tokens.hpp"
#include "headers/error.hpp"
#include "headers/symbol.hpp"

#include "semantic/semantic.cpp"
#include "lexer/lexer.cpp"
#include "parser/parser.cpp"
#include "code_generator/code_generator.cpp"

int main(int argc, char* argv[]){
    std::string source;

    if(argc == 3 && std::string(argv[1]) == "-e") source = argv[2];
    else if(argc == 2 && std::string(argv[1]) != "-e"){
        std::ifstream file(argv[1]);
        if(!file){
            std::cerr << "Could not open " << argv[1] << std::endl;  // give your compiler name
            return EXIT_FAILURE;
        }

        std::ostringstream sourceStream;
        sourceStream << file.rdbuf();
        source = sourceStream.str();
        file.close();  // optional, as the file goes out of scope, it automatically gets closed
    }
    else {
        std::cerr << "Invalid Command, Try: hydro <file> or hydro -e <source_code>" << std::endl;  // give your compiler name
        return EXIT_FAILURE;
    }
    
    try {
        Lexer l = Lexer(source);

        const auto tokens = l.getTokens();
        Parser p(tokens);

        // Abstract Syntax Tree will be generated
        Program program = p.parseProgram();
        
        // Symbol table and read all the functions first
        SymbolTable st;
        
        // Fill the fucntion table inside the semantic analyzer
        // Now traverse the tree and keep updating the symbol table, it is dynamic 
        
        // Semantic, produces Annotated Syntax Tree
        SemanticAnalyzer semantic;
        semantic.analyzeProgram(program, st);

        // Code generation
        std::filesystem::create_directories("../output");
        std::ofstream output("../output/output.txt");
        if (!output.is_open()) throw CompileError("Unable to open output file", -1);

        CodeGenerator generator(output, st);
        generator.mapFrameLayout(program);  // make the function's frame layout for runtime
        generator.generateProgram(program);  // this will write in the output file

        // Code Optimization


        // handle the output file and delete just in case
    }
    catch(const CompileError& error){
        error.printError();
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
