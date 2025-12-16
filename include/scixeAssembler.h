#ifndef SCIXEASSEMBLER_H
#define SCIXEASSEMBLER_H

#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <vector>

//instuction formats
typedef enum {
    FORMAT_1 = 1,
    FORMAT_2 = 2,
    FORMAT_3 = 3,
    FORMAT_4 = 4,
    FORMAT_3_4 = 0,
} scixeAsm_instructionFormats;

//opcode information
struct scixeAsm_opCode {
    std::string mnemonic;
    int code;
    scixeAsm_instructionFormats format;
};

//program block information
struct progBlock {
    std::string label;
    int locctr;
    int start;
};

//symbol information
struct scixeAsm_symbol {
    std::string symbol;
    int locctr;
    int progBlock;
    int controlSect;
};

//literal information
struct scixeAsm_literal {
    std::string name; //ex. =X'0A'
    int value; //ex. 0A (as int)
    int length; //in bytes
    int address; //assigned at end of file or LTORG
};

//assembler class
class scixeAssembler {
public:

    //takes file and assembles it. returns whether the assembly succeded or not.
    static bool assembleFile(std::string file);

private:

    //pass one of the assembler. takes the name of the assembly file and returns the name of the intermediate file.
    static std::string passOne(std::string file);
    static void passOne_EndLineFunc(FILE* outfile);

    //pass two of the assembler. takes the name of the intermediate file and returns whether the program ran successfully or not.
    static bool passTwo(std::string file, std::string filename);
    
    //symbol table
    static std::vector<scixeAsm_symbol> symTab;

    //literal table
    static std::vector<scixeAsm_literal> litTab;

    //program block table
    static std::vector<progBlock> progTab;

};

#endif