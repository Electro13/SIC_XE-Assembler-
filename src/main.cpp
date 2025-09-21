#include "scixeAssembler.h"

//main function
int main() {
    if(scixeAssembler::assembleFile("basic.txt")){
        std::cerr << "Assembly failed!" << std::endl;
    }
}