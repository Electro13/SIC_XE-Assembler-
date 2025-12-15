#include "scixeAssembler.h"

//main function
int main() {

    if(scixeAssembler::assembleFile("basic.txt")){
        std::cerr << "Assembly failed!" << std::endl;
    }

    std::cout << std::endl;

    if(scixeAssembler::assembleFile("functions.txt")){
        std::cerr << "Assembly failed!" << std::endl;
    }

    std::cout << std::endl;

    if(scixeAssembler::assembleFile("macros.txt")){
        std::cerr << "Assembly failed!" << std::endl;
    }

    std::cout << std::endl;

    if(scixeAssembler::assembleFile("prog_blocks.txt")){
        std::cerr << "Assembly failed!" << std::endl;
    }

    std::cout << std::endl;

    if(scixeAssembler::assembleFile("control_section.txt")){
        std::cerr << "Assembly failed!" << std::endl;
    }

    std::cout << std::endl;
}
