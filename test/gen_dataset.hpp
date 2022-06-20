#pragma once

#include <random>

#include "../src/map/map_interface.h"
#include "../src/solver/base_solver.h"

namespace k_SPwLO {
class DatasetGenerator {
public:
    // 基于map随机生成k个query作为测试数据集，可在调用时指定随机种子。
    static auto genDataset(size_t k, const MapInterface& map, int rand_seed = -1)
    {
        if (rand_seed > 0) {
            std::srand(rand_seed);
        } else {
            std::srand((unsigned)time(NULL));
        }
        auto dataset = std::vector<Query>();
        for (size_t i = 0; i < k; i++) {
            dataset.emplace_back(rand() % map.getNumNodes(), rand() % map.getNumNodes(),
                rand() % 10 + 5, (rand() % 60 + 20) * 0.01);
        }
        return dataset;
    }
};
}