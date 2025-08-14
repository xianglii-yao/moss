#include <iostream>
#include <fstream>
#include <sched.h>
#include "lexer.h"

using namespace std;

int main (int argc, char ** argv) {
    cout<< argc << "\n";
    if (argc < 2) {
        cout << "Error: no files supplied" << endl;
        return 1;
    }
    cout << "found" << argv[1] << ":\n";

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

    lexer lexer(source_code);

    std::vector<token> tokens = lexer.tokenize();

        std::cout << "Tokens:\n";
        std::cout << "-------\n";

        for (const auto& token : tokens) {
            std::cout << lexer::tokenTypeToString(token.type)
                      << " (" << token.position.line << ":" << token.position.column << ") "
                      << " \"" << token.value << "\"\n";
        }

    return 0;
}
