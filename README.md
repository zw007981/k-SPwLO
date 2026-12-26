# k-SPwLO

k-Shortest Paths with Limited Overlap(k-SPwLO)的C++实现，用于在有向正权图中寻找彼此之间相似度低于阈值的若干条最短路径，具体原理可见[论文精读文档](docs/note.md)。

## 1. 构建与运行

### 1.1. 环境要求

- **编译器** 需支持 C++17；
- **构建工具** 使用 CMake 3.16 或更高版本；
- **外部依赖** Boost 和 pthread。CMake 检测到 GoogleTest 时构建 `test_solver`，检测到 Google Benchmark 时构建 `bench_solver`。

### 1.2. 运行方法

编译CMake中的 `run_solver` 后执行即可，配置文件见 `data/config.json`，可选的配置参数包括使用的求解器类型、起点终点、希望求解的路径数量、相似度阈值、地图文件地址以及可视化方法，示例配置如下：

```json
    "Solver": "MultiPass",
    "SrcID": 0,
    "DstID": 88,
    "K": 4,
    "Theta": 0.5,
    "MapFilePath": "../data/map_example.txt",
    "Visualization": {
        "OutputDirectory": "./output",
        "AutoZoom": true
    }
```

### 1.3. 性能对比

在 Release 构建目录运行 `./bench_solver`，对比五种算法在示例地图上的四组固定查询。每行显示耗时、迭代次数、返回条数与请求条数（`paths`）及各路径总权重（`costs`）。地图加载、预热和结果校验均在计时循环外。

用 `./bench_solver --benchmark_filter='k5/'` 只看 K = 5 的结果。`--full` 运行原有的 1,485 组基准，`--stats` 显示搜索统计，更多选项见 `./bench_solver --help`。

## 2. 效果示例

### 2.1. MultiPass

MultiPass求解器的运行效果如下图所示，这里的起点和终点分别为0和88节点，要求尽量生成4条路经，在保证它们之间的相似度低于0.5的前提下做到路径总权重最短：

![MultiPass](docs/fig/MultiPass_0_88_k4_theta0.5.svg)

### 2.2. OnePass

OnePass求解器的运行效果如下图所示，此处将终点调整为了114号节点：

![OnePass](docs/fig/OnePass_0_114_k4_theta0.5.svg)

### 2.3. SVPPlus

SVPPlus求解器的运行效果如下图所示，此处将路径上限调整为了3条：

![SVPPlus](docs/fig/SVPPlus_0_88_k3_theta0.5.svg)

### 2.4. OnePassPlus

OnePassPlus求解器的运行效果如下图所示，此处将相似度阈值调整为了0.3：

![OnePassPlus](docs/fig/OnePassPlus_0_88_k4_theta0.3.svg)

### 2.5. ESX

ESX求解器的运行效果如下图所示，除了求解器种类不同外其余配置与最开始的MultiPass求解器相同：

![ESX](docs/fig/ESX_0_88_k4_theta0.5.svg)
