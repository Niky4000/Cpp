#include <cstdio>
#include <memory>
#include <array>
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <cstdlib>

#define DEBUG

class Process2 {
private:
    /* data */
    std::string exec(const char *cmd) {
        std::array<char, 128> buffer;
        std::string result;

        FILE *pipe = popen(cmd, "r");
        if (!pipe)
            return "";

        while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
            result += buffer.data();
        }

        pclose(pipe);
        return result;
    }

    bool isThereTargetProcess(std::string &data) {
        std::string token;
        std::stringstream ss(data);
        bool exists = false;

        // Разбиваем строку по запятой
        while (std::getline(ss, token, '\n')) {
            if (token.find("SimpleHttpServer.jar") != std::string::npos) {
                exists = true;
            }
        }
        if (!exists) {
#ifdef _WIN32
            std::system("start javaw -jar c:/tmp/http/SimpleHttpServer.jar -port 7662");
#else
            std::system("java -jar /home/me/GIT/NetUtils/SimpleHttpServer/target/SimpleHttpServer.jar -port 7662 &");
            // exec("java -jar /home/me/GIT/NetUtils/SimpleHttpServer/target/SimpleHttpServer.jar -port 7662 &");
#endif
        }
        std::cout << "Hello!" << std::endl;
    }

public:
    Process2(/* args */);

    ~Process2();

    void getProcessList() {
#ifdef _WIN32
        std::string data = exec("tasklist");
#else
        std::string data = exec("ps -eo pid,user,args --cols=9999");
#endif
        isThereTargetProcess(data);
    }
};

Process2::Process2(/* args */) {
}

Process2::~Process2() {
}
