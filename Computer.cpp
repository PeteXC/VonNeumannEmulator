#include <iostream>
#include <limits>
#include <string>
#include <string.h>
#include "Computer.h"

#define DEBUGMODE 1

using namespace std;



Computer::Computer() {
}

void::Computer::run() {

    CPU1->CPU_RELOAD();                                                                 /// Reset the values in the CPU like the PC and halt signal
                                                                                        /// Unnecessary due to CPU being deleted, however kept here in case of random values assigned to it
    cout << "========INITIAL MEMORY========" << endl;
    Memory1->printmem();                                                                /// Print the memory blocks out at the beginning
    cout << "==============================" << endl;
    while(CPU1->get_PC() < Memory1->get_size()){                                        /// Keep executing cycle until all the memory cells have been read
        if(!CPU1->Halt){                                                                /// Check if the halt signal has been given
            cout << "============================CYCLE" << CPU1->get_PC() << "============================" << endl;
            cout << "=======> 0: fetching..." << endl;
            fetch();
            cout << "=======> 1: executing..." << endl;
            execute();
            cout << "=======> 2: finished..." << endl;
            cout << "=============================================================" << endl;
        }
        else break;
    }
    cout << "Program Complete!" << endl;

    cout << "========FINAL MEMORY========" << endl;
    Memory1->printmem();                                                                /// Print the memory blocks out at the end
    cout << "==============================" << endl;
    return;
}

void::Computer::fetch() {

    addressbus = CPU1->update_address_bus(CPU1->get_PC());                              /// Generic update address function used to initial upload the PC
#if DEBUGMODE == 1
        cout << "0.1: Addressbus: " << addressbus << endl;
#endif

    Memory1->read(instructionbus,addressbus);
#if DEBUGMODE == 1
        cout << "0.2: Instructionbus: " << instructionbus << endl;
#endif

    CPU1->update(CPU1->READ,addressbus,instructionbus);
#if DEBUGMODE == 1
        cout << "0.3: MODE: ";
    if(CPU1->mode == CPU1->READ){
        cout<< "READ" << endl;
    }
    else cout << "WRITE" << endl;
        cout << "0.4: MAR: " << CPU1->get_MAR() << endl;
        cout << "0.5: MDR: " << CPU1->get_MDR() << endl;
#endif

    CPU1->IR_load();
#if DEBUGMODE == 1
        cout << "0.6: IR: " << CPU1->get_IR() << endl;
#endif
    return;
}

void::Computer::execute() {

    CPU1->IR_decode();
        #if DEBUGMODE == 1
        cout << "DECODING" << endl;
        cout << "1.1: IR: " << CPU1->get_IR() << endl;
        cout << "1.2: Opcode: " << CPU1->get_opcode() << endl;
        cout << "1.3: Operand: " << CPU1->get_operand1() << endl;
        cout << "1.4: Operand Cast: ";
        if (!strcmp(CPU1->get_opcode(),"NOP")) {cout << "is not available with No Operation" << endl;}
        else cout << CPU1->get_operand1_cast() << endl;
        cout << "1.5: This data " << (CPU1->yesOP ? "is " : "is not ") << "operable" << endl;
        cout << "1.6: There " << (CPU1->feedback ? "is " : "is no ") << "feedback" << endl;
        #endif
    if (CPU1->yesOP){                                                                                               /// If instruction is not NOP or VAR
        if (!CPU1->feedback){                                                                                       /// Does the instruction require feedback?
            if (!strcmp(CPU1->get_opcode(),"STO")) {                                                                /// This one is for store
                CPU1->CPU_execute();                                                                                /// Execute store
                    #if DEBUGMODE == 1
                    cout << "STORING" << endl;
                    cout << "1.7: Feedback Instruction: " << CPU1->get_feedback_instruction() << endl;
                    #endif

                CPU1->update(CPU1->WRITE, CPU1->get_operand1_cast(),CPU1->get_feedback_instruction());                  /// Update the MAR and MDR
                strcpy(instructionbus,CPU1->update_instructionbus(CPU1->get_MDR()));                                    /// Copy MDR to instructionbus, strcpy for char array
                addressbus = CPU1->update_address_bus(CPU1->get_MAR());                                                 /// Copy MAR to addressbus, assign int values
                    #if DEBUGMODE == 1
                    cout << "1.8: Writing " << instructionbus << " to address " << addressbus << endl;
                    #endif

                Memory1->write(instructionbus,addressbus);                                                              /// Write the instruction to memory location at address
                    #if DEBUGMODE == 1
                    cout << "1.9: Memory " << addressbus << " is now " << Memory1->get_block(addressbus) << endl;
                    #endif

                return;
            }
            else if (!strcmp(CPU1->get_opcode(), "JMP") || !strcmp(CPU1->get_opcode(), "JNZ")) {               /// This one is for jumps (unconditional and accumulator-conditional)
                CPU1->CPU_execute();
                    #if DEBUGMODE == 1
                    cout << "JUMPING" << endl;
                    cout << "1.7: Continuing from address " << CPU1->get_PC() << endl;
                    #endif
                return;
            }
            return;
        }
        else if (CPU1->feedback){                                                                           /// If instruction needs feedback, this is the routine
            addressbus = CPU1->update_address_bus(CPU1->get_operand1_cast());                                       /// Get the address to feedback from
            Memory1->read(instructionbus,addressbus);                                                               /// Read the data at feedback address
            CPU1->update(CPU1->READ,addressbus,instructionbus);                                                     /// update the MAR and MDR
                #if DEBUGMODE == 1
                cout << "GETTING VARIABLE FOR OPERATION: " << CPU1->get_opcode() << endl;
                cout << "1.7: Feedback Data in MDR: " << CPU1->get_MDR() << endl;
                #endif

            CPU1->MDR_decode();                                                                                     /// Decode the values in the MDR
            if (!strcmp(CPU1->get_MDR_opcode(),"VAR")) {                                                            /// Check the feedback is a variable
                if (!strcmp(CPU1->get_opcode(), "MOV") || !strcmp(CPU1->get_opcode(), "CPY")){                      /// In the special case that it's MOV or CPY
                    addressbus = CPU1->update_address_bus(CPU1->get_operand2_cast());
                    strcpy(instructionbus,CPU1->update_instructionbus(CPU1->get_MDR()));

                        #if DEBUGMODE == 1
                        cout << "1.8: Writing " << instructionbus << " to address " << addressbus << endl;
                        #endif

                    Memory1->write(instructionbus,addressbus);                                                      /// Write the instruction to memory location at address
                        #if DEBUGMODE == 1
                        cout << "1.9: Memory " << addressbus << " is now " << Memory1->get_block(addressbus) << endl;
                        #endif

                    if (!strcmp(CPU1->get_opcode(), "MOV")){
                        addressbus = CPU1->update_address_bus(CPU1->get_operand1_cast());
                        strcpy(instructionbus,"NOP##");                                                             /// Delete old memory location if MOV
                        Memory1->write(instructionbus,addressbus);
                    }
                }
                else {
                    CPU1->CPU_execute(CPU1->get_MDR_operand());                                                     /// If not MOV or CPY, then continue with other operations
                        #if DEBUGMODE == 1
                        cout << "1.8: ALU Contents: " << CPU1->get_feedback_instruction() << endl;
                        CPU1->print_ALU();
                        #endif

                    if (strcmp(CPU1->get_opcode(),"LOD") != 0) {
                        CPU1->clearXY();                                                                                /// Clear ALU X and Y, except after LOD which must leave ALU X loaded
                    }
                }
                return;
            }
            else cout << "error, feedback address is not a variable!" << endl;
        }
    }
    return;

}

void::Computer::menu() {

    int choice;
    int example;

    while(!shutdown) {

        cout << "========MENU========" << endl;
        cout << "1: Run Examples" << endl;
        cout << "2: Input Memory" << endl;
        cout << "3: Load Program From File" << endl;
        cout << "4: Shutdown" << endl;

        if (!(cin >> choice)) {                                                 /// Shut down on end of input, retry on non-numeric input
            if (cin.eof()) {
                shutdown = true;
                continue;
            }
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "You did not enter a valid option" << endl;
            continue;
        }

        if (choice == 1) {
            cout << "========EXAMPLES========" << endl;
            cout << "1: ADD" << endl;                                           /// See the constructor in Memory.cpp for more information
            cout << "2: SUBTRACT" << endl;
            cout << "3: JUMP" << endl;
            cout << "4: MODULO" << endl;
            cout << "5: MULTIPLY" << endl;
            cout << "6: DIVIDE" << endl;
            cout << "7: INFINITE JUMP" << endl;
            cout << "8: COPY" << endl;
            cout << "9: MOVE" << endl;
            cout << "10: USER DEFINED" << endl;

            if (!(cin >> example)) {
                if (cin.eof()) {
                    shutdown = true;
                    continue;
                }
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "You did not enter a valid option" << endl;
                continue;
            }

            switch (example) {

                case 1:
                    run_example(Memory::ADD);                                   /// Creates a CPU and a memory loaded with the example, then runs it
                    break;
                case 2:
                    run_example(Memory::SUB);
                    break;
                case 3:
                    run_example(Memory::JMP);
                    break;
                case 4:
                    run_example(Memory::MOD);
                    break;
                case 5:
                    run_example(Memory::MUL);
                    break;
                case 6:
                    run_example(Memory::DIV);
                    break;
                case 7:
                    run_example(Memory::INFJMP);
                    break;
                case 8:
                    run_example(Memory::CPY);
                    break;
                case 9:
                    run_example(Memory::MOV);
                    break;
                case 10:
                    if (Memory1 == nullptr) {                                   /// User defined memory only exists after using 'Input Memory'
                        cout << "No user program in memory yet, use 'Input Memory' first" << endl;
                        break;
                    }
                    CPU1 = new CPU;
                    run();
                    delete Memory1;
                    Memory1 = nullptr;
                    delete CPU1;
                    CPU1 = nullptr;
                    break;
                default:
                    cout << "You did not enter a valid option" << endl;
                    break;

            }
        }

        else if (choice == 2){
            delete Memory1;                                                     /// Throw away any previously entered user memory
            Memory1 = new Memory(Memory::USR);
            Memory1->mem_input();
            cout << "Now try to run User Defined in examples" << endl;
        }
        else if (choice == 3){
            cout << "Enter program file path: ";
            string path;
            if (cin >> path) {
                run_program(path.c_str());
            }
        }
        else if (choice == 4){
            shutdown = true;
            cout << "Shutdown Selected..." << endl;
        }
        else {
            cout << "You did not enter a valid option" << endl;
        }
    }
    cout << "Shutting down..." << endl;
    return;


}

void::Computer::run_example(Memory::examples example) {

    CPU1 = new CPU;
    Memory1 = new Memory(example);
    run();
    delete Memory1;
    Memory1 = nullptr;
    delete CPU1;
    CPU1 = nullptr;

}

bool::Computer::run_program(const char *path) {

    Memory *loaded = new Memory(Memory::EMPT);
    if (!loaded->load_file(path)) {
        delete loaded;
        return false;
    }

    delete Memory1;
    Memory1 = loaded;
    CPU1 = new CPU;
    run();
    delete Memory1;
    Memory1 = nullptr;
    delete CPU1;
    CPU1 = nullptr;
    return true;

}

//
// Created by Peter Chai on 03/04/2017.
//