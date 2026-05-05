#include <cstdio>
#include <memory>
#include <array>
#include <iostream>

#define DEBUG

class Process2
{
private:
    /* data */
    std::string exec(const char *cmd)
    {
        std::array<char, 128> buffer;
        std::string result;

        FILE *pipe = popen(cmd, "r");
        if (!pipe)
            return "";

        while (fgets(buffer.data(), buffer.size(), pipe) != nullptr)
        {
            result += buffer.data();
        }

        pclose(pipe);
        return result;
    }

public:
    Process2(/* args */);
    ~Process2();

    void getProcessList()
    {
#ifdef _WIN32
        std::string data = exec("tasklist");
#else
        std::string data = exec("ps -ef");
#endif
#ifdef DEBUG
        std::cout << data << std::endl;
#endif
    }
};

Process2::Process2(/* args */)
{
}

Process2::~Process2()
{
}

// int main() {
// #ifdef _WIN32
//     std::string data = exec("tasklist");
// #else
//     std::string data = exec("ps -e");
// #endif

//     std::cout << data;
// }