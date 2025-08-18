# Moss Compiler

Implementation of lexer, parser and IR generator for custom language moss with help of llvm written in c++.

## Features

### Language Features
- **Function declarations** with optional return types
- **Variable declarations** with type inference
- **Control flow** (if/else, while loops, for loops)
- **Expression evaluation** with standard operators (+, -, *, /, ==, !=, <, >, etc.)
- **Homogeneous arrays** - `msg = ["hello", "world"];`
- **Heterogeneous arrays** - `arr {int, string} = ["hello", 5, "world"];`
- **Array indexing** and manipulation
- **Type system** supporting `int`, `string`, `bool`, and arrays
- **Return statements** with optional values

### Compiler Features
- **Lexical analysis** with comprehensive tokenization
- **Recursive descent parsing** with AST generation
- **LLVM IR code generation** for optimization and portability
- **Native binary compilation** via LLVM backend
- **Comprehensive error reporting** with line numbers
- **Multiple output formats** (tokens, AST, LLVM IR, executables)
- **Command-line interface** with various debugging options

## Compiler Architecture

### Overview
The Moss compiler follows a traditional multi-stage compilation pipeline:

```
Source Code → Lexer → Parser → Code Generator → LLVM → Native Binary
```

### Stage Details

#### 1. Lexical Analysis (`lexer.h`)
- **Input**: Moss source code (`.ms` files)
- **Output**: Stream of tokens
- **Features**:
  - Keyword recognition (`fn`, `if`, `while`, etc.)
  - Operator tokenization (`+`, `==`, `[]`, etc.)
  - String and numeric literal parsing
  - Comment handling (`//` and `/* */`)
  - Position tracking for error reporting

#### 2. Syntax Analysis (`parser.h`)
- **Input**: Token stream from lexer
- **Output**: Abstract Syntax Tree (AST)
- **Parsing Method**: Recursive descent
- **AST Nodes**:
  - `Program` - Root node containing functions
  - `FunctionDeclaration` - Function definitions
  - `Statement` - Variable declarations, assignments, control flow
  - `Expression` - Literals, binary operations, function calls
  - `Type` - Type information for variables and functions

#### 3. Code Generation (`codegen.h`)
- **Input**: AST from parser
- **Output**: LLVM IR (Intermediate Representation)
- **Features**:
  - Symbol table management
  - Type conversion (Moss types → LLVM types)
  - Control flow generation (basic blocks)
  - Function call handling
  - Array memory management
  - Optimization-ready IR generation

#### 4. LLVM Backend
- **Input**: LLVM IR from code generator
- **Output**: Native machine code
- **Process**:
  - LLVM optimization passes
  - Target-specific code generation
  - Object file creation
  - Linking with system libraries

### Key Components

#### Type System
```cpp
enum TypeKind {
    INT, STRING, BOOL, ARRAY, MIXED_ARRAY, VOID
};
```
- `int` - 32-bit signed integers
- `string` - UTF-8 string literals
- `bool` - Boolean values (true/false)
- `void` - No return value (functions)
- `array` - Homogeneous arrays of any type
- `mixed_array` - Heterogeneous arrays with explicit type specification

#### AST Structure
```cpp
Program
├── FunctionDeclaration[]
    ├── Parameters[]
    ├── ReturnType
    └── Block
        └── Statement[]
            ├── VariableDeclaration
            ├── AssignmentStatement
            ├── ExpressionStatement
            ├── IfStatement
            ├── WhileStatement
            ├── ForStatement
            └── ReturnStatement
```

#### Symbol Management
- **Scope-based** variable resolution
- **Type checking** during code generation
- **Memory allocation** via LLVM AllocaInst
- **Array indexing** with bounds checking

## Installation

### Download Pre-built Binary (Linux x64)
You can download the latest release here:

[![Download for Linux ](https://img.shields.io/badge/Download-Linux-blue?style=for-the-badge&logo=linux)](https://github.com/xianglii-yao/moss/releases/download/msc/moss-compiler.zip)
```bash
# Verify installation
msc -h
```

## Building from Source (windows/macos)


### Dependencies
- Latest version is prefered.
1. clang
2. c++ std lib
3. llvm c++ api
4. make or cmake

### Clone the Repository
```bash
git clone https://github.com/moss-lang/moss-compiler.git
cd moss-compiler
```

### Compile the Compiler
```bash
# Build using make
make

# Or build with specific LLVM version
make LLVM_VERSION=20

# Clean build
make clean && make
```

### Run Tests
```bash
# Test basic functionality
make test

# Test with example programs
./msc examples/hello.ms
./msc examples/array.ms
./msc examples/fibonacci.ms
```

## Compiler Usage

### Basic Compilation
```bash
# Compile and run
msc program.ms
./output

# Custom output name
msc -o myprogram program.ms
./myprogram
```

### Command-Line Options

#### Development and Debugging
```bash
# Show tokenization output
msc -t program.ms

# Show Abstract Syntax Tree
msc -p program.ms

# Show LLVM IR
msc -i program.ms

# Verbose output (show all stages)
msc -v program.ms

# Show tokens, AST, and IR
msc -t -p -i program.ms
```

#### Output Control
```bash
# Specify output executable name
msc -o myapp program.ms

# Save LLVM IR to file
msc --ir-file program.ll program.ms

# Generate only IR, no executable
msc --no-binary -i program.ms

# Save IR and compile
msc --ir-file program.ll -o myapp program.ms
```

#### Help and Information
```bash
# Show help message
msc -h
msc --help

# Show version information
msc --version
```

### Complete Flag Reference
| Flag | Long Form | Description |
|------|-----------|-------------|
| `-h` | `--help` | Display help message and exit |
| `-t` | `--tokens` | Show tokenization output |
| `-p` | `--parse` | Show parsed Abstract Syntax Tree |
| `-i` | `--ir` | Show generated LLVM IR |
| `-v` | `--verbose` | Enable verbose output |
| `-o <file>` | | Specify output executable name |
| | `--ir-file <file>` | Save LLVM IR to specified file |
| | `--obj-file <file>` | Save object file to specified file |
| | `--no-binary` | Don't generate executable |

### Usage Examples

#### Basic Development Workflow
```bash
# Write your program
cat > hello.ms << EOF
fn main(): int {
    string message = "Hello, Moss!";
    return 0;
}
EOF

# Test parsing
msc -p hello.ms

# Compile and run
msc hello.ms
./output
```

#### Debugging a Program
```bash
# Show all compiler stages
msc -t -p -i -v program.ms

# Check only syntax
msc -p --no-binary program.ms

# Generate and examine IR
msc --ir-file debug.ll --no-binary program.ms
cat debug.ll
```

#### Production Build
```bash
# Clean compile with custom name
msc -o production-app program.ms

# Compile with IR backup
msc --ir-file backup.ll -o production-app program.ms
```



## Examples
refer to the examples directory for language examples and tutorials.

## Contributing

We welcome contributions to the Moss compiler! Here's how to get started:

### Development Setup
```bash
git clone https://github.com/moss-lang/moss-compiler.git
cd moss-compiler
make
```

### Running Tests
```bash
# Run all tests
make test

# Test specific features
./msc examples/arrays.ms -v
./msc examples/functions.ms -t -p
```

**Moss Compiler v1.0**
