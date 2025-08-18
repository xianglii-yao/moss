#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdlib>
#include "parser.h"
#include "codegen.h"

using namespace std;

struct CompilerOptions {
    bool showTokens = false;
    bool showAST = false;
    bool showIR = false;
    bool generateBinary = true;
    bool verbose = false;
    bool help = false;
    string inputFile;
    string outputFile = "output";
    string irFile = "";
    string objFile = "";
};

void printUsage(const char* programName) {
    cout << "Moss Compiler (msc) - A compiler for the Moss programming language\n\n";
    cout << "Usage: " << programName << " [options] <input_file>\n\n";
    cout << "Options:\n";
    cout << "  -h, --help          Show this help message\n";
    cout << "  -t, --tokens        Show tokenization output\n";
    cout << "  -p, --parse         Show parsed AST tree\n";
    cout << "  -i, --ir            Show LLVM IR output\n";
    cout << "  -o <file>           Specify output executable name (default: output)\n";
    cout << "  --ir-file <file>    Save LLVM IR to specified file\n";
    cout << "  --obj-file <file>   Save object file to specified file\n";
    cout << "  --no-binary         Don't generate binary executable\n";
    cout << "  -v, --verbose       Enable verbose output\n";
    cout << "\n";
    cout << "Examples:\n";
    cout << "  " << programName << " program.ms                    # Compile to executable\n";
    cout << "  " << programName << " -t -p program.ms              # Show tokens and AST\n";
    cout << "  " << programName << " -i --ir-file prog.ll program.ms  # Show IR and save to file\n";
    cout << "  " << programName << " -o myprogram program.ms       # Output to 'myprogram'\n";
    cout << "  " << programName << " --no-binary -i program.ms    # Only generate and show IR\n";
}

CompilerOptions parseArguments(int argc, char* argv[]) {
    CompilerOptions options;

    for (int i = 1; i < argc; i++) {
        string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            options.help = true;
        }
        else if (arg == "-t" || arg == "--tokens") {
            options.showTokens = true;
        }
        else if (arg == "-p" || arg == "--parse") {
            options.showAST = true;
        }
        else if (arg == "-i" || arg == "--ir") {
            options.showIR = true;
        }
        else if (arg == "-v" || arg == "--verbose") {
            options.verbose = true;
        }
        else if (arg == "--no-binary") {
            options.generateBinary = false;
        }
        else if (arg == "-o") {
            if (i + 1 < argc) {
                options.outputFile = argv[++i];
            } else {
                cerr << "Error: -o requires an argument\n";
                exit(1);
            }
        }
        else if (arg == "--ir-file") {
            if (i + 1 < argc) {
                options.irFile = argv[++i];
            } else {
                cerr << "Error: --ir-file requires an argument\n";
                exit(1);
            }
        }
        else if (arg == "--obj-file") {
            if (i + 1 < argc) {
                options.objFile = argv[++i];
            } else {
                cerr << "Error: --obj-file requires an argument\n";
                exit(1);
            }
        }
        else if (!arg.empty() && arg[0] == '-') {
                    cerr << "Error: Unknown option: " << arg << "\n";
                    cerr << "Use -h or --help for usage information\n";
                    exit(1);
                }
        else {
            // This should be the input file
            if (options.inputFile.empty()) {
                options.inputFile = arg;
            } else {
                cerr << "Error: Multiple input files specified\n";
                exit(1);
            }
        }
    }

    return options;
}

bool fileExists(const string& filename) {
    ifstream file(filename);
    return file.good();
}

string readFile(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Could not open file: " << filename << endl;
        exit(1);
    }

    string content;
    string line;
    while (getline(file, line)) {
        content += line + "\n";
    }
    file.close();
    return content;
}

int main(int argc, char* argv[]) {
    CompilerOptions options = parseArguments(argc, argv);

    if (options.help) {
        printUsage(argv[0]);
        return 0;
    }

    if (options.inputFile.empty()) {
        cerr << "Error: No input file specified\n";
        cerr << "Use -h or --help for usage information\n";
        return 1;
    }

    if (!fileExists(options.inputFile)) {
        cerr << "Error: Input file does not exist: " << options.inputFile << endl;
        return 1;
    }

    if (options.verbose) {
        cout << "Moss Compiler v1.0\n";
        cout << "Input file: " << options.inputFile << "\n";
        if (options.generateBinary) {
            cout << "Output file: " << options.outputFile << "\n";
        }
        cout << "\n";
    }

    string source_code = readFile(options.inputFile);

    // Tokenize
    if (options.verbose) cout << "=== TOKENIZING ===" << endl;
    lexer lex(source_code);
    std::vector<token> tokens = lex.tokenize();

    if (options.showTokens) {
        std::cout << "=== TOKENS ===" << std::endl;
        for (const auto& tok : tokens) {
            std::cout << lexer::tokenTypeToString(tok.type)
                      << " (" << tok.position.line << ":" << tok.position.column << ") "
                      << " \"" << tok.value << "\"" << std::endl;
        }
        std::cout << std::endl;
    }

    if (options.verbose) cout << "=== PARSING ===" << endl;
    Parser parser(tokens);
    auto program = parser.parse();

    if (!program) {
        std::cerr << "Error: Parsing failed" << std::endl;
        return 1;
    }

    if (options.showAST) {
        std::cout << "=== ABSTRACT SYNTAX TREE ===" << std::endl;
        std::cout << program->toString() << std::endl;
        std::cout << std::endl;
    }

    if (options.verbose) cout << "=== PARSING SUCCESSFUL ===" << std::endl;

    if (options.verbose) cout << "=== GENERATING LLVM IR ===" << std::endl;
    CodeGenerator codegen("moss_program");
    codegen.generateCode(program.get());

    if (options.showIR) {
        std::cout << "=== LLVM IR ===" << std::endl;
        codegen.printIR();
        std::cout << std::endl;
    }

    string irFileName = options.irFile.empty() ? options.outputFile + ".ll" : options.irFile;
    if (!options.irFile.empty() || options.generateBinary) {
        codegen.writeIRToFile(irFileName);
        if (options.verbose) {
            cout << "LLVM IR written to: " << irFileName << endl;
        }
    }

    if (options.generateBinary) {
        if (options.verbose) cout << "\n=== GENERATING BINARY ===" << endl;

        string compileCommand = "clang " + irFileName + " -o " + options.outputFile;
        if (options.verbose) {
            cout << "Running: " << compileCommand << endl;
        }

        int result = system(compileCommand.c_str());

        if (result == 0) {
            cout << "Compilation successful!" << endl;
            cout << "Executable: " << options.outputFile << endl;
            cout << "Run with: ./" << options.outputFile << endl;

            if (options.irFile.empty()) {
                remove(irFileName.c_str());
            }
        } else {
            cerr << "Error: Compilation failed" << endl;
            return 1;
        }
    }

    if (options.verbose) cout << "\n=== COMPILATION COMPLETE ===" << endl;

    return 0;
}
