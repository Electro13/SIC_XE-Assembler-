#include "scixeAssembler.h"

//main function
int main() {

    std::string files[] = {
        //"basic.txt",
        //"functions.txt",
        //"macros.txt",
        //"control_section.txt",
        "literals.txt",
        //"prog_blocks.txt"
    };

    for (int k = 0; k < std::size(files); k++) {
        if(scixeAssembler::assembleFile(files[k])){
            std::cerr << "Assembly failed!" << std::endl;
        }

        std::cout << std::endl;
    }
}
