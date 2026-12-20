#include<bits/stdc++.h>
#include<fstream>
#include<sstream>
#include<optional>

enum class TokenType{
    RETURN,
    INT_LIT,
    FLOAT_LIT,
    CHAR_LIT,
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
    EQUALITY,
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
    SEMI
};

struct Token {
    TokenType type;
    std::optional<std::string> value;
};

class Lexer {
private:
    std::vector<Token> tokens;
public:
    Lexer(){
        std::cout << "I am a lexer 21" << std::endl;
    }
    
    Lexer(const std::string& source){    
        tokenize(source);
    }
    
    void assignToken(const std::string& s){
        Token t;
        t.value = s;

        // Handle the string   
        if(std::isalpha(s[0])){

        }

        // Handle the decimal value


        // Handle error if the value is too large


        // Handle error if multiple decimal


    }

    void tokenize(const std::string& source){
        int n = source.size();

        for(int i = 0; i<n; ){
            while(i<n && source[i] == ' ') i++;  // remove spaces

            int j = i;
            while(j<n && source[j] != ' ') j++;

            std::string substring = source.substr(i, j-i);

            assignToken(substring);

            i = j;
        }
    }
};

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
        
    Lexer l = Lexer(source);

    return EXIT_SUCCESS;
}
