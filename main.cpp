#include <iostream>
#include "IO.h"
#include "CPU.h"
#include "Memory.h"
#include "Computer.h"

using namespace std;

int main(int argc, char *argv[]) {
    cout << "Starting Computer..." << endl;
    cout << "Time: " << __TIME__ << endl;
    cout << "Date: " << __DATE__ << endl << endl;
    cout << "Welcome to the Von Neumann Architecture Computer Emulator" << endl << endl;

    Computer Computer1;

    if (argc > 1) {                                                 /// Run a compiled program file directly, e.g. ./emulator program.vnm
        bool ok = Computer1.run_program(argv[1]);
        cout << "Computer has shutdown" << endl;
        return ok ? 0 : 1;
    }

    Computer1.menu();                                               /// No file given: interactive menu as before
    cout << "Computer has shutdown" << endl;

    return 0;
}

//    Created by Peter Chai on 03/4/2016
//    Copyright © 2018, All Rights Reserved
