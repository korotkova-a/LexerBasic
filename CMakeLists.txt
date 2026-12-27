cmake_minimum_required(VERSION 3.10)
project(LexerBasic CXX)

set(CMAKE_CXX_STANDARD 11)

add_executable(lexer main.cpp Lexer.cpp HashTable.cpp Parser.cpp ParseNode.cpp SemanticAnalyzer.cpp
        Token.h HashTable.h Lexer.h Parser.h ParseNode.h SemanticAnalyzer.h ErrorInfo.h)

foreach(f input.txt test_err.txt test_syntax.txt test_ok.txt test_semantic.txt)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${f})
        configure_file(${f} ${CMAKE_CURRENT_BINARY_DIR}/${f} COPYONLY)
    endif()
endforeach()