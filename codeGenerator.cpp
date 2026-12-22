#include "codegenerator.h"
#include <iostream>
#include <cstdlib>

CodeGenerator::CodeGenerator() : currentStackOffset(0), labelCounter(0), floatLiteralCounter(0), stringLiteralCounter(0) {
    environmentStack.push_back(std::unordered_map<std::string, VariableContext>());
    dataSection = ".data\nformatString: .asciz \"%d\\n\"\nfloatFormatString: .asciz \"%f\\n\"\nstringFormatString: .asciz \"%s\\n\"\n";
}

VariableContext CodeGenerator::resolveVariable(const std::string& variableName) {
    for (auto iterator = environmentStack.rbegin(); iterator != environmentStack.rend(); ++iterator) {
        if (iterator->contains(variableName)) {
            return iterator->at(variableName);
        }
    }
    return {-1, "unknown"};
}

std::string CodeGenerator::localAddress(int offset) {
    assemblyCode += "    mov x9, #" + std::to_string(offset & 65535) + "\n";
    assemblyCode += "    movk x9, #" + std::to_string(offset >> 16) + ", lsl #16\n";
    assemblyCode += "    sub x9, x29, x9\n";
    return "[x9]";
}

void CodeGenerator::allocateFrame(size_t position) {
    int size = (currentStackOffset + 31) & ~15;
    assemblyCode.insert(position, "    mov x9, #" + std::to_string(size & 65535) + "\n"
        + "    movk x9, #" + std::to_string(size >> 16) + ", lsl #16\n    sub sp, sp, x9\n");
}

void CodeGenerator::generateArrayAddress(const VariableContext& context, const AstNode* index) {
    if (context.length == 0 || determineDataType(index) != "int") {
        std::cerr << "Semantic Error: Expected an array and an integer index\n";
        exit(1);
    }
    generateNode(index);
    assemblyCode += "    mov w1, #" + std::to_string(context.length & 65535) + "\n";
    assemblyCode += "    movk w1, #" + std::to_string(context.length >> 16) + ", lsl #16\n";
    assemblyCode += "    cmp w0, w1\n";
    assemblyCode += "    b.hs .L_bounds_error\n";
    localAddress(context.offset);
    assemblyCode += "    sub x3, x9, x0, lsl #3\n";
}

void CodeGenerator::generateNode(const AstNode* node) {
    if (const auto&  programNode = dynamic_cast<const ProgramNode*>(node)) {
        for (const auto& statement : programNode->statements) {
            if (const auto* function = dynamic_cast<const FunctionDeclarationNode*>(statement.get())) {
                if (!functions.emplace(function->functionName, function).second || function->parameters.size() > 8) {
                    std::cerr << "Compilation Error: Duplicate function or more than eight parameters: " << function->functionName << "\n";
                    exit(1);
                }
            }
        }
      for (const auto& statement : programNode->statements) {
          generateNode(statement.get());
      }
    } else if (const auto* integerNode = dynamic_cast<const IntegerLiteralNode*>(node)) {
        assemblyCode += "    mov w0, #" + integerNode->value + "\n";
    } else if (const auto* nullNode = dynamic_cast<const NullNode*>(node)) {
        assemblyCode += "    mov w0, #0\n";
    } else if (const auto* floatNode= dynamic_cast<const FloatLiteralNode*>(node)) {
        std::string labelName = "float_lit_" + std::to_string(floatLiteralCounter++);
        dataSection += labelName + ": .double " + floatNode->value + "\n";
        assemblyCode += "    adrp x0, " + labelName + "@PAGE\n";
        assemblyCode += "    add x0, x0, " + labelName + "@PAGEOFF\n";
        assemblyCode += "   ldr d0, [x0]\n";

    } else if (const auto* stringNode = dynamic_cast<const StringLiteralNode*>(node)) {
        std::string labelName = "string_lit_" + std::to_string(stringLiteralCounter++);

        dataSection += labelName + ": .asciz \"" + stringNode->value + "\"\n";
        assemblyCode += "    adrp x0, " + labelName + "@PAGE\n";
        assemblyCode += "    add x0, x0, " + labelName + "@PAGEOFF\n";
    }
    else if (const auto* binaryNode = dynamic_cast<const BinaryExpressionNode*>(node)) {
        std::string leftType = determineDataType(binaryNode->leftNode.get());
        std::string rightType = determineDataType(binaryNode->rightNode.get());
        if (leftType == "float" || rightType == "float") {
            const auto& op = binaryNode->operatorSymbol;
            if (leftType != rightType || op == "%") {
                std::cerr << "Semantic Error: Float operations require two floats and do not support remainder\n";
                exit(1);
            }
            generateNode(binaryNode->leftNode.get());
            assemblyCode += "    str d0, [sp, #-16]!\n";
            generateNode(binaryNode->rightNode.get());
            assemblyCode += "    fmov d1, d0\n";
            assemblyCode += "    ldr d0, [sp], #16\n";
            if (op == "+") assemblyCode += "    fadd d0, d0, d1\n";
            else if (op == "-") assemblyCode += "    fsub d0, d0, d1\n";
            else if (op == "*") assemblyCode += "    fmul d0, d0, d1\n";
            else if (op == "/") assemblyCode += "    fdiv d0, d0, d1\n";
            else {
                static const std::unordered_map<std::string, std::string> conditions = {
                    {"==", "eq"}, {"!=", "ne"}, {"<", "mi"}, {"<=", "ls"}, {">", "gt"}, {">=", "ge"}
                };
                assemblyCode += "    fcmp d0, d1\n";
                assemblyCode += "    cset w0, " + conditions.at(op) + "\n";
            }
            return;
        }
        generateNode(binaryNode->leftNode.get());

        assemblyCode += "    str w0, [sp, #-16]!\n";

        generateNode(binaryNode->rightNode.get());

        assemblyCode += "    mov w1, w0\n";
        assemblyCode += "    ldr w0, [sp], #16\n";

        if (binaryNode->operatorSymbol == "+") {
            assemblyCode += "    add w0, w0, w1\n";
        } else if (binaryNode->operatorSymbol == "-") {
            assemblyCode += "    sub w0, w0, w1\n";
        }
        else if (binaryNode->operatorSymbol == "*") {
            assemblyCode += "    mul w0, w0, w1\n";
        }
        else if (binaryNode->operatorSymbol == "/") {
            assemblyCode += "    sdiv w0, w0, w1\n";
        }
        else if (binaryNode->operatorSymbol == "%") {
            assemblyCode += "    sdiv w2, w0, w1\n";
            assemblyCode += "    msub w0, w2, w1, w0\n";

        }
        else if (binaryNode->operatorSymbol == "!=") {
            assemblyCode += "    cmp w0, w1\n";
            assemblyCode += "    cset w0, ne\n";
        }
        else if (binaryNode->operatorSymbol == "<=") {
            assemblyCode += "    cmp w0, w1\n";
            assemblyCode += "    cset w0, le\n";
        }
        else if (binaryNode->operatorSymbol == ">=") {
            assemblyCode += "    cmp w0, w1\n";
            assemblyCode += "    cset w0, ge\n";
        }
        else if (binaryNode->operatorSymbol == "==") {
            assemblyCode += "    cmp w0, w1\n";
            assemblyCode += "    cset w0, eq\n";
        } else if (binaryNode->operatorSymbol == "<") {
            assemblyCode += "    cmp w0, w1\n";
            assemblyCode += "    cset w0, lt\n";
        } else if (binaryNode->operatorSymbol == ">") {
            assemblyCode += "    cmp w0, w1\n";
            assemblyCode += "    cset w0, gt\n";
        }
    }
    else if (const auto* logicalNode = dynamic_cast<const LogicalExpressionNode*>(node)) {
        int currentLabel = labelCounter++;


        std::string shortCircuitLabel= ".L_shortcircuit_" + std::to_string(currentLabel);
        std::string endLabel = ".L_logical_end_" + std::to_string(currentLabel);

        generateNode(logicalNode->leftNode.get());

        assemblyCode += "    cmp w0, #0\n";

        if (logicalNode->operatorSymbol == "&&") {
            assemblyCode += "    b.eq " + shortCircuitLabel + "\n";
        }   else {
            assemblyCode += "    b.ne " + shortCircuitLabel + "\n";
        }


        generateNode(logicalNode->rightNode.get());
        assemblyCode += "   cmp w0, #0\n";
        assemblyCode += "   cset w0, ne\n";
        assemblyCode += "   b " + endLabel + "\n";

        assemblyCode += shortCircuitLabel +  ":\n";

        if (logicalNode->operatorSymbol ==  "&&") {
            assemblyCode += "    mov w0, #0\n";
        } else {
            assemblyCode += "    mov w0, #1\n";
        }

        assemblyCode += endLabel +  ":\n";

    }
    else if (const auto* postfixNode = dynamic_cast<const PostfixNode*>(node)) {
        VariableContext variableContext = resolveVariable(postfixNode->variableName);
        if (variableContext.offset == -1) {
            std::cerr << "Compilation Error: Undefined Variable\n";
            exit(1);
        }

        assemblyCode += "    ldr w0, " + localAddress(variableContext.offset) + "\n";

        if (postfixNode->operatorSymbol == "++") {
            assemblyCode += "    add w1, w0, #1\n";
        } else {
            assemblyCode += "    sub w1, w0, #1\n";
        }

        assemblyCode += "    str w1, " + localAddress(variableContext.offset) + "\n";

    } else if (const auto* varNode = dynamic_cast<const VarStatementNode*>(node)) {
         generateNode(varNode->expressionNode.get());
         std::string expressionType = determineDataType(varNode->expressionNode.get());

         if (expressionType != varNode->dataType) {
             std::cerr << "Semantic Error: Type mismatch. Cannot assign '" << expressionType
                       << "' to variable '" << varNode->variableName
                       << "' of type '" << varNode->dataType << "'\n";
             exit(1);
         }

         currentStackOffset += 8;
         environmentStack.back()[varNode->variableName] = {currentStackOffset, varNode->dataType};

         if (varNode->dataType == "float") {
             assemblyCode += "    str d0, " + localAddress(currentStackOffset) + "\n";
         } else if (varNode->dataType == "string") {
             assemblyCode += "    str x0, " + localAddress(currentStackOffset) + "\n";
         } else {
             assemblyCode += "    str w0, " + localAddress(currentStackOffset) + "\n";
         }
     }


      else if (const auto* identifierNode = dynamic_cast<const IdentifierNode*>(node)) {
        VariableContext variableContext = resolveVariable(identifierNode->name);

        if (variableContext.offset == -1) {
            std::cerr << "Compilation Error: Undefined Variable\n";
            exit(1);
        }

        if (variableContext.dataType == "float") {
            assemblyCode += "    ldr d0, " + localAddress(variableContext.offset) + "\n";
        } else if (variableContext.dataType == "string") {
            assemblyCode += "    ldr x0, " + localAddress(variableContext.offset) + "\n";
        }else {
            assemblyCode += "    ldr w0, " + localAddress(variableContext.offset) + "\n";
        }

      } else if (const auto* printNode = dynamic_cast<const PrintStatementNode*>(node)) {
          generateNode(printNode->expressionNode.get());
          std::string expressionType = determineDataType(printNode->expressionNode.get());

          if (expressionType == "float") {
              assemblyCode += "    str d0, [sp]\n";
              assemblyCode += "    adrp x0, floatFormatString@PAGE\n";
              assemblyCode += "    add x0, x0, floatFormatString@PAGEOFF\n";
              assemblyCode += "    bl _printf\n";
          }
          else if (expressionType == "string") {
              assemblyCode += "    str x0, [sp]\n";
              assemblyCode += "    adrp x0, stringFormatString@PAGE\n";
              assemblyCode += "    add x0, x0, stringFormatString@PAGEOFF\n";
              assemblyCode += "    bl _printf\n";
          }
          else {
              assemblyCode += "    sxtw x1, w0\n";
              assemblyCode += "    str x1, [sp]\n";
              assemblyCode += "    adrp x0, formatString@PAGE\n";
              assemblyCode += "    add x0, x0, formatString@PAGEOFF\n";
              assemblyCode += "    bl _printf\n";
          }
      } else if (const auto* assignNode = dynamic_cast<const AssignmentNode*>(node)) {
        generateNode(assignNode->expressionNode.get());

        VariableContext variableContext = resolveVariable(assignNode->variableName);

        if (variableContext.offset == -1) {
            std::cerr << "Compilation Error: Undefined Variable\n";
            exit(1);
        }

        std::string expressionType = determineDataType(assignNode->expressionNode.get());
        if (expressionType != variableContext.dataType) {
            std::cerr<<"Semantic Error: Type mismatch. Cannot assign '"<<expressionType
            <<"' to variable '"<<assignNode->variableName<<"'\n";
            exit(1);
        }
        if (variableContext.dataType == "float") {
            assemblyCode += "   str d0, " + localAddress(variableContext.offset) + "\n";
        } else if (variableContext.dataType == "string") {
            assemblyCode += "    str x0, " + localAddress(variableContext.offset) + "\n";
        }
        else {
            assemblyCode += "   str w0, " + localAddress(variableContext.offset) + "\n";
        }
    } else if (const auto* blockNode = dynamic_cast<const BlockNode*>(node)) {
        environmentStack.push_back(std::unordered_map<std::string,  VariableContext>());
        for (const auto& statement : blockNode->statements) {
            generateNode(statement.get());
        }
        environmentStack.pop_back();
    } else if (const auto* ifNode = dynamic_cast<const IfStatementNode*>(node)) {
        int currentLabel = labelCounter++;

        std::string elseLabel = ".L_else_" + std::to_string(currentLabel);
        std::string endLabel = ".L_end_" + std::to_string(currentLabel);

        generateNode(ifNode->conditionNode.get());
        assemblyCode += "   cmp w0, #0\n";
        assemblyCode += "   b.eq " + elseLabel + "\n";

        generateNode(ifNode->trueBlock.get());
        assemblyCode += "   b " + endLabel + "\n";

        assemblyCode += elseLabel + ":\n";

        if (ifNode->falseBlock) {
            generateNode(ifNode->falseBlock.get());
        }

        assemblyCode += endLabel + ":\n";
    }
    else if (dynamic_cast<const BreakNode*>(node)) {
        if (loopStack.empty()) {
            std::cerr<<"Compilation Error: break statement outside of the loop\n";
            exit(1);
        }
        assemblyCode += "    b " + loopStack.back().second + "\n";
    }
    else if (dynamic_cast<const ContinueNode*>(node)) {
        if (loopStack.empty()) {
            std::cerr<<"Compilation Error: continue statement outside of the loop\n";
            exit(1);
        }

        assemblyCode += "    b " + loopStack.back().first + "\n";
    }

    else if (const auto* fnNode = dynamic_cast<const FunctionDeclarationNode*>(node)) {
        if (fnNode->functionName == "readInt" || fnNode->functionName == "readFloat" || fnNode->functionName == "readString") {
            std::cerr << "Semantic Error: Cannot redefine input builtin\n";
            exit(1);
        }
        int currentLabel = labelCounter++;
        std::string skipLabel = ".L_skip_fn_" + std::to_string(currentLabel);

        assemblyCode += "    b " + skipLabel + "\n";
        assemblyCode += "_" + fnNode->functionName + ":\n";

        assemblyCode += "    stp x29, x30, [sp, #-16]!\n";
        assemblyCode += "    mov x29, sp\n";

        size_t framePosition = assemblyCode.size();

        environmentStack.push_back(std::unordered_map<std::string, VariableContext>());
        int previousOffset = currentStackOffset;
        currentStackOffset = 0;

        for (size_t i = 0; i < fnNode->parameters.size(); i++) {
            std::string paramType = fnNode->parameters[i].first;
            std::string paramName = fnNode->parameters[i].second;

            currentStackOffset += 16;
            environmentStack.back()[paramName] = {currentStackOffset, paramType};

            if (paramType == "string") {
                assemblyCode += "    str x" + std::to_string(i) + ", " + localAddress(currentStackOffset) + "\n";
            } else if (paramType == "float") {
                assemblyCode += "    str d" + std::to_string(i) + ", " + localAddress(currentStackOffset) + "\n";
            } else {
                assemblyCode += "    str w" + std::to_string(i) + ", " + localAddress(currentStackOffset) + "\n";
            }
        }

        if(!functions.contains(fnNode->functionName) || functions.at(fnNode->functionName) != fnNode) {
            std::cerr << "Compilation Error: Declare functions at top level\n";
            exit(1);
        }

        returnType = fnNode->returnType;
        generateNode(fnNode->body.get());
        allocateFrame(framePosition);
        returnType.clear();
        assemblyCode += "    mov x0, #0\n";
        assemblyCode += "    fmov d0, xzr\n";

        if(fnNode->returnType == "string") {

            dataSection += ".L_empty_" + std::to_string(currentLabel) + ": .asciz \"\"\n";
            assemblyCode += "   adrp x0, .L_empty_" + std::to_string(currentLabel) + "@PAGE\n";
            assemblyCode += "   add x0, x0, .L_empty_" + std::to_string(currentLabel) + "@PAGEOFF\n";
        }

        assemblyCode += "    mov sp, x29\n";
        assemblyCode += "    ldp x29, x30, [sp], #16\n";
        assemblyCode += "    ret\n";

        environmentStack.pop_back();
        currentStackOffset = previousOffset;
        assemblyCode += skipLabel + ":\n";
    }
    else if (const auto* callNode = dynamic_cast<const FunctionCallNode*>(node)) {
        if (callNode->functionName == "readInt" || callNode->functionName == "readFloat" || callNode->functionName == "readString") {
            if (!callNode->arguments.empty()) {
                std::cerr << "Semantic Error: " << callNode->functionName << " expects no arguments\n";
                exit(1);
            }

            std::string inputLabel = ".L_input_" + std::to_string(labelCounter++);
            std::string inputFormat = "%d";
            if (callNode->functionName == "readFloat") inputFormat = "%lf";
            if (callNode->functionName == "readString") inputFormat = "%1023s";
            dataSection += inputLabel + ": .asciz \"" + inputFormat + "\"\n";
            dataSection += inputLabel + "_error: .asciz \"Runtime Error: Invalid input or end of input\"\n";

            assemblyCode += "    sub sp, sp, #32\n";
            if (callNode->functionName == "readString") {
                assemblyCode += "    mov x0, #1024\n";
                assemblyCode += "    bl _malloc\n";
                assemblyCode += "    cbz x0, " + inputLabel + "_failed\n";
                assemblyCode += "    str x0, [sp, #16]\n";
            } else {
                assemblyCode += "    add x0, sp, #16\n";
            }
            assemblyCode += "    str x0, [sp]\n";
            assemblyCode += "    adrp x0, " + inputLabel + "@PAGE\n";
            assemblyCode += "    add x0, x0, " + inputLabel + "@PAGEOFF\n";
            assemblyCode += "    bl _scanf\n";
            assemblyCode += "    cmp w0, #1\n";
            assemblyCode += "    b.eq " + inputLabel + "_done\n";
            assemblyCode += inputLabel + "_failed:\n";
            assemblyCode += "    adrp x0, " + inputLabel + "_error@PAGE\n";
            assemblyCode += "    add x0, x0, " + inputLabel + "_error@PAGEOFF\n";
            assemblyCode += "    bl _puts\n";
            assemblyCode += "    mov w0, #1\n";
            assemblyCode += "    bl _exit\n";
            assemblyCode += inputLabel + "_done:\n";
            if (callNode->functionName == "readFloat") {
                assemblyCode += "    ldr d0, [sp, #16]\n";
            } else if (callNode->functionName == "readString") {
                assemblyCode += "    ldr x0, [sp, #16]\n";
            } else {
                assemblyCode += "    ldr w0, [sp, #16]\n";
            }
            assemblyCode += "    add sp, sp, #32\n";
            return;
        }

        auto function = functions.find(callNode->functionName);
        if(function == functions.end() || function->second->parameters.size() != callNode->arguments.size()) {
            std::cerr<<"Semantic Error: Unknown function or wrong argument count: "<<callNode->functionName<<"\n";
            exit(1);
        }

    for (size_t i = 0; i < callNode->arguments.size(); i++) {

        if(determineDataType(callNode->arguments[i].get()) != function->second->parameters[i].first) {
            std::cerr<<"Semantic Error: Type mismatch in "<<callNode->functionName<<"\n";
            exit(1);
        }
        generateNode(callNode->arguments[i].get());
        std::string argType = determineDataType(callNode->arguments[i].get());

        if (argType == "string") {
            assemblyCode += "    str x0, [sp, #-16]!\n";
        } else if (argType == "float") {
            assemblyCode += "    str d0, [sp, #-16]!\n";
        } else {
            assemblyCode += "    str w0, [sp, #-16]!\n";
        }
    }

    for (int i = callNode->arguments.size() - 1; i >= 0; i--) {
        std::string argType = determineDataType(callNode->arguments[i].get());

        if (argType == "string") {
            assemblyCode += "    ldr x" + std::to_string(i) + ", [sp], 16\n";
        } else if (argType == "float") {
            assemblyCode += "    ldr d" + std::to_string(i) + ", [sp], 16\n";
        } else {
            assemblyCode += "    ldr w" + std::to_string(i) + ", [sp], 16\n";
        }
    }

    assemblyCode += "    bl _" + callNode->functionName + "\n";
    } else if (const auto* returnNode = dynamic_cast<const ReturnNode*>(node)) {
        if(returnType != determineDataType(returnNode->expressionNode.get())) {
            std::cerr<<"Semantic Error: Return type mismatch\n";
            exit(1);
        }
        if (returnNode->expressionNode) generateNode(returnNode->expressionNode.get());

        assemblyCode += "    mov sp, x29\n";
        assemblyCode += "    ldp x29, x30, [sp], #16\n";
        assemblyCode += "    ret\n";
    } else if (const auto* whileNode = dynamic_cast<const WhileStatementNode*>(node)) {
        int currentLabel = labelCounter++;
        std::string startLabel = ".L_while_start_" + std::to_string(currentLabel);
        std::string endLabel = ".L_while_end_" + std::to_string(currentLabel);

        assemblyCode += startLabel + ":\n";

        generateNode(whileNode->conditionNode.get());

        assemblyCode += "    cmp w0, #0\n";
        assemblyCode += "    b.eq " + endLabel + "\n";

        loopStack.push_back({startLabel, endLabel});

        generateNode(whileNode->loopBlock.get());

        loopStack.pop_back();

        assemblyCode += "    b " + startLabel + "\n";
        assemblyCode += endLabel + ":\n";

    }
    else if (const auto* arrayDeclarationNode = dynamic_cast<const ArrayDeclarationNode*>(node)) {
        if (arrayDeclarationNode->size > (1000000 - currentStackOffset) / 8) {
            std::cerr << "Compilation Error: Local array storage exceeds frame limit\n";
            exit(1);
        }
        int baseOffset = currentStackOffset + 8;
        environmentStack.back()[arrayDeclarationNode->arrayName] = {baseOffset, arrayDeclarationNode->dataType, arrayDeclarationNode->size};

        currentStackOffset += (8*arrayDeclarationNode->size);
    }
    else if (const auto* arrayAssign = dynamic_cast<const ArrayAssignmentNode*>(node)) {
        VariableContext ctx = resolveVariable(arrayAssign->arrayName);

        if (determineDataType(arrayAssign->valueExpression.get()) != ctx.dataType) {
            std::cerr << "Semantic Error: Array element type mismatch\n";
            exit(1);
        }
        generateNode(arrayAssign->valueExpression.get());
        std::string reg = ctx.dataType == "float" ? "d0" : "x0";
        assemblyCode += "    str " + reg + ", [sp, #-16]!\n";
        generateArrayAddress(ctx, arrayAssign->indexExpression.get());
        assemblyCode += "    ldr " + reg + ", [sp], #16\n";
        assemblyCode += "    str " + reg + ", [x3]\n";
    } else if (const auto* accessNode = dynamic_cast<const ArrayAccessNode*>(node)) {
        VariableContext ctx = resolveVariable(accessNode->arrayName);

        generateArrayAddress(ctx, accessNode->indexExpression.get());
        if (ctx.dataType == "float") {
            assemblyCode += "    ldr d0, [x3]\n";
        } else if(ctx.dataType == "string") {
            assemblyCode += "    ldr x0, [x3]\n";
        } else {
            assemblyCode += "    ldr w0, [x3]\n";
        }
    }
    else {
        std::cerr << "Compilation Error: Unknown AST Node\n";
        exit(1);
    }
}

std::string CodeGenerator::generateAssembly(const AstNode* rootNode) {
    assemblyCode = "";

    assemblyCode += ".text\n";
    assemblyCode += ".global _main\n.align 2\n_main:\n";

    assemblyCode += "    stp x29, x30, [sp, #-16]!\n";
    assemblyCode += "    mov x29, sp\n";
    size_t framePosition = assemblyCode.size();

    generateNode(rootNode);
    allocateFrame(framePosition);

    assemblyCode += "    mov sp, x29\n";
    assemblyCode += "    ldp x29, x30, [sp], #16\n";
    assemblyCode += "    ret\n";

    assemblyCode += ".L_bounds_error:\n    adrp x0, boundsMessage@PAGE\n    add x0, x0, boundsMessage@PAGEOFF\n";
    assemblyCode += "    bl _puts\n    mov w0, #1\n    bl _exit\n";
    dataSection += "boundsMessage: .asciz \"Runtime Error: Array index out of bounds\"\n";
    return dataSection + "\n" + assemblyCode;
}

std::string CodeGenerator::determineDataType(const AstNode* node) {
    if (const auto* binary = dynamic_cast<const BinaryExpressionNode*>(node)) {
        const auto& op = binary->operatorSymbol;
        if (op == "+" || op == "-" || op == "*" || op == "/") return determineDataType(binary->leftNode.get());
        return "int";
    }
    if (dynamic_cast<const IntegerLiteralNode*>(node)) {
        return "int";
    }
    if (dynamic_cast<const FloatLiteralNode*>(node)) {
        return "float";
    }
    if (dynamic_cast<const StringLiteralNode*>(node)) {
        return "string";
    }
    if (const auto* identifierNode = dynamic_cast<const IdentifierNode*>(node)) {
        return resolveVariable(identifierNode->name).dataType;
    }
    if (const auto* accessNode = dynamic_cast<const ArrayAccessNode*>(node)) {
        return resolveVariable(accessNode->arrayName).dataType;
    }


    if (const auto* callNode = dynamic_cast<const FunctionCallNode*>(node)) {
        if(functions.contains(callNode->functionName)) return
        functions.at(callNode->functionName)->returnType;
        if (callNode->functionName == "readFloat") return "float";
        if (callNode->functionName == "readString") return "string";
    }

    return "int";
}