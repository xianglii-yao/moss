#include <iostream>
#include <fstream>
#include "parser.h"

using namespace std;

int main (int argc, char ** argv) {
    cout<< argc << "\n";
    if (argc < 2) {
        cout << "Error: no files supplied" << endl;
        return 1;
    }
    cout << "found " << argv[1] << ":\n";

    ifstream file(argv[1]);
    if (!file.is_open()) {
        cout << "Error: could not open file" << endl;
        return 1;
    }

    string source_code;
    string line;
    while (getline(file, line)) {
        source_code += line + "\n";
    }

    try {
            // Tokenize
            lexer lex(source_code);
            std::vector<token> tokens = lex.tokenize();

            std::cout << "=== TOKENS ===" << std::endl;
            for (const auto& tok : tokens) {
                std::cout << lexer::tokenTypeToString(tok.type)
                          << " (" << tok.position.line << ":" << tok.position.column << ") "
                          << " \"" << tok.value << "\"" << std::endl;
            }

            // Parse
            Parser parser(tokens);
            auto program = parser.parse();

            std::cout << "\n=== AST ===" << std::endl;
            std::cout << program->toString() << std::endl;

            std::cout << "\n=== PARSING SUCCESSFUL ===" << std::endl;

        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << std::endl;
            return 1;
        }

    return 0;
}
