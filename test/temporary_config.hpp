#pragma once

#include <filesystem>
#include <random>
#include <stdexcept>

namespace k_spwlo::test_graph {
// 每个测试独占临时目录，避免覆盖用户配置或其他进程的文件。
class TemporaryConfig {
public:
    // 只使用本次原子创建成功的目录。
    TemporaryConfig() {
        const auto base = std::filesystem::temp_directory_path();
        std::random_device random;
        for (int attempt = 0; attempt < 16; ++attempt) {
            directory_ = base / ("kspwlo-" + std::to_string(random()));
            if (std::filesystem::create_directory(directory_)) {
                return;
            }
        }
        throw std::runtime_error("未能创建测试目录");
    }
    // 禁止重复清理同一文件。
    TemporaryConfig(const TemporaryConfig&) = delete;
    // 禁止转移已持有目录的清理责任。
    TemporaryConfig& operator=(const TemporaryConfig&) = delete;
    // 即使断言失败也只清理自己使用的文件和空目录。
    ~TemporaryConfig() {
        std::error_code error;
        std::filesystem::remove(path(), error);
        std::filesystem::remove(directory_, error);
    }
    // 返回当前测试独享的配置路径。
    std::filesystem::path path() const { return directory_ / "config.json"; }

protected:
    // 只保存本次创建的目录。
    std::filesystem::path directory_;
};
}
