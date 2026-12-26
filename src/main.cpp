#include <iostream>

#include "solver/solver.h"
#include "util/logger/logger.hpp"

int main(int argc, char* argv[]) {
    try {
        if (argc > 2) {
            throw std::invalid_argument("用法 run_solver [config.json]");
        }
        auto logger = createDefaultLogger("k_spwlo", "log");
        k_spwlo::Solver solver(argc == 2 ? argv[1]
                                         : KSP_DATA_DIR "/config.json");
        solver.runSolver();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
