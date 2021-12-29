#include <string>

#include "solver/solver.h"

int main(int argc, char* argv[])
{
    std::string config_file_path { "../data/config.json" };
    k_SPwLO::Solver solver { config_file_path };
    solver.runSolver();
    return 0;
}