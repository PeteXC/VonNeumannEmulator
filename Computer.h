#ifndef COMPENGPROJ_COMPUTER_H
#define COMPENGPROJ_COMPUTER_H
#include "Memory.h"
#include "IO.h"
#include "CPU.h"

class Computer{

private:
    CPU *CPU1 = nullptr;
    Memory *Memory1 = nullptr;
//    IO IO1;

    char instructionbus[8];                             /// Instructions are up to 7 characters plus the terminator
    int addressbus = 0;

    bool shutdown = false;

public:

    Computer();
    void run();
    void fetch();
    void execute();
    void load_addressbus(int address);
    void ROM_out_instructionbus();

    void menu();
    void run_example(Memory::examples example);
    bool run_program(const char *path);

    char* get_instructionbus();
    int get_addressbus();

};

#endif //COMPENGPROJ_COMPUTER_H

//
// Created by Peter Chai on 03/04/2017.
//