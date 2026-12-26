#include "simple_path_oracle.hpp"

#include <gtest/gtest.h>

namespace k_spwlo::test_graph {
// 八张手工图逐轮验证，允许论文示例并列的第三条。
TEST(Oracle, HandGraphs) {
    const std::vector<std::vector<double>> expected{{8, 10, 11}, {3, 5, 11}, {1, 3, 6}, {8, 10},
                                                    {2},         {3, 7},     {2},       {2, 2}};
    for (int number = 1; number <= 8; ++number) {
        const auto data = fixture(number);
        const auto query = data.query();
        WeightedGraph graph(data);
        const auto all = enumerate(data, query);
        Solution chosen;
        chosen.reserve(query.k);
        for (const auto& candidate : all) {
            if (chosen.size() < static_cast<size_t>(query.k) &&
                eligible(candidate, chosen, query.theta)) {
                chosen.emplace_back(candidate.nodes, graph);
            }
        }
        EXPECT_EQ(costs(chosen), expected[number - 1]);
        EXPECT_TRUE(exact(data, query, chosen));
        if (number == 1) {
            for (const auto& nodes : std::vector<std::deque<int>>{{0, 3, 1, 6}, {0, 2, 4, 6}}) {
                chosen.back() = Path(nodes, graph);
                EXPECT_TRUE(exact(data, query, chosen));
            }
        }
        if (number == 3) {
            chosen.pop_back();
            EXPECT_FALSE(exact(data, query, chosen));
        }
        if (number == 4) {
            chosen.emplace_back(std::deque<int>{0, 2, 3}, graph);
            EXPECT_FALSE(exact(data, query, chosen));
        }
    }
}
}
