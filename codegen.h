#ifndef __CODEGEN_H__
#define __CODEGEN_H__

#include "parser.h"
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/GlobalVariable.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/Target/TargetOptions.h>
#include <memory>
#include <string>
#include <unordered_map>

class CodeGenerator {
private:
    std::unique_ptr<llvm::LLVMContext> context;
    std::unique_ptr<llvm::Module> module;
    std::unique_ptr<llvm::IRBuilder<>> builder;

    std::unordered_map<std::string, llvm::AllocaInst*> namedValues;

    llvm::Function* currentFunction;

    // Helper method to get LLVM type from AST type
    llvm::Type* getLLVMType(const Type* type) {
        switch (type->kind) {
            case Type::INT:
                return llvm::Type::getInt32Ty(*context);
            case Type::BOOL:
                return llvm::Type::getInt1Ty(*context);
            case Type::STRING:
                return llvm::PointerType::get(llvm::Type::getInt8Ty(*context), 0);
            case Type::VOID:
                return llvm::Type::getVoidTy(*context);
            case Type::ARRAY:
                return llvm::PointerType::get(getLLVMType(type->elementType.get()), 0);
            case Type::MIXED_ARRAY:
                return llvm::PointerType::get(llvm::Type::getInt8Ty(*context), 0);
            default:
                return llvm::Type::getVoidTy(*context);
        }
    }


    llvm::AllocaInst* createEntryBlockAlloca(llvm::Function* function,
                                           const std::string& varName,
                                           llvm::Type* type) {
        llvm::IRBuilder<> tmpBuilder(&function->getEntryBlock(),
                                   function->getEntryBlock().begin());
        return tmpBuilder.CreateAlloca(type, nullptr, varName.c_str());
    }

    void generateStatement(const Statement* stmt) {
        if (auto block = dynamic_cast<const Block*>(stmt)) {
            for (const auto& s : block->statements) {
                generateStatement(s.get());
            }
        }
        else if (auto varDecl = dynamic_cast<const VariableDeclaration*>(stmt)) {
            generateVariableDeclaration(varDecl);
        }
        else if (auto assignment = dynamic_cast<const AssignmentStatement*>(stmt)) {
            generateAssignment(assignment);
        }
        else if (auto exprStmt = dynamic_cast<const ExpressionStatement*>(stmt)) {
            generateExpression(exprStmt->expression.get());
        }
        else if (auto ifStmt = dynamic_cast<const IfStatement*>(stmt)) {
            generateIfStatement(ifStmt);
        }
        else if (auto whileStmt = dynamic_cast<const WhileStatement*>(stmt)) {
            generateWhileStatement(whileStmt);
        }
        else if (auto forStmt = dynamic_cast<const ForStatement*>(stmt)) {
            generateForStatement(forStmt);
        }
        else if (auto retStmt = dynamic_cast<const ReturnStatement*>(stmt)) {
            generateReturnStatement(retStmt);
        }
        else {
            llvm::errs() << "Unknown statement type\n";
        }
    }

    void generateVariableDeclaration(const VariableDeclaration* varDecl) {
        llvm::Type* type = getLLVMType(varDecl->type.get());
        llvm::AllocaInst* alloca = createEntryBlockAlloca(currentFunction, varDecl->name, type);

        if (varDecl->initializer) {
            llvm::Value* initVal = generateExpression(varDecl->initializer.get());
            if (initVal) {
                builder->CreateStore(initVal, alloca);
            }
        }

        namedValues[varDecl->name] = alloca;
    }

    void generateAssignment(const AssignmentStatement* assignment) {
        llvm::AllocaInst* alloca = namedValues[assignment->variable];
        if (!alloca) {
            llvm::errs() << "Unknown variable name: " << assignment->variable << "\n";
            return;
        }

        llvm::Value* value = generateExpression(assignment->value.get());
        if (value) {
            builder->CreateStore(value, alloca);
        }
    }

    void generateIfStatement(const IfStatement* ifStmt) {
        llvm::Value* condV = generateExpression(ifStmt->condition.get());
        if (!condV) return;

        if (condV->getType()->isIntegerTy(32)) {
            condV = builder->CreateICmpNE(condV,
                llvm::ConstantInt::get(*context, llvm::APInt(32, 0, true)), "ifcond");
        }

        llvm::BasicBlock* thenBB = llvm::BasicBlock::Create(*context, "then", currentFunction);
        llvm::BasicBlock* elseBB = ifStmt->elseBranch ?
            llvm::BasicBlock::Create(*context, "else", currentFunction) : nullptr;
        llvm::BasicBlock* mergeBB = llvm::BasicBlock::Create(*context, "ifcont", currentFunction);

        if (elseBB) {
            builder->CreateCondBr(condV, thenBB, elseBB);
        } else {
            builder->CreateCondBr(condV, thenBB, mergeBB);
        }

        builder->SetInsertPoint(thenBB);
        generateStatement(ifStmt->thenBranch.get());
        if (!thenBB->getTerminator()) {
            builder->CreateBr(mergeBB);
        }

        if (elseBB) {
            builder->SetInsertPoint(elseBB);
            generateStatement(ifStmt->elseBranch.get());
            if (!elseBB->getTerminator()) {
                builder->CreateBr(mergeBB);
            }
        }

        builder->SetInsertPoint(mergeBB);
    }

    void generateWhileStatement(const WhileStatement* whileStmt) {
        llvm::BasicBlock* condBB = llvm::BasicBlock::Create(*context, "whilecond", currentFunction);
        llvm::BasicBlock* bodyBB = llvm::BasicBlock::Create(*context, "whilebody", currentFunction);
        llvm::BasicBlock* afterBB = llvm::BasicBlock::Create(*context, "afterwhile", currentFunction);

        builder->CreateBr(condBB);

        builder->SetInsertPoint(condBB);
        llvm::Value* condV = generateExpression(whileStmt->condition.get());
        if (!condV) return;

        if (condV->getType()->isIntegerTy(32)) {
            condV = builder->CreateICmpNE(condV,
                llvm::ConstantInt::get(*context, llvm::APInt(32, 0, true)), "whilecond");
        }
        builder->CreateCondBr(condV, bodyBB, afterBB);

        builder->SetInsertPoint(bodyBB);
        generateStatement(whileStmt->body.get());
        if (!bodyBB->getTerminator()) {
            builder->CreateBr(condBB);
        }

        builder->SetInsertPoint(afterBB);
    }

    void generateForStatement(const ForStatement* forStmt) {
        if (forStmt->init) {
            generateStatement(forStmt->init.get());
        }

        llvm::BasicBlock* condBB = llvm::BasicBlock::Create(*context, "forcond", currentFunction);
        llvm::BasicBlock* bodyBB = llvm::BasicBlock::Create(*context, "forbody", currentFunction);
        llvm::BasicBlock* updateBB = llvm::BasicBlock::Create(*context, "forupdate", currentFunction);
        llvm::BasicBlock* afterBB = llvm::BasicBlock::Create(*context, "afterfor", currentFunction);

        builder->CreateBr(condBB);

        builder->SetInsertPoint(condBB);
        llvm::Value* condV = nullptr;
        if (forStmt->condition) {
            condV = generateExpression(forStmt->condition.get());
            if (condV->getType()->isIntegerTy(32)) {
                condV = builder->CreateICmpNE(condV,
                    llvm::ConstantInt::get(*context, llvm::APInt(32, 0, true)), "forcond");
            }
        } else {
            condV = llvm::ConstantInt::get(*context, llvm::APInt(1, 1, false));
        }
        builder->CreateCondBr(condV, bodyBB, afterBB);

        builder->SetInsertPoint(bodyBB);
        generateStatement(forStmt->body.get());
        if (!bodyBB->getTerminator()) {
            builder->CreateBr(updateBB);
        }

        builder->SetInsertPoint(updateBB);
        if (forStmt->update) {
            generateExpression(forStmt->update.get());
        }
        builder->CreateBr(condBB);

        builder->SetInsertPoint(afterBB);
    }

    void generateReturnStatement(const ReturnStatement* retStmt) {
        if (retStmt->value) {
            llvm::Value* retVal = generateExpression(retStmt->value.get());
            if (retVal) {
                builder->CreateRet(retVal);
            }
        } else {
            builder->CreateRetVoid();
        }
    }

    llvm::Value* generateExpression(const Expression* expr) {
        if (auto intLit = dynamic_cast<const IntegerLiteral*>(expr)) {
            return llvm::ConstantInt::get(*context, llvm::APInt(32, intLit->value, true));
        }

        if (auto strLit = dynamic_cast<const StringLiteral*>(expr)) {
            return builder->CreateGlobalString(strLit->value);
        }

        if (auto boolLit = dynamic_cast<const BooleanLiteral*>(expr)) {
            return llvm::ConstantInt::get(*context, llvm::APInt(1, boolLit->value ? 1 : 0, false));
        }

        if (auto id = dynamic_cast<const Identifier*>(expr)) {
            llvm::AllocaInst* alloca = namedValues[id->name];
            if (!alloca) {
                llvm::errs() << "Unknown variable name: " << id->name << "\n";
                return nullptr;
            }
            return builder->CreateLoad(alloca->getAllocatedType(), alloca, id->name.c_str());
        }

        if (auto binExpr = dynamic_cast<const BinaryExpression*>(expr)) {
            return generateBinaryExpression(binExpr);
        }

        if (auto unaryExpr = dynamic_cast<const UnaryExpression*>(expr)) {
            return generateUnaryExpression(unaryExpr);
        }

        if (auto funcCall = dynamic_cast<const FunctionCall*>(expr)) {
            return generateFunctionCall(funcCall);
        }

        if (auto arrayLit = dynamic_cast<const ArrayLiteral*>(expr)) {
            return generateArrayLiteral(arrayLit);
        }

        if (auto arrayAccess = dynamic_cast<const ArrayAccess*>(expr)) {
            return generateArrayAccess(arrayAccess);
        }

        llvm::errs() << "Unknown expression type\n";
        return nullptr;
    }

    llvm::Value* generateBinaryExpression(const BinaryExpression* binExpr) {
        llvm::Value* left = generateExpression(binExpr->left.get());
        llvm::Value* right = generateExpression(binExpr->right.get());

        if (!left || !right) return nullptr;

        switch (binExpr->op) {
            case BinaryExpression::ADD:
                return builder->CreateAdd(left, right, "addtmp");
            case BinaryExpression::SUB:
                return builder->CreateSub(left, right, "subtmp");
            case BinaryExpression::MUL:
                return builder->CreateMul(left, right, "multmp");
            case BinaryExpression::DIV:
                return builder->CreateSDiv(left, right, "divtmp");
            case BinaryExpression::EQ:
                return builder->CreateICmpEQ(left, right, "eqtmp");
            case BinaryExpression::NE:
                return builder->CreateICmpNE(left, right, "netmp");
            case BinaryExpression::LT:
                return builder->CreateICmpSLT(left, right, "lttmp");
            case BinaryExpression::GT:
                return builder->CreateICmpSGT(left, right, "gttmp");
            case BinaryExpression::LE:
                return builder->CreateICmpSLE(left, right, "letmp");
            case BinaryExpression::GE:
                return builder->CreateICmpSGE(left, right, "getmp");
            case BinaryExpression::AND:
                return builder->CreateAnd(left, right, "andtmp");
            case BinaryExpression::OR:
                return builder->CreateOr(left, right, "ortmp");
            default:
                llvm::errs() << "Unknown binary operator\n";
                return nullptr;
        }
    }

    llvm::Value* generateUnaryExpression(const UnaryExpression* unaryExpr) {
        llvm::Value* operand = generateExpression(unaryExpr->operand.get());
        if (!operand) return nullptr;

        switch (unaryExpr->op) {
            case UnaryExpression::MINUS:
                return builder->CreateNeg(operand, "negtmp");
            case UnaryExpression::NOT:
                return builder->CreateNot(operand, "nottmp");
            case UnaryExpression::PLUS:
                return operand;
            default:
                llvm::errs() << "Unsupported unary operator\n";
                return nullptr;
        }
    }

    llvm::Value* generateFunctionCall(const FunctionCall* funcCall) {
        llvm::Function* calleeF = module->getFunction(funcCall->functionName);
        if (!calleeF) {
            llvm::errs() << "Unknown function referenced: " << funcCall->functionName << "\n";
            return nullptr;
        }

        if (calleeF->arg_size() != funcCall->arguments.size()) {
            llvm::errs() << "Incorrect number of arguments passed\n";
            return nullptr;
        }

        std::vector<llvm::Value*> argsV;
        for (const auto& arg : funcCall->arguments) {
            llvm::Value* argVal = generateExpression(arg.get());
            if (!argVal) return nullptr;
            argsV.push_back(argVal);
        }

        return builder->CreateCall(calleeF, argsV, "calltmp");
    }

    llvm::Value* generateArrayLiteral(const ArrayLiteral* arrayLit) {
           if (arrayLit->elements.empty()) {
               return llvm::Constant::getNullValue(llvm::PointerType::get(llvm::Type::getInt8Ty(*context), 0));
           }

           bool isHomogeneous = true;
           llvm::Type* firstElementType = nullptr;

           // Check first element to determine base type
           if (auto intLit = dynamic_cast<const IntegerLiteral*>(arrayLit->elements[0].get())) {
               firstElementType = llvm::Type::getInt32Ty(*context);
           } else if (auto strLit = dynamic_cast<const StringLiteral*>(arrayLit->elements[0].get())) {
               firstElementType = llvm::PointerType::get(llvm::Type::getInt8Ty(*context), 0);
           } else if (auto boolLit = dynamic_cast<const BooleanLiteral*>(arrayLit->elements[0].get())) {
               firstElementType = llvm::Type::getInt1Ty(*context);
           }

           // Check if all elements have the same type
           for (size_t i = 1; i < arrayLit->elements.size() && isHomogeneous; i++) {
               llvm::Type* currentType = nullptr;
               if (dynamic_cast<const IntegerLiteral*>(arrayLit->elements[i].get())) {
                   currentType = llvm::Type::getInt32Ty(*context);
               } else if (dynamic_cast<const StringLiteral*>(arrayLit->elements[i].get())) {
                   currentType = llvm::PointerType::get(llvm::Type::getInt8Ty(*context), 0);
               } else if (dynamic_cast<const BooleanLiteral*>(arrayLit->elements[i].get())) {
                   currentType = llvm::Type::getInt1Ty(*context);
               }

               if (currentType != firstElementType) {
                   isHomogeneous = false;
               }
           }

           if (isHomogeneous && firstElementType) {
               return generateHomogeneousArray(arrayLit, firstElementType);
           } else {
               return generateHeterogeneousArray(arrayLit);
           }
       }

       llvm::Value* generateHomogeneousArray(const ArrayLiteral* arrayLit, llvm::Type* elementType) {
           llvm::ArrayType* arrayType = llvm::ArrayType::get(elementType, arrayLit->elements.size());
           llvm::AllocaInst* arrayAlloca = builder->CreateAlloca(arrayType, nullptr, "array");

           for (size_t i = 0; i < arrayLit->elements.size(); i++) {
               llvm::Value* elementVal = generateExpression(arrayLit->elements[i].get());
               if (elementVal) {
                   llvm::Value* elementPtr = builder->CreateGEP(
                       arrayType, arrayAlloca,
                       {llvm::ConstantInt::get(*context, llvm::APInt(32, 0, true)),
                        llvm::ConstantInt::get(*context, llvm::APInt(32, i, true))},
                       "elementptr");
                   builder->CreateStore(elementVal, elementPtr);
               }
           }

           return builder->CreateGEP(
               arrayType, arrayAlloca,
               {llvm::ConstantInt::get(*context, llvm::APInt(32, 0, true)),
                llvm::ConstantInt::get(*context, llvm::APInt(32, 0, true))},
               "arrayptr");
       }


       llvm::Value* generateHeterogeneousArray(const ArrayLiteral* arrayLit) {
           std::vector<llvm::Type*> unionMembers = {
               llvm::Type::getInt32Ty(*context),
               llvm::PointerType::get(llvm::Type::getInt8Ty(*context), 0),
               llvm::Type::getInt1Ty(*context)
           };

           llvm::StructType* elementType = llvm::StructType::create(*context, unionMembers, "mixed_element");
           llvm::ArrayType* arrayType = llvm::ArrayType::get(elementType, arrayLit->elements.size());
           llvm::AllocaInst* arrayAlloca = builder->CreateAlloca(arrayType, nullptr, "mixedarray");

           for (size_t i = 0; i < arrayLit->elements.size(); i++) {
               llvm::Value* elementPtr = builder->CreateGEP(
                   arrayType, arrayAlloca,
                   {llvm::ConstantInt::get(*context, llvm::APInt(32, 0, true)),
                    llvm::ConstantInt::get(*context, llvm::APInt(32, i, true))},
                   "elementptr");

               // Store the value based on its type
               if (auto intLit = dynamic_cast<const IntegerLiteral*>(arrayLit->elements[i].get())) {
                   llvm::Value* intPtr = builder->CreateStructGEP(elementType, elementPtr, 0, "intptr");
                   llvm::Value* intVal = llvm::ConstantInt::get(*context, llvm::APInt(32, intLit->value, true));
                   builder->CreateStore(intVal, intPtr);
               } else if (auto strLit = dynamic_cast<const StringLiteral*>(arrayLit->elements[i].get())) {
                   llvm::Value* strPtr = builder->CreateStructGEP(elementType, elementPtr, 1, "strptr");
                   llvm::Value* strVal = builder->CreateGlobalString(strLit->value);
                   builder->CreateStore(strVal, strPtr);
               } else if (auto boolLit = dynamic_cast<const BooleanLiteral*>(arrayLit->elements[i].get())) {
                   llvm::Value* boolPtr = builder->CreateStructGEP(elementType, elementPtr, 2, "boolptr");
                   llvm::Value* boolVal = llvm::ConstantInt::get(*context, llvm::APInt(1, boolLit->value ? 1 : 0, false));
                   builder->CreateStore(boolVal, boolPtr);
               }
           }

           return builder->CreateGEP(
               arrayType, arrayAlloca,
               {llvm::ConstantInt::get(*context, llvm::APInt(32, 0, true)),
                llvm::ConstantInt::get(*context, llvm::APInt(32, 0, true))},
               "mixedarrayptr");
       }


       llvm::Value* generateArrayAccess(const ArrayAccess* arrayAccess) {
           llvm::Value* arrayPtr = generateExpression(arrayAccess->array.get());
           llvm::Value* index = generateExpression(arrayAccess->index.get());

           if (!arrayPtr || !index) return nullptr;

           llvm::Type* elementType = llvm::Type::getInt32Ty(*context);

           llvm::Value* elementPtr = builder->CreateGEP(
               elementType, arrayPtr, index, "elementptr");

           return builder->CreateLoad(elementType, elementPtr, "element");
       }

public:
    CodeGenerator(const std::string& moduleName) {
        context = std::make_unique<llvm::LLVMContext>();
        module = std::make_unique<llvm::Module>(moduleName, *context);
        builder = std::make_unique<llvm::IRBuilder<>>(*context);
        currentFunction = nullptr;
    }

    void generateCode(const Program* program) {
        for (const auto& func : program->functions) {
            generateFunction(func.get());
        }
    }

    void generateFunction(const FunctionDeclaration* funcDecl) {
        std::vector<llvm::Type*> paramTypes;
        for (const auto& param : funcDecl->parameters) {
            paramTypes.push_back(getLLVMType(param->type.get()));
        }

        llvm::Type* returnType = getLLVMType(funcDecl->returnType.get());
        llvm::FunctionType* funcType = llvm::FunctionType::get(returnType, paramTypes, false);

        llvm::Function* function = llvm::Function::Create(
            funcType, llvm::Function::ExternalLinkage, funcDecl->name, module.get());

        unsigned idx = 0;
        for (auto& arg : function->args()) {
            arg.setName(funcDecl->parameters[idx++]->name);
        }

        llvm::BasicBlock* bb = llvm::BasicBlock::Create(*context, "entry", function);
        builder->SetInsertPoint(bb);

        currentFunction = function;

        namedValues.clear();

        for (auto& arg : function->args()) {
            llvm::AllocaInst* alloca = createEntryBlockAlloca(function,
                std::string(arg.getName()), arg.getType());
            builder->CreateStore(&arg, alloca);
            namedValues[std::string(arg.getName())] = alloca;
        }

        generateStatement(funcDecl->body.get());

        if (returnType->isVoidTy() && !bb->getTerminator()) {
            builder->CreateRetVoid();
        }

        if (llvm::verifyFunction(*function, &llvm::errs())) {
            llvm::errs() << "Error: Function verification failed\n";
        }
    }

    void printIR() {
        module->print(llvm::outs(), nullptr);
    }

    void writeIRToFile(const std::string& filename) {
        std::error_code ec;
        llvm::raw_fd_ostream dest(filename, ec, llvm::sys::fs::OF_None);
        if (ec) {
            llvm::errs() << "Could not open file: " << ec.message() << "\n";
            return;
        }
        module->print(dest, nullptr);
    }

    llvm::Module* getModule() {
        return module.get();
    }
};

#endif
