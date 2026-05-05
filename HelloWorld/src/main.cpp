#include <iostream>
#include "Process.h"
#include "Process2.h"

#define DEBUG

int main()
{
    std::cout << "Hello, Ubuntu Linux!" << std::endl;

    Process2 *process2 = new Process2();
    process2->getProcessList();
    delete process2;

    return 0;
}
