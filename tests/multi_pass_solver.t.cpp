#include <gmock/gmock.h>

#include "../src/solver/multi_pass_solver.h"

namespace testing {
namespace test_multi_pass_solver {
    using k_SPwLO::Map;
    using k_SPwLO::MultiPassSolver;
    class TestMultiPassSolverFixture : public Test {
    public:
        void SetUp() override
        {
            std::string map_file_path = "../data/map_example.txt";
            map = new Map(map_file_path);
            solver = new MultiPassSolver(*map);
        }
        void TearDown() override
        {
            delete solver;
            delete map;
        }
        Map* map;
        MultiPassSolver* solver;
    };

    TEST_F(TestMultiPassSolverFixture, testFindKShortestPaths)
    {
        auto solution = solver->findKShortestPaths(0, 56, 3, 0.5);
        int zw = 233;
    }
}
}