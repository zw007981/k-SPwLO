#pragma once

#include <cstddef>
#include <stdexcept>

namespace k_spwlo::test_heap {
// 可控地抛出构造及比较异常，同时记录元素复制次数。
struct HeapProbe {
    // 构造指定优先级的元素。
    explicit HeapProbe(int key) : value(key) {}
    // 复制测试可在插入前注入失败。
    HeapProbe(const HeapProbe& other) : value(other.value) {
        if (FAIL_COPY) {
            throw std::runtime_error("复制失败");
        }
        ++COPIES;
    }
    // 检查出队时的赋值是否使用了复制。
    HeapProbe& operator=(const HeapProbe& other) {
        ++COPIES;
        value = other.value;
        return *this;
    }
    // 移动不应计为复制。
    HeapProbe(HeapProbe&&) noexcept = default;
    // 移动赋值同样不计入复制。
    HeapProbe& operator=(HeapProbe&&) noexcept = default;
    // 比较异常应交给调用方处理。
    bool operator>(const HeapProbe& other) const {
        if (FAIL_COMPARE) {
            throw std::runtime_error("比较失败");
        }
        return value > other.value;
    }
    // 最大堆测试也使用同一组可控复制元素。
    bool operator<(const HeapProbe& other) const { return value < other.value; }
    // 测试键。
    int value;
    // 复制计数。
    inline static int COPIES = 0;
    // 单次测试的构造故障开关。
    inline static bool FAIL_COPY = false;
    // 单次测试的比较故障开关。
    inline static bool FAIL_COMPARE = false;
};

// 模拟反查表在插入或查找时抛出异常。
struct ThrowingHash {
    // 只拒绝指定的键，便于核对其他元素。
    size_t operator()(int key) const {
        if (key == REJECTED) {
            throw std::runtime_error("哈希失败");
        }
        return static_cast<size_t>(key);
    }
    // 当前拒绝的键。
    inline static int REJECTED = -1;
};
}
