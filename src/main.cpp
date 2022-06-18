#include <string>

#include "solver/solver.h"
#include "util/logger/logger.hpp"

int main(int argc, char* argv[])
{
    // 进行日志打印相关设置。
    auto logger = createDefaultLogger("k_SPwLO", "../log");
    std::string config_file_path { "../data/config.json" };
    k_SPwLO::Solver solver { config_file_path };
    solver.runSolver();
    return 0;
}