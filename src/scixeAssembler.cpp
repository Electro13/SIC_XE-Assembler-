#include "scixeAssembler.h"
#include <vector>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <cmath>

//symbol table
std::vector<scixeAsm_symbol> scixeAssembler::symTab;

//literal table
std::vector<scixeAsm_literal> scixeAssembler::litTab;

//program block table
std::vector<progBlock> scixeAssembler::progTab;

//macro table
std::vector<scixeAsm_macro> scixeAssembler::mTab;

//external definition table
std::vector<scixeAsm_extDef> scixeAssembler::extDefTab;

//external reference table
std::vector<scixeAsm_extRef> scixeAssembler::extRefTab;

//modifications table
std::vector<scixeAsm_modifications> scixeAssembler::modTab;

//operation table
const scixeAsm_opCode opTab[] = {
    {"ADD", 0x18, FORMAT_3_4,},
    {"ADDF", 0x58, FORMAT_3_4,},
    {"ADDR", 0x90, FORMAT_2,},
    {"AND", 0x40, FORMAT_3_4,},
    {"CLEAR", 0xB4, FORMAT_2,},
    {"COMP", 0x28, FORMAT_3_4,},
    {"COMPF", 0x88, FORMAT_3_4,},
    {"COMPR", 0xA0, FORMAT_2,},
    {"DIV", 0x24, FORMAT_3_4,},
    {"DIVF", 0x64, FORMAT_3_4,},
    {"DIVR", 0x9C, FORMAT_2,},
    {"FIX", 0xC4, FORMAT_1,},
    {"FLOAT", 0xC0, FORMAT_1,},
    {"HIO", 0xF4, FORMAT_1,},
    {"J", 0x3C, FORMAT_3_4,},
    {"JEQ", 0x30, FORMAT_3_4,},
    {"JGT", 0x34, FORMAT_3_4,},
    {"JLT", 0x38, FORMAT_3_4,},
    {"JSUB", 0x48, FORMAT_3_4,},
    {"LDA", 0x00, FORMAT_3_4,},
    {"LDB", 0x68, FORMAT_3_4,},
    {"LDCH", 0x50, FORMAT_3_4,},
    {"LDF", 0x70, FORMAT_3_4,},
    {"LDL", 0x08, FORMAT_3_4,},
    {"LDS", 0x6C, FORMAT_3_4,},
    {"LDT", 0x74, FORMAT_3_4,},
    {"LDX", 0x04, FORMAT_3_4,},
    {"LPS", 0xD0, FORMAT_3_4,},
    {"MUL", 0x20, FORMAT_3_4,},
    {"MULF", 0x60, FORMAT_3_4,},
    {"MULR", 0x98, FORMAT_2,},
    {"NORM", 0xC8, FORMAT_1,},
    {"OR", 0x44, FORMAT_3_4,},
    {"RD", 0xD8, FORMAT_3_4,},
    {"RMO", 0xAC, FORMAT_2,},
    {"RSUB", 0x4C, FORMAT_3_4,},
    {"SHIFTL", 0xA4, FORMAT_2,},
    {"SHIFTR", 0xA8, FORMAT_2,},
    {"SIO", 0xF0, FORMAT_1,},
    {"SSK", 0xEC, FORMAT_3_4,},
    {"STA", 0x0C, FORMAT_3_4,},
    {"STB", 0x78, FORMAT_3_4,},
    {"STCH", 0x54, FORMAT_3_4,},
    {"STF", 0x80, FORMAT_3_4,},
    {"STI", 0xD4, FORMAT_3_4,},
    {"STL", 0x14, FORMAT_3_4,},
    {"STS", 0x7C, FORMAT_3_4,},
    {"STSW", 0xE8, FORMAT_3_4,},
    {"STT", 0x84, FORMAT_3_4,},
    {"STX", 0x10, FORMAT_3_4,},
    {"SUB", 0x1C, FORMAT_3_4,},
    {"SUBF", 0x5C, FORMAT_3_4,},
    {"SUBR", 0x94, FORMAT_2,},
    {"SVC", 0xB0, FORMAT_2,},
    {"TD", 0xE0, FORMAT_3_4,},
    {"TIO", 0xF8, FORMAT_1,},
    {"TIX", 0x2C, FORMAT_3_4,},
    {"TIXR", 0xB8, FORMAT_2,},
    {"WD", 0xDC, FORMAT_3_4,},
};

bool scixeAssembler::assembleFile(std::string file){
    symTab.clear();
    litTab.clear();
    progTab.clear();
    mTab.clear();
    extDefTab.clear();
    extRefTab.clear();
    modTab.clear();


    std::cout << "Assembling " << file << std::endl;

    //execute pass one and return the intermediate file
    std::string intFile = passOne(file);

    std::cout << "Pass 1 Completed" << std::endl;

    //if passOne returns nothing, then an error has occured and we shouldn't execute pass two
    if(intFile == ""){
        return 1;
    }

    //execute pass two and return its error value
    bool err = passTwo(intFile, file);

    std::cout << "Pass 2 Completed" << std::endl;

    return err;

}

typedef enum{
    COMMENT,
    WHITESPACE,
    TOKEN,
} passOne_pushdownStates;

char passOne_tokens[PASSONE_TOKEN_COUNT][PASSONE_TOKEN_BUFFER_SIZE];
passOne_pushdownStates passOne_state = WHITESPACE;
int passOne_lineCounter = 0;
int passOne_tokenNum = 0;
int passOne_tokenLength = 0;
int passOne_end = 0;

int LTORG_Encounter = 0;

int passOne_progBlock = 0;

int passOne_controlSect = 0;

int passOne_macroToggle = 0;
int passOne_currentMacro;
int passOneMacroNeeded = 1;
std::vector<std::string> currentMacroParameter;
std::vector<std::string> currentMacroParameterValue;

int scixeAssembler::macroProcessor(){
    passOneMacroNeeded = 1;

    int index = 0;
    std::vector<int> delimiters = {-1};
    std::vector<int> delType = {0};
    while(passOne_tokens[2][index] != '\0'){
        if(passOne_tokens[2][index] == '-'){
            delimiters.push_back(index);
            delType.push_back(1);
        } else if(passOne_tokens[2][index] == '+'){
            delimiters.push_back(index);
            delType.push_back(2);
        }
        index++;
    }
    delimiters.push_back(index);
    delType.push_back(0);

    std::vector<int> symbols;
    for(int j = 1; j < delimiters.size(); j++){

        int found = 0;

        char* buffer = (char*)malloc((delimiters[j] - delimiters[j - 1] + 1) * sizeof(char));
        int l = 0;
        for(int k = delimiters[j - 1] + 1; k < delimiters[j]; k++){
            *(buffer + l++) = passOne_tokens[2][k];
        }
        *(buffer + l) = '\0';

        if(strcmp(buffer, "*") == 0){

            symbols.push_back(symTab.size() - 1);
            found = 1;

        } else {

            for(int i = 0; i < symTab.size(); i++){
                if(strcmp(buffer, symTab[i].symbol.c_str()) == 0){
                    symbols.push_back(i);
                    found = 1;
                    break;
                }
            }

        }

        if(found == 0){
            // std::cerr << "ERROR: symbol " << buffer << " not found" << std::endl;
            // passOne_end = 2;
            free(buffer);
            passOneMacroNeeded = 0;
            return 0;
        }

        free(buffer);
    }

    int total;
    total = symTab[symbols[0]].locctr;
    for(int i = 1; i < delType.size() - 1; i++){
        if(delType[i] == 1){
            total -= symTab[symbols[i]].locctr;
        } else if(delType[i] == 2){
            total += symTab[symbols[i]].locctr;
        }
    }

    return total;
}

void scixeAssembler::passOne_EndLineFunc(FILE* outfile){
    int write = 1;

    passOne_lineCounter++;
    passOne_state = WHITESPACE;
    passOne_tokenNum = 0;
    passOne_tokenLength = 0;

    if(passOne_macroToggle == 1){

        if(strcmp(&passOne_tokens[1][0], "MEND") == 0){

            passOne_macroToggle = 0;

        } else {

            int nothing = 1;
            for(int i = 0; i < PASSONE_TOKEN_COUNT; i++){
                if(passOne_tokens[i][0] != '\0'){
                    nothing = 0;
                    break;
                }
            }

            if(nothing == 0){
                int size = mTab[passOne_currentMacro].data.size();
                mTab[passOne_currentMacro].data.resize(size + 1);
                for(int i = 0; i < PASSONE_TOKEN_COUNT; i++){
                    mTab[passOne_currentMacro].data[size].push_back(&passOne_tokens[i][0]);
                }
            }

        }

        write = 0;

    } else {

        //check for data in the label field after checking whether this is a macro
        if(strcmp(&passOne_tokens[1][0], "MACRO") == 0){

            passOne_macroToggle = 1;
            passOne_currentMacro = mTab.size();
            mTab.resize(passOne_currentMacro + 1);
            mTab[passOne_currentMacro].label = &passOne_tokens[0][0];
            
            int index = 0;
            int currentParameter = 0;
            mTab[passOne_currentMacro].parameters.resize(1);
            
            while(passOne_tokens[2][index] != '\0'){
                
                if(passOne_tokens[2][index] == ','){
                    mTab[passOne_currentMacro].parameters.resize(mTab[passOne_currentMacro].parameters.size() + 1);
                    currentParameter++;
                } else {
                    mTab[passOne_currentMacro].parameters[currentParameter] += passOne_tokens[2][index];
                }

                index++;
            }

        } else {
            if(passOne_tokens[0][0] != '\0'){
                
                int index = -1;
                
                for(int i = 0; i < symTab.size(); i++){
                    if(passOne_controlSect != symTab[i].controlSect && strcmp(&passOne_tokens[0][0], symTab[i].symbol.c_str()) == 0){
                        if (symTab[i].controlSect == passOne_controlSect) {
                            index = i;
                            break;
                        }
                    }
                }

                //make sure there are no duplicate symbols, then if not push the symbol to the end of the symTab
                if(index == -1){
                    symTab.push_back({&passOne_tokens[0][0], progTab[passOne_progBlock].locctr, passOne_progBlock, passOne_controlSect, 'R'});
                } else {
                    std::cerr << "ERROR: duplicate symbol " << &passOne_tokens[0][0] << " definition on line " << passOne_lineCounter << std::endl;
                    passOne_end = 2;
                    return;
                }
            }
        
            if(strcmp(&passOne_tokens[1][0], "START") == 0){

                progTab[passOne_progBlock].locctr = std::stoi(&passOne_tokens[2][0]);

            } else if(strcmp(&passOne_tokens[1][0], "END") == 0){

                passOne_end = 1;

            } else if(strcmp(&passOne_tokens[1][0], "BASE") == 0){
                //nothing needs to be done on pass 1 from what I can tell
            } else if(strcmp(&passOne_tokens[1][0], "EXTDEF") == 0){
                
                int index = 0;
                std::string s = "";
                while(passOne_tokens[2][index] != '\0'){
                    
                    if(passOne_tokens[2][index] == ','){
                        extDefTab.push_back({s, 0, passOne_controlSect});
                        s.clear();
                    } else {
                        s += passOne_tokens[2][index];
                    }

                    index++;

                }

                if (!s.empty()) {
                    extDefTab.push_back({s, 0, passOne_controlSect});
                }

                write = 0;

            } else if(strcmp(&passOne_tokens[1][0], "EXTREF") == 0){
                
                int index = 0;
                std::string s = "";
                while(passOne_tokens[2][index] != '\0'){
                    
                    if(passOne_tokens[2][index] == ','){
                        extRefTab.push_back({s, passOne_controlSect});
                        s.clear();
                    } else {
                        s += passOne_tokens[2][index];
                    }

                    index++;

                }

                if (!s.empty()) {
                    extRefTab.push_back({s, passOne_controlSect});
                }

                write = 0;
            
            } else if(strcmp(&passOne_tokens[1][0], "USE") == 0){

                int found = 0;
                for(int i = 0; i < progTab.size(); i++){
                    if(strcmp(&passOne_tokens[2][0], progTab[i].label.c_str()) == 0){
                        passOne_progBlock = i;
                        found = 1;
                        break;
                    }
                }
                if(found == 0){
                    progTab.push_back({&passOne_tokens[2][0], 0});
                    //may be correct?
                    passOne_progBlock = progTab.size() - 1;
                }

            } else if(strcmp(&passOne_tokens[1][0], "LTORG") == 0){

                for(int i = LTORG_Encounter; i < litTab.size(); i++){
                    litTab[i].address = progTab[passOne_progBlock].locctr;
                    progTab[passOne_progBlock].locctr += litTab[i].length;
                    litTab[i].block = passOne_progBlock;
                }
                LTORG_Encounter = litTab.size();

            } else if(strcmp(&passOne_tokens[1][0], "EQU") == 0){
                write = 0;

                int total = macroProcessor();

                symTab[symTab.size() - 1].locctr = total;

                //set as absolute address beacuse of EQU
                symTab[symTab.size() - 1].type = 'A';

            } else if(strcmp(&passOne_tokens[1][0], "CSECT") == 0){

                passOne_controlSect++;
                passOne_progBlock = 0;
                for(int i = 0; i < progTab.size(); i++){
                    progTab[passOne_progBlock].locctr = 0;
                }
                
            } else {

                //check for data in the opcode field
                if(passOne_tokens[1][0] != '\0'){

                    //check for extended format
                    int extended = 0;

                    if(passOne_tokens[1][0] == '+'){
                        extended = 1;
                    }

                    //find length for psudo-codes
                    if(strcmp(&passOne_tokens[1][0], "WORD") == 0){
                        progTab[passOne_progBlock].locctr += 3;
                    } else if(strcmp(&passOne_tokens[1][0], "RESW") == 0){
                        progTab[passOne_progBlock].locctr += 3 * std::stoi(passOne_tokens[2]);
                    } else if(strcmp(&passOne_tokens[1][0], "RESB") == 0){
                        progTab[passOne_progBlock].locctr += std::stoi(passOne_tokens[2]);
                    } else if(strcmp(&passOne_tokens[1][0], "BYTE") == 0){
                        std::string byteCalculation(passOne_tokens[2]);

                        int bytes = byteCalculation.length() - 3;

                        if (byteCalculation[0] == 'X') {
                            bytes = bytes / 2;
                        }

                        progTab[passOne_progBlock].locctr += bytes;
                    } else {

                        //find the optab entry for the opcode
                        int index = -1;

                        for(int i = 0; i < sizeof(opTab)/sizeof(scixeAsm_opCode); i++){
                            if(strcmp(&passOne_tokens[1][extended], opTab[i].mnemonic.c_str()) == 0){
                                index = i;
                                break;
                            }
                        }

                        //add the length of the instruction to the command
                        if(index > -1){

                            if(opTab[index].format == FORMAT_3_4){
                                if(extended){
                                    progTab[passOne_progBlock].locctr += 4;
                                } else {
                                    progTab[passOne_progBlock].locctr += 3;
                                }
                            } else {
                                progTab[passOne_progBlock].locctr += opTab[index].format;
                            }

                        } else {

                            for(int i = 0; i < mTab.size(); i++){
                                if(strcmp(&passOne_tokens[1][extended], mTab[i].label.c_str()) == 0){
                                    index = i;
                                    break;
                                }
                            }

                            if(index > -1){

                                currentMacroParameter.clear();
                                for(int i = 0; i < mTab[index].parameters.size(); i++){
                                    currentMacroParameter.push_back(mTab[index].parameters[i]);
                                }

                                currentMacroParameterValue.clear();
                                currentMacroParameterValue.resize(mTab[index].parameters.size());
                                int index1 = 0;
                                int parameter = 0;
                                while(passOne_tokens[2][index1] != '\0'){
                                    if(passOne_tokens[2][index1] == ','){
                                        parameter++;
                                    } else {
                                        currentMacroParameterValue[parameter] += passOne_tokens[2][index1];
                                    }
                                    index1++;
                                }

                                for(int i = 0; i < mTab[index].data.size(); i++){

                                    if(i == 0){
                                        mTab[index].data[0][0] = &passOne_tokens[0][0];
                                    }
                                    
                                    for(int j = 0; j < PASSONE_TOKEN_COUNT; j++){
                                        strcpy(&passOne_tokens[j][0], mTab[index].data[i][j].c_str());
                                    }

                                    std::string s = "";
                                    std::string endS = "";
                                    int andToggle = 0;
                                    int index2 = 0;
                                    int andLocation = 0;
                                    while(passOne_tokens[2][index2] != '\0'){
                                        
                                        if(andToggle == 2){
                                            endS += passOne_tokens[2][index2];
                                        } else if(andToggle == 1) {
                                            if(
                                                ('a' <= passOne_tokens[2][index2] && 'z' >= passOne_tokens[2][index2]) ||
                                                ('A' <= passOne_tokens[2][index2] && 'Z' >= passOne_tokens[2][index2]) ||
                                                ('0' <= passOne_tokens[2][index2] && '9' >= passOne_tokens[2][index2])
                                            ){
                                                s += passOne_tokens[2][index2];
                                            } else {
                                                andToggle = 2;
                                                endS += passOne_tokens[2][index2];
                                            }
                                        } else if(andToggle == 0) {
                                            if(passOne_tokens[2][index2] == '&'){
                                                andToggle = 1;
                                                s += '&';
                                                andLocation = index2;
                                            }
                                        }

                                        index2++;
                                    }

                                    for(int i = 0; i < currentMacroParameter.size(); i++){
                                        if(strcmp(currentMacroParameter[i].c_str(), s.c_str()) == 0){

                                            const char* sptr = currentMacroParameterValue[i].c_str();
                                            const char* endsptr = endS.c_str();

                                            int index3 = 0;
                                            while(*(sptr + index3) != '\0'){
                                                passOne_tokens[2][index3 + andLocation] = *(sptr + index3);
                                                index3++;
                                            }
                                            
                                            int index4 = 0;
                                            while(*(endsptr + index4) != '\0'){
                                                passOne_tokens[2][index4 + andLocation + index3] = *(endsptr + index4);
                                                index4++;
                                            }

                                            passOne_tokens[2][index4 + andLocation + index3] = '\0';

                                        }
                                    }

                                    int total = macroProcessor();
                                    if(passOneMacroNeeded == 1){
                                        sprintf(&passOne_tokens[2][0], "%d", total);
                                    }

                                    passOne_EndLineFunc(outfile);

                                }

                            } else {

                                std::cerr << "ERROR: mnemonic " << &passOne_tokens[1][0] << " not found" << std::endl;
                                passOne_end = 2;
                                return;

                            }
                        }

                    }
                }
            }

            if(passOne_tokens[2][0] == '='){
                int found = 0;
                for(int i = 0; i < litTab.size(); i++){
                    if(strcmp(litTab[i].name.c_str(), &passOne_tokens[2][0]) == 0){
                        found = 1;
                        break;
                    }
                }
                if(found == 0){
                    int value = 0;
                    int length = 0;

                    if(passOne_tokens[2][1] == 'X'){
                        char* endptr;
                        value = strtol(&passOne_tokens[2][3], &endptr, 16);
                        length = ceil((int)(endptr - &passOne_tokens[2][3]) / 2);
                    } else if(passOne_tokens[2][1] == 'C'){
                        int i = 2;
                        while(passOne_tokens[2][++i] != '\''){
                            value <<= 8;
                            value += passOne_tokens[2][i];
                            length++;
                        }
                        if(i >= PASSONE_TOKEN_BUFFER_SIZE){
                            std::cerr << "ERROR: matching \' not found on litteral in line " << passOne_lineCounter << std::endl;
                            passOne_end = 2;
                            return;
                        }
                    }

                    litTab.push_back({&passOne_tokens[2][0], value, length, 0});
                }
            }

            //write tokens to file seperated with spaces
            if(write = 1){
                int emptyCount = 0;

                for(int i = 0; i < PASSONE_TOKEN_COUNT; i++){
                    if(passOne_tokens[i][0] == '\0'){
                        emptyCount++;
                    } else {
                        fprintf(outfile, "%s ", &passOne_tokens[i][0]);
                    }
                }

                if(emptyCount < PASSONE_TOKEN_COUNT) fprintf(outfile, "\n");
            }

        }
    }

    for(int i = 0; i < PASSONE_TOKEN_COUNT; i++){
        passOne_tokens[i][0] = '\0';
    }
}

std::string scixeAssembler::passOne(std::string file){

    progTab.push_back({"", 0});

    //open file to read from
    FILE* inFile = fopen((FILES_PATH "assembly/" + file).c_str(), "r");
    if(inFile == NULL){
        std::cerr << "ERROR: assembly file " << file << " not found" << std::endl;
        return "";
    }

    //open file to read into
    std::string outFileLocation = FILES_PATH "out/" + file.substr(0, file.find(".")) + ".txt";
    FILE* outFile = fopen(outFileLocation.c_str(), "w");
    if(outFile == NULL){
        std::cerr << "ERROR: pass one output file for " << file << " could not be created" << std::endl;
        fclose(inFile);
        return "";
    }

    char nextChar;

    while((nextChar = fgetc(inFile)) != EOF && passOne_end == 0){
        switch(passOne_state){

            //if we are reading a comment, check for the new line character, otherwise do nothing.
            case COMMENT:

                if(nextChar == '\n'){

                    passOne_EndLineFunc(outFile);

                }

            break;
            
            //if we are reading a token, read in every token of that character unless its whitespace, a new line, or a hash symbol.
            case TOKEN:

                if(nextChar >= '!' && nextChar <= 'z'){

                    if(nextChar == '.'){

                        passOne_tokens[passOne_tokenNum][passOne_tokenLength] = '\0';
                        passOne_state = COMMENT;

                    } else {

                        passOne_tokens[passOne_tokenNum][passOne_tokenLength++] = nextChar;

                    }

                } else if(nextChar == '\n'){

                    passOne_tokens[passOne_tokenNum][passOne_tokenLength] = '\0';
                    passOne_EndLineFunc(outFile);

                } else {

                    passOne_tokens[passOne_tokenNum][passOne_tokenLength] = '\0';
                    passOne_tokenNum++;
                    passOne_tokenLength = 0;
                    passOne_state = WHITESPACE;

                }

            break;

            //if we are reading whitespace, continue disregarding whitespace until we get to something that isn't whitespace.
            case WHITESPACE:

                if(nextChar >= '!' && nextChar <= 'z'){

                    if(nextChar == '.'){

                        passOne_state = COMMENT;

                    } else {
                        
                        passOne_state = TOKEN;
                        passOne_tokens[passOne_tokenNum][passOne_tokenLength++] = nextChar;

                    }

                } else if(nextChar == '\n'){

                    passOne_EndLineFunc(outFile);

                } else if(nextChar == '\t'){

                    passOne_tokenNum++;

                }

            break;

        }
    
    }

    if(passOne_end == 0) passOne_EndLineFunc(outFile);

    int blockStartLocation = 0;

    for(int i = 0; i < progTab.size(); i++){
        progTab[i].start = blockStartLocation;
        blockStartLocation += progTab[i].locctr;
    }

    for(int i = LTORG_Encounter; i < litTab.size(); i++){
        litTab[i].address = blockStartLocation;
        blockStartLocation += litTab[i].length;
    }

    passOne_lineCounter = 0;
    passOne_end = 0;

    if(passOne_end == 2){
        fclose(inFile);
        fclose(outFile);
        return "";
    }

    for(int i = 0; i < extDefTab.size(); i++){
        for(int j = 0; j < symTab.size(); j++){
            if(strcmp(extDefTab[i].label.c_str(), symTab[j].symbol.c_str()) == 0){
                extDefTab[i].locctr = symTab[j].locctr;
            }
        }
    }

    //close files
    fclose(outFile);
    fclose(inFile);

    LTORG_Encounter = 0;
    passOne_progBlock = 0;
    passOne_controlSect = 0;
    passOne_macroToggle = 0;

    //return outfile name
    return outFileLocation;

}

bool scixeAssembler::passTwo(std::string file, std::string filename){

    int LOCCTR = 0;
    int addressLength = 0;

    //control text records
    bool flushTextRecord = false;

    //for program blocks
    int currentProgramBlock = 0;
    std::vector<int> blockLOCCTR;

    //set up vector
    for (int k = 0; k < progTab.size(); k++) {
        blockLOCCTR.push_back(0);
    }

    //for control sections
    int currentControlSection = 0;

    //for base relative
    int baseRegister = 0;

    //for literals (address in LitTab)
    std::vector<int> litPool;

    std::ifstream intFile(file);
    if(!intFile){
        std::cerr << "ERROR: file not found" << std::endl;
        return "";
    }

    //output files
    std::string listingPath = "out/" + filename + "listing.txt";
    std::string objectProgramPath = "out/" + filename + "object-program.txt";

    std::ofstream listing(FILES_PATH + listingPath);
    std::ofstream objectProgram(FILES_PATH + objectProgramPath);

    std::string line;
    std::vector<std::string> lines;
    int currentLine = 0;

    while(getline(intFile,line)) {
        lines.push_back(line);
    }

    //catch seg fault
    if (lines.empty()) {
        std::cout << "No lines in intermediate file" << std::endl;
        return 1;
    }

    std::string token = "";
    std::vector<std::string> tokens;
    std::istringstream iss(lines[0]);

    //get tokens
    while (iss >> token) {
        tokens.push_back(token);
    }

    std::string opcode = "";
    int opcodeLoc = 0;
    std::string start = "000000";

    if (tokens.size() <= 2) {
        //opcode is first
        opcode = tokens[0];
        opcodeLoc = 0;
    } else {
        opcode = tokens[1];
        opcodeLoc = 1;
    }

    //if OPCODE == "START"
    if (opcode == "START") {

        //write listing line
        listing << lines[0] << std::endl;
        //read next input line
        currentLine += 1;

        start = tokens[opcodeLoc + 1];
        
        if (start.length() < 6) {
            start.insert(0, 6 - start.length(), '0');
        }

        LOCCTR = stoi(start);
    }

    //length is last in file
    int length = 0;
    for (int k = 0; k < progTab.size(); k++) {
        length += progTab[k].locctr;
    }

    lines.pop_back();

    //write Header record to object program
    std::string headerFileName = filename;
    headerFileName.resize(headerFileName.length() - 4);
    
    std::transform(headerFileName.begin(), headerFileName.end(), headerFileName.begin(), ::toupper);

    objectProgram << "H" << headerFileName << " " << start
    << std::setw(6) << std::setfill('0') << std::hex << std::uppercase << length << std::endl;

    //Initialize and D or R records for the first CSECT
    bool hasDRecord = false;
    std::stringstream defineRecord;
    defineRecord << "D";
    for (int k = 0; k < extDefTab.size(); k++) {
        if (extDefTab[k].controlSect == currentControlSection) {
            defineRecord << std::setw(6) << std::left << std::setfill(' ') << extDefTab[k].label
            << std::setw(6) << std::right << std::setfill('0') << std::hex << std::uppercase << extDefTab[k].locctr;
            hasDRecord = true;
        }
    }
    defineRecord << std::endl;

    if (hasDRecord) {
        objectProgram << defineRecord.str();
    }

    bool hasRRecord = false;
    std::stringstream referRecord;
    referRecord << "R";
    for (int k = 0; k < extRefTab.size(); k++) {
        if (extRefTab[k].controlSect == currentControlSection) {
            referRecord << std::left << std::setw(6) << std::setfill(' ') << extRefTab[k].label;
            hasRRecord = true;
        }
    }
    referRecord << std::endl;

    if (hasRRecord) {
        objectProgram << referRecord.str();
    }

    int currentLength = 0x00;
    int currentTextRecordStart = 0;
    std::stringstream currentTextRecord;

    //while OPCODE != "END"
    for (int k = currentLine; k < lines.size(); k++) {

        int operandAddress;
        bool isExternalRef = false;

        token = "";
        tokens.clear();
        std::istringstream iss(lines[k]);

        //get tokens
        while (iss >> token) {
            tokens.push_back(token);
        }

        if (tokens.size() <= 2) {
            //opcode is first
            opcode = tokens[0];
            opcodeLoc = 0;

            //handle case of CSECT
            if (tokens.size() == 2 && tokens[1] == "CSECT") {
                opcode = tokens[1];
                opcodeLoc = 1;
            }

        } else {
            opcode = tokens[1];
            opcodeLoc = 1;
        }

        //check if any symbol (ex. RSUB)
        bool hasSymbol = true;
        if (tokens.size() - (opcodeLoc + 1) == 0) {
            hasSymbol = false;
        }

        //object code
        int objectCode = 0x00;
        int objectCodeSize = 6; //6 half bytes
        bool hasObjectCode = true;
        bool showAddress = false;

        int currentAddress = LOCCTR;

        //imediate addressing
        bool isImmediateAddrSymbol = false;

        //literal pool
        bool isLTORG = false;

        //tells to write R/D for CSECT
        bool isCSECT = false;

        //check for base relative
        if (opcode == "BASE") {
            hasObjectCode = false;

            std::string baseSymbol = tokens[opcodeLoc + 1];
            for (int l = 0; l < symTab.size(); l++) {
                if (symTab[l].symbol == baseSymbol) {
                    baseRegister = progTab[symTab[l].progBlock].start + symTab[l].locctr;
                    break;
                }
            }
        }

        //if this is not a comment line
        if (tokens[0] != ".") {

            //current opcode info
            scixeAsm_instructionFormats format;
            int code = 0;

            //check for extended, then continue
            int e = 0;

            //check for extended
            if (opcode[0] == '+') {
                e = 1;
                opcode = opcode.substr(1); //remove the +
            }

            //search OPTAB for OPCODE
            bool found = false;
            for (int j = 0; j < sizeof(opTab) / sizeof(opTab[0]); j++) {
                if (opTab[j].mnemonic == opcode) {
                    found = true;
                    format = opTab[j].format;
                    code = opTab[j].code;
                }
            }

            //if opcode found
            if (found) {

                //format 3/4
                int n = 1;
                int i = 1;
                int x = 0;
                // int e = 0;

                //registers
                int r1 = 0;
                int r2 = 0;

                //check for modification records
                if (hasSymbol) {
                    int symbolLoc = opcodeLoc + 1;
                    std::string symbol = tokens[symbolLoc];

                    for (int k = 0; k < extRefTab.size(); k++) {
                        if (symbol == extRefTab[k].label && extRefTab[k].controlSect == currentControlSection) {
                            //add mod record

                            int modlength = 5;

                            modTab.push_back({currentAddress + 1, modlength, '+', symbol});

                            operandAddress = 0x00;
                            isExternalRef = true;

                            break;

                        } else if (symbol.find(",") != std::string::npos) {
                            //split on ,
                            std::vector<std::string> csv;
                            std::stringstream ss(tokens[symbolLoc]);
                            std::string value;

                            while (std::getline(ss, value, ',')) {
                                csv.push_back(value);
                            }

                            if ((csv[0] == extRefTab[k].label) && extRefTab[k].controlSect == currentControlSection) {
                                //add mod record

                                int modlength = 5;

                                modTab.push_back({currentAddress + 1, modlength, '+', csv[0]});

                                operandAddress = 0x00;
                                isExternalRef = true;

                                break;
                            }
                        }
                    }
                }

                //if there is a symbol in OPERAND field
                if (hasSymbol) {
                    int symbolLoc = opcodeLoc + 1;
                    std::string symbol = tokens[symbolLoc];

                    bool isSymbol = true;

                    //if format 2,
                    bool isFormat2 = false;
                    for (int k = 0; k < sizeof(opTab) / sizeof(opTab[0]); k++) {
                        if (opTab[k].mnemonic == opcode) {
                            if (opTab[k].format == FORMAT_2) {
                                isFormat2 = true;
                            }
                            break;
                        }
                    }

                    //if (tokens[symbolLoc].find(',') != std::string::npos) {
                    if (isFormat2) {
                        
                        //if a comma
                        if(tokens[symbolLoc].find(',') != std::string::npos) {
                            //has a comma
                            //split on comma
                            std::vector<std::string> csv;
                            std::stringstream ss(tokens[symbolLoc]);
                            std::string value;

                            while (std::getline(ss,value,',')) {
                                csv.push_back(value);
                            }

                            //make sure it is not registers
                            if (csv[0] == "A" || csv[0] == "X" || csv[0] == "L" || csv[0] == "PC" || csv[0] == "SW" || csv[0] == "B" || csv[0] == "S" || csv[0] == "F" || csv[0] == "T") {
                                //register
                                isSymbol = false;

                                //register 1 code
                                if (csv[0] == "A") {
                                    r1 = 0;
                                } else if (csv[0] == "X") {
                                    r1 = 1;
                                } else if (csv[0] == "L") {
                                    r1 = 2;
                                } else if (csv[0] == "PC") {
                                    r1 = 8;
                                } else if (csv[0] == "SW") {
                                    r1 = 9;
                                } else if (csv[0] == "B") {
                                    r1 = 3;
                                } else if (csv[0] == "S") {
                                    r1 = 4;
                                } else if (csv[0] == "T") {
                                    r1 = 5;
                                } else if (csv[0] == "F") {
                                    r1 = 6;
                                }

                                //register 2 code
                                if (csv[1] == "A") {
                                    r2 = 0;
                                } else if (csv[1] == "X") {
                                    r2 = 1;
                                } else if (csv[1] == "L") {
                                    r2 = 2;
                                } else if (csv[1] == "PC") {
                                    r2 = 8;
                                } else if (csv[1] == "SW") {
                                    r2 = 9;
                                } else if (csv[1] == "B") {
                                    r2 = 3;
                                } else if (csv[1] == "S") {
                                    r2 = 4;
                                } else if (csv[1] == "T") {
                                    r2 = 5;
                                } else if (csv[1] == "F") {
                                    r2 = 6;
                                }
                            }

                        } else {
                            //no comma,
                            //only 1 register

                            isSymbol = false;

                            std::string value = tokens[symbolLoc];

                            if (value == "A") {
                                r1 = 0;
                            } else if (value == "X") {
                                r1 = 1;
                            } else if (value == "L") {
                                r1 = 2;
                            } else if (value == "PC") {
                                r1 = 8;
                            } else if (value == "SW") {
                                r1 = 9;
                            } else if (value == "B") {
                                r1 = 3;
                            } else if (value == "S") {
                                r1 = 4;
                            } else if (value == "T") {
                                r1 = 5;
                            } else if (value == "F") {
                                r1 = 6;
                            }

                            r2 = 0;
                        }
                    }

                    //check for index addressing
                    if (isFormat2 == false) {
                        //if comma index addressing
                        if(tokens[symbolLoc].find(',') != std::string::npos) {
                            //has a comma
                            //split on comma
                            std::vector<std::string> csv;
                            std::stringstream ss(tokens[symbolLoc]);
                            std::string value;

                            while (std::getline(ss,value,',')) {
                                csv.push_back(value);
                            }

                            symbol = csv[0];

                            if (csv[1] == "X") {
                                x = 1;
                            }
                        }
                    }

                    //check for literals
                    if (tokens[symbolLoc][0] == '=') {
                        //literal
                        isSymbol = false;

                        bool isLitFound = false;
                        int litIndex = 0;
                        for (int k = 0; k < litTab.size(); k++) {
                            if (tokens[symbolLoc] == litTab[k].name) {
                                isLitFound = true;
                                litIndex = k;
                                operandAddress = progTab[litTab[k].block].start + litTab[k].address;
                                break;
                            }
                        }

                        if (isLitFound) {
                            //add to litPool
                            bool isAlreadyInPool = false;
                            for (int k = 0; k < litPool.size(); k++) {
                                if (litPool[k] == litIndex) {
                                    //do not add
                                    isAlreadyInPool = true;
                                    break;
                                }
                            }

                            if (!isAlreadyInPool) {
                                litPool.push_back(litIndex);
                            }

                        } else {
                            std::cout << "Literal: " << tokens[symbolLoc] << " not found in LitTab" << std::endl;
                        }
                    
                    } else if (tokens[symbolLoc][0] == '#' || tokens[symbolLoc][0] == '@' || std::isdigit(tokens[symbolLoc][0])) {
                        isSymbol = false;

                        if (tokens[symbolLoc][0] == '#') {
                            //immediate
                            n = 0;
                            i = 1;

                            //set operand address to value of number
                            //get substring
                            std::string numStr = tokens[symbolLoc].substr(1);

                            //if it is a number
                            if (std::isdigit(numStr[0])) {
                                //string to int
                                operandAddress = std::stoi(numStr);

                            } else {
                                bool isFound = false;
                                int k = 0;
                                while (!isFound) {
                                    if (symTab[k].symbol == numStr) {
                                        isFound = true;
                                        isImmediateAddrSymbol = true;

                                        //if from EQU, dont add progTab
                                        if (symTab[k].type == 'A') {
                                            operandAddress = symTab[k].locctr;

                                        } else {
                                            operandAddress = progTab[symTab[k].progBlock].start + symTab[k].locctr;
                                        }
                                    }

                                    k++;

                                    if (k >= symTab.size()) {
                                        //not found
                                        isFound = true;
                                        operandAddress = 0x00;
                                    }
                                }
                            }
                        }
                        else if (tokens[symbolLoc][0] == '@') {
                            //indirect
                            n = 1;
                            i = 0;

                            //get substring
                            std::string symbolName = tokens[symbolLoc].substr(1);
                            
                            //search symTab
                            bool isFound = false;
                            int index = 0;
                            while (!isFound) {
                                if (symTab[index].symbol == symbolName) {
                                    operandAddress = progTab[symTab[index].progBlock].start + symTab[index].locctr;
                                    isFound = true;
                                }
                                
                                if (index >= symTab.size() - 1) {
                                    isFound = true;
                                    operandAddress = 0x00; //symbol not found
                                }

                                index++;
                            }
                        }
                    }

                    if (isSymbol && !isExternalRef) {
                        //search symTab for OPERAND

                        bool found = false;
                        int symbolIndex;
                        for (int j = 0; j < symTab.size(); j++) {
                            if (symTab[j].symbol == symbol && symTab[j].controlSect == currentControlSection) {
                                found = true;
                                symbolIndex = j;
                                break;
                            }
                        }

                        if (found) {
                            //if found
                            //store symbol value as operand address
                            operandAddress = progTab[symTab[symbolIndex].progBlock].start + symTab[symbolIndex].locctr; 

                        } else if (tokens[symbolLoc][0] == '*') {
                            //expression

                            if (tokens[symbolLoc].length() == 1) {
                                operandAddress = currentAddress;
                            } else {
                                std::string expStr = tokens[symbolLoc].substr(2, tokens[symbolLoc].length() - 2);
                                int expOperand = std::stoi(expStr);

                                if (tokens[symbolLoc][1] == '-') {
                                    operandAddress = currentAddress - expOperand;
                                } else {
                                    operandAddress = currentAddress + expOperand;
                                }
                            }

                        } else {
                        //else
                            //store 0 as operand address
                            operandAddress = 0x00;
                            //set error flag (undefined symbol)
                            std::cout << "Undefined symbol: " << symbol << " in line: " << tokens[opcodeLoc] << " " << symbol << std::endl;
                            //return 1;
                        }
                    }

                } else {
                    //no symbol here
                }

                //assemble the object code instruction
                if (format == FORMAT_1) {
                    objectCode = code;
                    objectCodeSize = 2;
                    addressLength = 1;
                    LOCCTR += addressLength;
                }
                else if (format == FORMAT_2) {
                    objectCodeSize = 4;
                    objectCode = code;
                    objectCode <<= 4;
                    objectCode += r1;
                    objectCode <<= 4;
                    objectCode += r2;
                    addressLength = 2;
                    LOCCTR += addressLength;
                }
                else if (format == FORMAT_3_4) {

                    objectCodeSize = 6;
                    addressLength = 3;
                    objectCode = code;
                    //cut last two
                    objectCode >>= 2;
                    //n i x b p e
                    int b = 0;
                    int p = 1;
                    objectCode <<= 1;
                    objectCode += n;
                    objectCode <<= 1;
                    objectCode += i;
                    objectCode <<= 1;
                    objectCode += x;

                    int disp;
                    //if e == 1
                    if (e == 1) {
                        objectCodeSize = 8;
                        addressLength = 4;
                        //disp = TA is Target address
                        disp = operandAddress;

                        //dont forget b and p and e
                        objectCode <<= 3;
                        objectCode += 1;

                        //extend by 8 bits
                        objectCode <<= 20;
                        objectCode += disp;

                    } else {
                        //non-extended
                        //always start with PC-relative

                        //deal with immediate addressing
                        if (n == 0 && i == 1 && isImmediateAddrSymbol == false) {
                            disp = operandAddress;
                            p = 0;
                            b = 0;

                        } else if (!hasSymbol) {
                            //no symbol
                            p = 0;
                            b = 0;
                            disp = 0x00;

                        } else {
                            //disp = TA - PC
                            int pc = currentAddress + 3;
                            disp = operandAddress - pc;

                            //if not between -2048 <= disp <= 2047
                            if (disp > 2047 || disp < -2048) {
                                //move to base relative
                                //disp = TA - B
                                disp = operandAddress - baseRegister;

                                b = 1;
                                p = 0;
                            }
                        }

                        
                        objectCode <<= 1;
                        objectCode += b;
                        objectCode <<= 1;
                        objectCode += p;
                        objectCode <<= 1;
                        objectCode += e;
                        objectCode <<= 12;
                        objectCode += (disp & 0xFFF); //makes sure negatives dont affect the rest of the object code

                    }

                    LOCCTR += addressLength;
                }

            //else if OPCODE == "BTYE" or "WORD"
            } else if (opcode == "BYTE" || opcode == "WORD") {
                //convert constant to object code
                //C'',X'', or number
                if (tokens[opcodeLoc + 1][0] == 'X') {
                    //convert to hex
                    //get substring
                    std::string hex = tokens[opcodeLoc + 1].substr(2, tokens[opcodeLoc + 1].length() - 3);

                    //set object code
                    objectCode = std::stoi(hex, nullptr, 16);

                    //set LOCCTR and addressLength
                    addressLength = hex.length() / 2; // every two bytes per byte
                    objectCodeSize = hex.length();
                    LOCCTR += addressLength;

                } else if (tokens[opcodeLoc + 1][0] == 'C') {
                    //convert characters
                    //substring
                    std::string chars = tokens[opcodeLoc + 1].substr(2, tokens[opcodeLoc + 1].length() - 3);

                    objectCode = 0;
                    for (int k = 0; k < chars.length(); k++) {
                        objectCode <<= 8; //shift to fit
                        objectCode += static_cast<unsigned char>(chars[k]);
                    }

                    addressLength = chars.length();
                    objectCodeSize = chars.length() * 2;
                    LOCCTR += addressLength;

                } else if (std::isdigit(tokens[opcodeLoc + 1][0])){
                    //number
                    int num = std::stoi(tokens[opcodeLoc + 1]);

                    objectCode = num;
                    objectCodeSize = 6;
                    addressLength = 3;
                    LOCCTR += 3;
                }

                //check for modification records
                std::string symbol = tokens[opcodeLoc + 1];
                for (int k = 0; k < extRefTab.size(); k++) {
                    if (symbol == extRefTab[k].label) {
                        //add mod record

                        int modlength = 6;

                        modTab.push_back({currentAddress + 1, modlength, '+', symbol});

                        break;

                    } else if (symbol.find("+") != std::string::npos) {
                        //split on +
                        std::vector<std::string> csv;
                        std::stringstream ss(tokens[opcodeLoc + 1]);
                        std::string value;

                        while (std::getline(ss, value, '+')) {
                            csv.push_back(value);
                        }

                        int modlength = 6;

                        if (csv[0] == extRefTab[k].label) {
                            //add mod record

                            modTab.push_back({currentAddress + 1, modlength, '+', csv[0]});

                            break;
                        }

                        if (csv[1] == extRefTab[k].label) {
                            //add mod record

                            modTab.push_back({currentAddress + 1, modlength, '+', csv[1]});

                            break;
                        }
                    } else if (symbol.find("-") != std::string::npos) {
                        //split on +
                        std::vector<std::string> csv;
                        std::stringstream ss(tokens[opcodeLoc + 1]);
                        std::string value;

                        while (std::getline(ss, value, '-')) {
                            csv.push_back(value);
                        }

                        int modlength = 6;

                        if (csv[0] == extRefTab[k].label && extRefTab[k].controlSect == currentControlSection) {
                            //add mod record

                            modTab.push_back({currentAddress + 1, modlength, '+', csv[0]});

                        }

                        if (csv[1] == extRefTab[k].label && extRefTab[k].controlSect == currentControlSection) {
                            //add mod record

                            modTab.push_back({currentAddress + 1, modlength, '-', csv[1]});

                        }
                    }
                }


            } else if (opcode == "RESW") {
                hasObjectCode = false;
                showAddress = true;
                LOCCTR += 3 * std::stoi(tokens[opcodeLoc + 1]); //3 bytes per word
            
            } else if (opcode == "RESB") {
                hasObjectCode = false;
                showAddress = true;
                LOCCTR += std::stoi(tokens[opcodeLoc + 1]); //1 byte

            } else if (opcode == "LTORG") {
                hasObjectCode = false;
                isLTORG = true;
            
            } else if (opcode == "USE") {
                hasObjectCode = false;
                flushTextRecord = true;
                int progBlockToSwitch = 0;

                //find which prog block
                for (int k = 0; k < progTab.size(); k++) {
                    if (tokens[opcodeLoc + 1] == progTab[k].label) {
                        progBlockToSwitch = k;
                        break;
                    }
                }

                //save state for block
                blockLOCCTR[currentProgramBlock] = LOCCTR;

                //load up previous state
                currentProgramBlock = progBlockToSwitch;
                LOCCTR = blockLOCCTR[progBlockToSwitch];
            
            } else if (opcode == "CSECT") {
                hasObjectCode = false;
                currentControlSection += 1;
                isCSECT = true;

            } else {
                hasObjectCode = false;
            }

            //if object code will not fit into the current Text record
            if ((currentLength + addressLength > 30) || flushTextRecord || isLTORG || isCSECT) {
                flushTextRecord = false;

                if (!currentTextRecord.str().empty()) {
                    //write text record
                    objectProgram << "T"
                    << std::setw(6) << std::right << std::setfill('0') << std::hex << std::uppercase << currentTextRecordStart
                    << std::setw(2) << std::right << std::setfill('0') << std::hex << std::uppercase << currentLength
                    << currentTextRecord.str() << std::endl;

                    currentLength = 0x00;
                    currentTextRecord.str("");
                    currentTextRecord.clear();
                }
            }
            
            if (hasObjectCode) {
                //add object code to Text record
                if (currentLength == 0) {
                    currentTextRecordStart = progTab[currentProgramBlock].start + currentAddress;
                }
                currentTextRecord << std::setw(objectCodeSize) << std::right << std::setfill('0') << std::hex << std::uppercase << objectCode;

                currentLength += addressLength;
            }
        }

        //write listing line (address, label, opcode, operand, object code)
        std::stringstream ss;

        //print current address if has object code
        if (hasObjectCode || showAddress) {
            ss << std::setw(6) << std::right << std::setfill('0') << std::hex << std::uppercase << progTab[currentProgramBlock].start + currentAddress << " ";
            listing << ss.str();
        } else {
            ss << std::setw(7) << std::setfill(' ') << " ";
            listing << ss.str();
        }

        if (tokens.size() == 2) {
            tokens.insert(tokens.begin(), " ");
        
        } else if (tokens.size() == 1) {
            tokens.insert(tokens.begin(), " ");
        }

        for (int j = 0; j < tokens.size(); j++) {
            listing << std::left << std::setw(9) << std::setfill(' ') << tokens[j] << " ";
        }

        if (tokens.size() == 1) {
            tokens.insert(tokens.begin(), " ");
        }

        if (hasObjectCode) {
            //convert byte to num
            std::stringstream humanReadableObjCode;
            humanReadableObjCode << std::setw(objectCodeSize) << std::right << std::setfill('0') << std::hex << std::uppercase << static_cast<int>(objectCode);
            listing << humanReadableObjCode.str() << std::endl;
        } else {
            listing << std::endl;
        }

        // deal with LTORG
        if (isLTORG) {
            isLTORG = false;
            //create a text record for litpool
            int totalLength = 0;

            if (litPool.empty() == false) {
                for (int d = 0; d < litPool.size(); d++) {
                    //sum length
                    totalLength += litTab[litPool[d]].length;
                }
                
                //write Text record to object program
                //initialize new Text record
                objectProgram << "T";
                objectProgram << std::setw(6) << std::right << std::setfill('0') << std::hex << std::uppercase << progTab[currentProgramBlock].start + currentAddress;
                objectProgram << std::setw(2) << std::right << std::setfill('0') << std::hex << std::uppercase << totalLength;

                for (int d = 0; d < litPool.size(); d++) {
                    objectProgram << std::setw(litTab[litPool[d]].length * 2) << std::right << std::setfill('0') << std::hex << std::uppercase << litTab[litPool[d]].value;

                    //write listing lines
                    //LOC * name value
                    std::stringstream ss;
                    ss << std::setw(6) << std::right << std::setfill('0') << std::hex << std::uppercase << progTab[currentProgramBlock].start + currentAddress << " ";
                    listing << ss.str();

                    listing << std::left << std::setw(9) << std::setfill(' ') << "*" << " ";
                    listing << std::left << std::setw(9) << std::setfill(' ') << litTab[litPool[d]].name << " ";
                    listing << std::left << std::setw(10) << std::setfill(' ') << " ";

                    std::stringstream humanReadableObjCode;
                    humanReadableObjCode << std::setw(litTab[litPool[d]].length * 2) << std::right << std::setfill('0') << std::hex << std::uppercase << litTab[litPool[d]].value;
                    listing << humanReadableObjCode.str() << std::endl;

                    currentAddress += litTab[litPool[d]].length;
                }
                objectProgram << std::endl;
            }

            LOCCTR += totalLength; //bytes
            litPool.clear();
        }

        //deal with new H, D, R records
        if (isCSECT) {

            if (!modTab.empty()) {
                //modification record for previous and E record
                std::stringstream modificationRecord;
                for (int k = 0; k < modTab.size(); k++) {
                    //make modifications
                    modificationRecord << "M"
                    << std::setw(6) << std::right << std::setfill('0') << std::hex << modTab[k].address
                    << std::setw(2) << std::right << std::setfill('0') << std::hex << modTab[k].length
                    << std::hex << modTab[k].flag
                    << std::setw(6) << std::left << std::setfill(' ') << std::hex << modTab[k].symbol << std::endl;
                }

                objectProgram << modificationRecord.str();

                modTab.clear();
            }

            objectProgram << "E";

            if (currentControlSection == 1) {
                objectProgram << "000000";
            }

            objectProgram << std::endl;

            isCSECT = false;
            length = 0;
            LOCCTR = 0;

            objectProgram << std::endl << std::endl; // new line
            objectProgram << "H" << std::setw(6) << std::setfill(' ') << std::left << tokens[1] << start
            << std::setw(6) << std::right << std::setfill('0') << std::hex << std::uppercase << length << std::endl;

            //Initialize and D or R records for the first CSECT
            bool hasDRecord = false;
            std::stringstream defineRecord;
            defineRecord << "D";
            for (int k = 0; k < extDefTab.size(); k++) {
                if (extDefTab[k].controlSect == currentControlSection) {
                    defineRecord << std::setw(6) << std::left << std::setfill(' ') << extDefTab[k].label
                    << std::setw(6) << std::right << std::setfill('0') << std::hex << std::uppercase << extDefTab[k].locctr;
                    hasDRecord = true;
                }
            }
            defineRecord << std::endl;

            if (hasDRecord) {
                objectProgram << defineRecord.str();
            }

            bool hasRRecord = false;
            std::stringstream referRecord;
            referRecord << "R";
            for (int k = 0; k < extRefTab.size(); k++) {
                if (extRefTab[k].controlSect == currentControlSection) {
                    referRecord << std::left << std::setw(6) << std::setfill(' ') << extRefTab[k].label;
                    hasRRecord = true;
                }
            }
            referRecord << std::endl;

            if (hasRRecord) {
                objectProgram << referRecord.str();
            }
        }

        //read next input line
    }

    //write last Text record to object program
    //write text record
    if (!currentTextRecord.str().empty()) {
        objectProgram << "T"
        << std::setw(6) << std::right << std::setfill('0') << std::hex << std::uppercase << currentTextRecordStart
        << std::setw(2) << std::right << std::setfill('0') << std::hex << std::uppercase << currentLength
        << currentTextRecord.str() << std::endl;
    }

    //final ltorg
    //create a text record for litpool
    //create a text record for litpool
    int totalLength = 0;

    if (litPool.empty() == false) {
        for (int d = 0; d < litPool.size(); d++) {
            //sum length
            totalLength += litTab[litPool[d]].length;
        }
        
        //write Text record to object program
        //initialize new Text record
        objectProgram << "T";
        objectProgram << std::setw(6) << std::setfill('0') << std::hex << std::uppercase << progTab[currentProgramBlock].start + LOCCTR;
        objectProgram << std::setw(2) << std::setfill('0') << std::hex << std::uppercase << totalLength;

        for (int d = 0; d < litPool.size(); d++) {
            objectProgram << std::setw(litTab[litPool[d]].length * 2) << std::setfill('0') << std::hex << std::uppercase << litTab[litPool[d]].value;

            //write listing lines
            //LOC * name value
            std::stringstream ss;
            ss << std::setw(6) << std::setfill('0') << std::hex << std::uppercase << progTab[currentProgramBlock].start + LOCCTR << " ";
            listing << ss.str();

            listing << std::left << std::setw(9) << std::setfill(' ') << "*" << " ";
            listing << std::left << std::setw(10) << std::setfill(' ') << " ";
            listing << std::left << std::setw(9) << std::setfill(' ') << litTab[litPool[d]].name << " ";

            std::stringstream humanReadableObjCode;
            humanReadableObjCode << std::setw(litTab[litPool[d]].length * 2) << std::setfill('0') << std::hex << std::uppercase << litTab[litPool[d]].value;
            listing << humanReadableObjCode.str() << std::endl;

            LOCCTR += litTab[litPool[d]].length;
        }
        objectProgram << std::endl;
    }

    LOCCTR += totalLength; //bytes
    litPool.clear();
    //end final ltorg

    //check for any last modification records
    if (!modTab.empty()) {
        //modification record for previous and E record
        std::stringstream modificationRecord;
        for (int k = 0; k < modTab.size(); k++) {
            //make modifications
            modificationRecord << "M"
            << std::setw(6) << std::right << std::setfill('0') << std::hex << std::uppercase << modTab[k].address
            << std::setw(2) << std::right << std::setfill('0') << std::hex << std::uppercase << modTab[k].length
            << std::hex << std::uppercase << modTab[k].flag
            << std::setw(6) << std::left << std::setfill(' ') << std::hex << std::uppercase << modTab[k].symbol << std::endl;
        }

        objectProgram << modificationRecord.str();

        modTab.clear();
    }

    //write End record to object program
    objectProgram << "E";
    
    if (currentControlSection == 0) {
        objectProgram << start;
    }

    objectProgram << std::endl;
    
    //write last listing line

    listing.close();
    objectProgram.close();

    return 0;

}