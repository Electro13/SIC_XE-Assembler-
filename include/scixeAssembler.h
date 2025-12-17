#ifndef SCIXEASSEMBLER_H
#define SCIXEASSEMBLER_H

#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <vector>

#define PASSONE_TOKEN_BUFFER_SIZE 100
#define PASSONE_TOKEN_COUNT 3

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
    char type; //either R (relocateable) or A (absolute)
};

//literal information
struct scixeAsm_literal {
    std::string name; //ex. =X'0A'
    int value; //ex. 0A (as int)
    int length; //in bytes
    int address; //assigned at end of file or LTORG
    int block;
};

//macro information
struct scixeAsm_macro {
    std::string label;
    std::vector<std::vector<std::string>> data;
    std::vector<std::string> parameters;
    std::string symbol;
};

struct scixeAsm_extDef {
    std::string label;
    int locctr;
    int controlSect;
};

struct scixeAsm_extRef {
    std::string label;
    int controlSect;
};

struct scixeAsm_modifications {
    int address;
    int length;
    char flag;
    std::string symbol;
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
    static int macroProcessor();

    //pass two of the assembler. takes the name of the intermediate file and returns whether the program ran successfully or not.
    static bool passTwo(std::string file, std::string filename);
    
    //symbol table
    static std::vector<scixeAsm_symbol> symTab;

    //literal table
    static std::vector<scixeAsm_literal> litTab;

    //program block table
    static std::vector<progBlock> progTab;

    //macro table
    static std::vector<scixeAsm_macro> mTab;

    //external definition table
    static std::vector<scixeAsm_extDef> extDefTab;

    //external reference table
    static std::vector<scixeAsm_extRef> extRefTab;

    //modifications table
    static std::vector<scixeAsm_modifications> modTab;

};

#endif