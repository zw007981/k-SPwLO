# k-SPwLO 精读文档

> 论文：Theodoros Chondrogiannis, Panagiotis Bouros, Johann Gamper, Ulf Leser, *Exact and Approximate Algorithms for Finding k-Shortest Paths with Limited Overlap*, EDBT 2017
> 性质：阅读导航文档——以数据流为主线组织；所有内容严格基于论文原文，【补充】标记处为原文跳步的推导补全或数据洞察；代码事实单独标注出处。

## 第 0 步：论文定位

- 类型：A 传统规控类（图搜索）。
- 核心：将替代路线建模为按长度排序且两两重叠受限的路径集合；以前缀重叠和标签支配剪枝，用重启保证精确，用单次搜索或删边提高扩展性。
- 数据流：$G,s,t,\theta,k$ → 候选路径 → 重叠检查与剪枝 → $P_{LO}$。
- 路线图：精读第 3 节引理与算法控制流，再看第 4 节实验；相关工作可略读。重心在方法与实验。

## 第 1 节：问题定义

### 1.1 输入、输出与约束

输入是有向正权图 $G=(N,E)$、源点 $s$、目标点 $t$、相似度阈值 $\theta$ 和结果数 $k$。节点表示道路交叉口，边 $(n_x,n_y)\in E$ 表示道路段，正权 $w_{xy}$ 可表示距离或旅行时间。一条简单路径 $p(s\to t)$ 是无环、连通的边序列，其长度 $\ell(p)$ 是全部边权之和；最短路径记为 $p_0(s\to t)$，网络距离为 $d(s,t)=\ell(p_0)$。

输出 $P_{LO}$ 是按长度非降序排列的路径集合，满足：

1. 必含最短路径 $p_0$；
2. 路径两两相异程度满足阈值 $\theta$；
3. 在满足前两项的路径中，各条结果应尽可能短；
4. 算法可能找不到 $k$ 条可行路径，此时返回少于 $k$ 条，而不是用违规路径补齐。

这里不是多目标 Pareto 优化：长度决定结果顺序，重叠比决定可行性，不能通过先求 route skyline 再筛选得到同一答案。论文假设图和权重静态、边权为正，但没有讨论动态交通、权重误差、实时响应保证或并列最短路径的 tie-breaking。

动机是普通 $K$-shortest paths 常只产生局部绕行。原文图 1（第 1 页）中，黑色最短路径与红色次短路径大面积重合，绿色路径虽更长，却覆盖城市中明显不同的区域，因此更符合“替代路线”的用途。

![图 1：三条替代路线的动机示例](fig/fig1_motivation.png)

图 1（原文第 1 页）比较最短、次短和显著不同的第三条路线，用于说明仅按长度排序不能产生有实用价值的多样性。

### 1.2 非对称重叠比

候选路径 $p'$ 能否加入已有集合 $P$，由它与每条 $p\in P$ 的共享边权决定：

$$
\operatorname{Sim}(p',p)=
\frac{\displaystyle\sum_{(n_x,n_y)\in p'\cap p}w_{xy}}{\ell(p)}
\tag{1}
$$

$$
\begin{aligned}
\text{式中：}\quad
& p'\ \text{—— 正在检查的候选路径，用有序边序列表示；}\\
& p\ \text{—— 已推荐路径，其长度作为分母；}\\
& p'\cap p\ \text{—— 两路径共享的有向边集合，而非共享节点集合；}\\
& w_{xy}>0\ \text{—— 共享边 }(n_x,n_y)\text{ 的权重；}\\
& \ell(p)>0\ \text{—— 已推荐路径的总边权；}\\
& \operatorname{Sim}(p',p)\ \text{—— 标量重叠比，无量纲。}
\end{aligned}
$$

(a) 符号与维度由上表给出。(b) 式 (1) 是问题定义，不是从其他目标推导所得；它是有方向的比值，一般 $\operatorname{Sim}(p',p)\ne\operatorname{Sim}(p,p')$。(c) 它把“走已有路线的多少”变成可逐边累加、可在前缀上检查的量，是后续所有剪枝与接受判断的公共接口。(d) 得到候选路径后，先由式 (1) 检查全部已有结果，再进入第 3 节各算法的控制流。

当 $\operatorname{Sim}(p',p)\le\theta$ 对所有 $p\in P$ 成立时，正文定义 $p'$ 为 $P$ 的替代路径。选择已有路径长度作分母而不用 Jaccard 距离，是为了避免共享长度相同、但候选路径自身很长时反而显得“更不相似”的情况。原文同时说明：只要后加入路径不短于先加入路径，单向检查即可保证两两满足限制，但完整证明因篇幅省略。

【补充】设先接受 $p_i$、后检查 $p_j$，且 $\ell(p_j)\ge\ell(p_i)$，两者共享边权为 $W_{ij}$，则反向比值不会更大：

$$
\begin{aligned}
\operatorname{Sim}(p_j,p_i)
&=\frac{W_{ij}}{\ell(p_i)}\le\theta\\
\Rightarrow\quad
\operatorname{Sim}(p_i,p_j)
&=\frac{W_{ij}}{\ell(p_j)}
\le\frac{W_{ij}}{\ell(p_i)}
\le\theta .
\end{aligned}
$$

这补全了原文省略的证明，也说明按长度顺序接受结果是“两两相异”定义能够简化为“只对已有结果检查”的关键。

**边界约定不一致**：正文接受条件是 $\le\theta$，引理 1 和算法 1 却在 $\operatorname{Sim}\ge\theta$ 时剪枝，等号情形不能同时成立。论文在此处未明确说明最终采用哪一边界；当前仓库 C++ 实现采用严格接受 $\operatorname{Sim}<\theta$，见 `src/solver/exact_solver/multi_pass_solver.cpp:88` 和 `src/solver/heuristic_solver/SVP_plus_solver.cpp:33`。

### 1.3 运行例子

原文图 2（第 3 页）给出后续算法共用的图。最短路径

$$
p_0=\langle(s,n_3),(n_3,n_5),(n_5,t)\rangle,\qquad \ell(p_0)=8 .
$$

路径 $p_1=\langle(s,n_3),(n_3,n_5),(n_5,n_4),(n_4,t)\rangle$ 长 9，与 $p_0$ 共享前两条边，故 $\operatorname{Sim}(p_1,p_0)=6/8=0.75$；路径 $p_2=\langle(s,n_3),(n_3,n_4),(n_4,t)\rangle$ 长 10，只共享 $(s,n_3)$，故 $\operatorname{Sim}(p_2,p_0)=3/8=0.375$。当 $\theta=0.5$ 时，只有 $p_2$ 能加入 $P=\{p_0\}$。

![图 2：带边权的运行示例](fig/fig2_running_example.png)

图 2（原文第 3 页）定义了节点、边权和三条路径，是理解相似度计算、剪枝例子及算法输出的共同输入。

## 第 2 节：现有方案综述

- **普通 $K$ 最短路**：[Fox, 1975] 按长度扩展路径，[Yen, 1971] 枚举无环最短路；长度有保证，但结果通常大面积重合。
- **候选集后处理**：plateau、alternative graph 和 single-via paths 用正反向最短路树构造候选，再按长度、局部最优性或 stretch 筛选 [Bader et al., 2011; Abraham et al., 2013; Paraskevopoulos and Zaroliagis, 2013]。作者指出的核心局限是通常只约束各候选与最短路径的关系，不保证候选之间也互不相同。
- **边罚因子**：对最短路或已选路径的边加倍或加罚，再重复跑 Dijkstra [Akgun et al., 2000; Lim and Kim, 2005]。罚值大可能使路线过长，罚值小需要更多迭代，而且结果集合缺乏本文定义的形式保证。ESX 可视为对所选边施加 $+\infty$ 罚项，但它有明确的重叠接受条件。
- **相异路径启发式**：[Jeong et al., 2009] 扩展 Yen 算法，优先选与上一条路径最不同的候选，而不是按长度检查，因而不保证替代路径尽可能短。
- **避边与多准则**：iSPQF 针对禁边后的一条替代最短路 [Xie et al., 2012]；route skyline 保留多准则下不被支配的路径 [Delling and Wagner, 2009; Kriegel et al., 2010]。二者输出语义均不同于 k-SPwLO。
- **直接前身 OnePass**：[Chondrogiannis et al., 2015] 已提出 k-SPwLO 和重叠前缀剪枝，但一次搜索中仍需处理大量路径，在中等规模道路网上也不实用。

本文的位置不是替换最短路子程序，而是替换“候选如何生成、检查和控制”的外层搜索：MultiPass 是 OnePass 的精确增强；OnePass+ 合并 OnePass 的单次扫描与 MultiPass 的标签支配；ESX 把外层枚举改成反复最短路查询；SVP+ 则是将 single-via 候选集接入同一重叠定义的近似基线。

## 第 3 节：方法主线

### 3.1 数据流总览

```mermaid
flowchart LR
  subgraph S1["3.2.1 查询初始化"]
    A["G=(N,E), s,t,θ,k"] --> B["p0：边序列"]
  end
  subgraph S2["3.2.1 重叠建模"]
    B --> C["P_LO={p0}：1 条路径"]
    D["候选 p_c：边序列"] --> E["Sim(p_c,p_i)：|P_LO| 个标量"]
    C --> E
  end
  subgraph S3["3.2.2–3.2.6 候选生成与剪枝"]
    E --> F["Lemma 1：前缀重叠剪枝"]
    F --> G["Lemma 2 / single-via / ESX 控制"]
  end
  subgraph S4["3.2.3–3.2.6 结果更新"]
    G --> H["接受、重启、原位更新或删边"]
    H --> D
  end
  subgraph S5["3.2.7 输出"]
    H --> I["P_LO：至多 k 条、按发现顺序非降长"]
  end
```

1. **初始化**
   - **输入**：$G=(N,E)$，含 $|N|$ 个节点、$|E|$ 条带正权有向边，以及标量 $s,t,\theta,k$。
   - **变换**：运行一次最短路搜索，得到边序列 $p_0(s\to t)$；论文允许使用 Dijkstra，优化版通过反向 Dijkstra 同时获得各节点到 $t$ 的距离下界。
   - **输出**：$p_0$ 及 $\ell(p_0)$，初始化 $P_{LO}=\{p_0\}$，流向所有候选生成器。
   - **目的**：锚定最短结果，并提供重叠比式 (1) 的首个分母和共享边参照。

2. **候选与重叠特征构造**
   - **输入**：当前 $P_{LO}$（$1\le |P_{LO}|\le k$）和上游产生的候选 $p_c$；MultiPass/OnePass+ 的候选是 $s\to n$ 的部分路径，SVP+/ESX 的候选是完整的 $s\to t$ 路径。
   - **变换**：按式 (1) 对每条 $p_i\in P_{LO}$ 累加共享边权；MultiPass/OnePass+ 可在标签中保存向量 $V_{Sim}$，创建时维度为当时的 $|P_{LO}|$。
   - **输出**：至多 $k$ 个重叠比及候选长度，流向剪枝和接受判断。
   - **目的**：把路径集合比较转化为可增量维护的标量约束，避免枚举后再做无序比较。

3. **候选生成与无效搜索剪除**
   - **输入**：图 $G$、部分路径标签或正反向最短路树、当前 $P_{LO}$ 及重叠向量。
   - **变换**：MultiPass/OnePass+ 用引理 1、2 扩展和支配标签；SVP+ 按 $d(s,n)+d(n,t)$ 枚举 $|N|$ 个 single-via 候选；ESX 从结果路径的边堆中删边并重跑最短路。
   - **输出**：仍有希望的标签、一个 single-via 完整路径，或删边图上的最短完整路径。
   - **目的**：分别减少部分路径数量、候选集合规模或外层搜索问题类型。

4. **接受与搜索控制**
   - **输入**：通过相应候选规则的 $p_c$、当前 $P_{LO}$，以及各算法私有状态 $Q,\Lambda(n),H_i,E_{DNR}$。
   - **变换**：MultiPass 接受一条后清空标签并重启；OnePass+ 接受后原位更新队列；SVP+ 继续弹出下一节点；ESX 若重叠过高则继续删边，若删边导致不连通则恢复该边。
   - **输出**：更新的 $P_{LO}$ 和下一轮搜索状态；若没有候选则终止。
   - **目的**：在精确性、重复搜索开销和候选永久丢失之间作不同权衡。

5. **结果输出**
   - **输入**：接受后的 $P_{LO}$。
   - **变换**：达到 $|P_{LO}|=k$ 或搜索空间耗尽时停止；各结果按最小堆或接受轮次的顺序产生。
   - **输出**：至多 $k$ 条按长度非降序排列的 $s\to t$ 简单路径；论文未给出统一输出文件格式。
   - **目的**：同时提供最短性顺序与重叠约束；近似算法不保证凑满 $k$ 条或达到精确路径长度。

### 3.2 逐阶段精读

#### 3.2.1 从图到公共重叠约束

**输入的精确构造**：每条算法都接收同一个 $(G,s,t,\theta,k)$。路径在逻辑上是有序边序列；MultiPass 标签写为 $\langle n,p(s\to n)\rangle$，其中 $n$ 是当前末端节点。论文说明实际只存前驱标签，回溯即可恢复路径，因此不需要在每个标签中复制完整边数组。

**核心机制**：式 (1) 的分子只随共享边增加，分母 $\ell(p_i)$ 在已有结果 $p_i$ 接受后固定。因此部分路径越扩展，它对固定 $p_i$ 的重叠比不会下降。这一单调性使部分路径可以在到达 $t$ 前被检查，也使 $V_{Sim}$ 能按新增边增量更新，而不必每次从头扫描两条完整路径。

**输出与衔接**：初始化输出 $P_{LO}=\{p_0\}$；此后每个候选都被转成“长度 + 对全部已有结果的重叠比”，交给引理 1，完整候选还要通过最终接受检查。当前代码的分子同样累加共享边权、分母取参数 `another` 的路径成本，见 `src/util/path.cpp:126`。

#### 3.2.2 两条剪枝引理：先保证可行，再保证最优

**输入的精确构造**：引理 1 输入一个部分路径 $p(s\to n)$ 和当前结果集；引理 2 输入同一末端 $n$ 的两条前缀 $p_i(s\to n),p_j(s\to n)$，以及它们对当前结果集 $P$ 的全部重叠比。

**核心机制 A——引理 1（重叠前缀剪枝）**：如果完整路径 $p$ 是 $P_{LO}$ 的替代路径，那么 $p$ 的任意子路径与 $P_{LO}$ 中所有路径也满足相同的重叠上限：

$$
p\text{ 是 }P_{LO}\text{ 的替代路径}
\quad\Longrightarrow\quad
\operatorname{Sim}(p',p_i)\le\theta,
\qquad \forall p'\sqsubseteq p,\ \forall p_i\in P_{LO}.
$$

其中 $p'\sqsubseteq p$ 表示 $p'$ 是 $p$ 的子路径。因此，这一结论以“完整路径 $p$ 已经合格”为前提，并不是说任意路径的子路径都天然合格。

为证明这一命题，设 $p_i\in P_{LO}$ 是任一已推荐路径，$q(s\to n)$ 是当前搜索前缀，$r(n\to t)$ 是后续扩展，则完整路径为 $p=q\circ r$。原文所说的“任意子路径”在算法中对应这里的前缀 $q$。由于 $q$ 的边全部包含在 $p$ 中，它与 $p_i$ 的共享边也只能是 $p$ 与 $p_i$ 共享边的一部分。将边 $e$ 的正权记为 $w_e$，由式 (1) 可得：

$$
\begin{aligned}
p=q\circ r
&\Rightarrow q\cap p_i\subseteq p\cap p_i\\
&\Rightarrow \sum_{e\in q\cap p_i}w_e
\le\sum_{e\in p\cap p_i}w_e\\
&\Rightarrow \operatorname{Sim}(q,p_i)
=\frac{\sum_{e\in q\cap p_i}w_e}{\ell(p_i)}
\le\frac{\sum_{e\in p\cap p_i}w_e}{\ell(p_i)}
=\operatorname{Sim}(p,p_i).
\end{aligned}
$$

分母 $\ell(p_i)$ 不变，因此扩展前缀只会保持或增大重叠比。若 $p$ 是替代路径，即 $\operatorname{Sim}(p,p_i)\le\theta$，则必有 $\operatorname{Sim}(q,p_i)\le\theta$；反之，一旦 $\operatorname{Sim}(q,p_i)>\theta$，它的任何扩展 $p$ 都满足 $\operatorname{Sim}(p,p_i)>\theta$，不可能再进入结果集。因此可以安全剪掉 $q$ 之后的整棵搜索子树。引理 1 只排除不可行前缀；保留下来的候选是否有望形成当前最短替代路径，再由引理 2 判断。

**核心机制 B——引理 2（同节点标签支配）**：引理 2 比较两条从 $s$ 到同一节点 $n$ 的前缀 $p_i,p_j$。如果 $p_i$ 更短，并且它与当前结果集 $P$ 中每条路径的重叠比都不大于 $p_j$，那么 $p_j$ 就不可能属于当前 $P$ 的最短替代路径：

$$
\ell(p_i)<\ell(p_j),\qquad
\forall p\in P:\ \operatorname{Sim}(p_i,p)\le\operatorname{Sim}(p_j,p)
\quad\Longrightarrow\quad p_i\prec_P p_j .
$$

这里 $p_i\prec_P p_j$ 表示在当前 $P$ 下 $p_i$ 支配 $p_j$。证明的关键是给两条前缀拼接同一个后缀 $r(n\to t)$，得到 $p_i'=p_i\circ r$ 和 $p_j'=p_j\circ r$。记 $W(q,p)=\sum_{e\in q\cap p}w_e$ 为路径 $q$ 与已有路径 $p$ 的共享边权，则对任意 $p\in P$：

$$
\begin{aligned}
\ell(p_i')
&=\ell(p_i)+\ell(r)
<\ell(p_j)+\ell(r)=\ell(p_j'),\\
\operatorname{Sim}(p_i,p)\le\operatorname{Sim}(p_j,p)
&\Rightarrow W(p_i,p)\le W(p_j,p)\\
&\Rightarrow W(p_i',p)=W(p_i,p)+W(r,p)
\le W(p_j,p)+W(r,p)=W(p_j',p)\\
&\Rightarrow \operatorname{Sim}(p_i',p)
=\frac{W(p_i',p)}{\ell(p)}
\le\frac{W(p_j',p)}{\ell(p)}
=\operatorname{Sim}(p_j',p).
\end{aligned}
$$

因此，如果 $p_j'$ 满足重叠约束，$p_i'$ 也满足，而且长度更短；所以 $p_j'$ 不可能是最短替代路径。算法据此删除被支配的 $p_j$，只保留同一节点上更有希望的标签。新标签加入 $\Lambda(n)$ 时，也要删除被它支配的旧标签。由于支配关系依赖当前 $P$，结果集改变后旧的剪枝结论可能失效，这正是 MultiPass 必须重启、而 OnePass+ 因不重启失去精确性的原因。

![图 3：同一节点上的前缀支配](fig/fig3_lemma2_pruning.png)

图 3（原文第 4 页）把两条前缀拼上同一后缀进行比较，直观支撑引理 2 为何能同时保留长度顺序和重叠可行性。

**输出与衔接**：两条引理共同留下“可行且非支配”的标签，供 MultiPass 和 OnePass+ 按长度继续扩展；两者的差别只在结果集更新后是否重建搜索状态。

#### 3.2.3 MultiPass：每求一条结果就重启的精确搜索

**输入的精确构造**：输入 $P_{LO}$、源点空标签 $\langle s,\varnothing\rangle$、最小优先队列 $Q$ 和每节点标签集 $\Lambda(n)$。$Q$ 中的元素是标签 $\langle n,p\rangle$，默认以路径长度 $\ell(p)$ 为排序键；启用 A* 优化时改用 $\ell(p)+d(n,t)$。每个标签还携带维度为创建时 $|P_{LO}|$ 的 $V_{Sim}$。

**核心机制**：用 C++ 伪代码表达算法1的主线：

```cpp
// 标签将路径与其末端节点绑定，供队列和节点标签集使用
struct Label {
    // 路径末端节点
    Node node_;
    // 从源点到 node_ 的路径
    Path path_;
};

// graph 为正权有向图，src/dst 为源目点，theta 为重叠阈值
// k 为期望结果数；返回按长度排列、至多 k 条的路径集合
std::vector<Path> multiPass(
    const Graph& graph, Node src, Node dst, double theta, int k)
{
    // 最短路径必须进入结果集
    auto p_lo = std::vector<Path>({shortestPath(graph, src, dst)});
    p_lo.reserve(k);
    bool updated_last_round = true;
    while (p_lo.size() < k && updated_last_round) {
        updated_last_round = false;
        // 默认按路径长度弹出；A* 优化时加入到终点的距离下界
        auto q = MinPriorityQueue<Label>([](const Label& label) {
            return length(label.path_);
        });
        // 每轮从源点空路径重启；空路径不含边、长度为 0
        q.push({src, Path { src }});
        // 每个节点的标签集初始为空，对应论文中的 Λ(n)=∅
        auto labels = std::vector<std::vector<Label>>(graph.nodeCount());
        while (!q.empty()) {
            auto [n, p_n] = q.pop();
            if (n == dst) {
                // 本轮第一条完整路径即当前最短替代路径
                p_lo.emplace_back(std::move(p_n));
                updated_last_round = true;
                break;
            }
            for (const auto& edge : graph.outEdges(n)) {
                const auto n_c = edge.target;
                const auto p_c = concat(p_n, edge);
                // 引理 1：只要与任一已有路径的重叠超限，就剪去此前缀
                if (hasExcessiveOverlap(p_c, p_lo, theta)) {
                    continue;
                }
                // 引理 2：同节点已有标签支配 p_c 时，无需保留 p_c
                if (isDominated(labels[n_c], p_c, p_lo)) {
                    continue;
                }
                // 若 p_c 反过来支配旧标签，则同步清理队列和标签集
                removeDominatedLabels(q, labels[n_c], p_c, p_lo);
                q.push({n_c, p_c});
                labels[n_c].push_back({n_c, p_c});
            }
        }
    }
    return p_lo;
}

// path 为候选路径，p_lo 为已有结果；重叠达到阈值即剪枝
bool hasExcessiveOverlap(
    const Path& path, const std::vector<Path>& p_lo, double theta)
{
    return std::any_of(p_lo.begin(), p_lo.end(), [&](const Path& other) {
        return similarity(path, other) >= theta;
    });
}

// labels 为同节点旧标签；更短且重叠不更大的标签即可支配 path
bool isDominated(
    const std::vector<Label>& labels, const Path& path,
    const std::vector<Path>& p_lo)
{
    return std::any_of(labels.begin(), labels.end(), [&](const Label& other) {
        if (length(other.path_) >= length(path)) {
            return false;
        }
        return std::all_of(p_lo.begin(), p_lo.end(), [&](const Path& result) {
            return similarity(other.path_, result) <= similarity(path, result);
        });
    });
}

// 从 q 和 labels 中删除被新路径 path 支配的旧标签
void removeDominatedLabels(
    MinPriorityQueue<Label>& q, std::vector<Label>& labels,
    const Path& path, const std::vector<Path>& p_lo)
{
    const auto dominated_by_path = [&](const Label& other) {
        if (length(path) >= length(other.path_)) {
            return false;
        }
        return std::all_of(p_lo.begin(), p_lo.end(), [&](const Path& result) {
            return similarity(path, result) <= similarity(other.path_, result);
        });
    };
    q.removeIf(dominated_by_path);
    labels.erase(
        std::remove_if(labels.begin(), labels.end(), dominated_by_path),
        labels.end());
}
```

每轮找到的第一条完整路径就是当前 $P_{LO}$ 的最短替代路径。随后 $P_{LO}$ 改变，旧的 $\prec_{P_{LO}}$ 关系不再足够，因此算法清空 $Q,\Lambda$ 并从 $s$ 重启。若一整轮未增加结果，说明在当前 $\theta$ 下无法继续构造完整集合，算法返回不足 $k$ 条的 $P_{LO}$。

**输出与衔接**：每轮只追加一条当前最短替代路径，进行 $k-1$ 轮或提前失败。原文图 4（第 5 页）的查询 $(s,t,0.5,3)$ 依次返回：

$$
\begin{aligned}
p_0&=\langle(s,n_3),(n_3,n_5),(n_5,t)\rangle, &&\ell(p_0)=8,\\
p_1&=\langle(s,n_3),(n_3,n_4),(n_4,t)\rangle, &&\ell(p_1)=10,\\
p_2&=\langle(s,n_3),(n_3,n_1),(n_1,t)\rangle, &&\ell(p_2)=11 .
\end{aligned}
$$

其中 $p_2$ 对 $p_0$ 的重叠为 $3/8$，对 $p_1$ 的重叠为 $3/10$，均低于 0.5。

![图 4：MultiPass 示例查询的三条结果](fig/fig4_query_result.png)

图 4（原文第 5 页）用实线、虚线和点线展示三条有序结果，验证重启搜索最终得到的不是仅有最短路径附近的局部绕行。

**复杂度与精确性**：首次 Dijkstra 为 $O(|E|+|N|\log|N|)$。令 $K$ 为覆盖 k-SPwLO 结果所需检查的最短路数量，单轮最坏等价于 Fox 搜索，总计

$$
O\!\left(k\left(|E|+K|N|\log|N|\right)\right),\qquad K\gg k .
$$

该界没有计入引理 2 的实际剪枝收益，因为作者无法给出其剪枝数量的形式保证；极端情况仍可能构造全部 $s\to t$ 路径。MultiPass 的理论复杂度反而差于 OnePass，但实验中检查的标签更少，体现的是实际剪枝而非渐近界改善。

#### 3.2.4 SVP+：把候选空间限制为 single-via 路径

**输入的精确构造**：从 $s$ 到所有节点的最短路树 $T_{s\to N}$，以及所有节点到 $t$ 的最短路树 $T_{N\to t}$。对每个节点 $n$，用 $d(s,n)+d(n,t)$ 作为优先级，构造 single-via 路径

$$
p_n=p_0(s\to n)\circ p_0(n\to t).
$$

**核心机制**：算法 2 按候选路径长度依次检查每个节点，复用前面的 `hasExcessiveOverlap` 完成重叠判断：

```cpp
// graph/src/dst/theta/k 的含义同 multiPass，返回 single-via 候选子集
std::vector<Path> svpPlus(
    const Graph& graph, Node src, Node dst, double theta, int k)
{
    const auto tree_from_src = buildTreeFromSource(graph, src);
    const auto tree_to_dst = buildTreeToTarget(graph, dst);
    // 队列键 d(s,n)+d(n,t) 就是节点 n 对应的候选路径长度
    auto q = MinPriorityQueue<Node>([&](const Node node) {
        return tree_from_src.distance(node) + tree_to_dst.distance(node);
    });
    for (const auto node : graph.nodes()) {
        q.push(node);
    }
    auto p_lo = std::vector<Path>({shortestPath(graph, src, dst)});
    p_lo.reserve(k);
    while (p_lo.size() < k && !q.empty()) {
        const auto n = q.pop();
        auto p_n = concat(tree_from_src.path(n), tree_to_dst.path(n));
        if (!hasExcessiveOverlap(p_n, p_lo, theta)) {
            p_lo.emplace_back(std::move(p_n));
        }
    }
    return p_lo;
}
```

候选总数至多 $|N|$。近似性的来源很直接：精确 k-SPwLO 中的路径不一定是某节点处的两段最短路拼接，因此 SVP+ 可能漏掉更短替代路径，甚至找不到足够数量的结果。论文未单独给出 SVP+ 的大 O 时间或空间复杂度。

**输出与衔接**：输出通过重叠检查的 single-via 子集，不再进入部分路径扩展。其较低构造开销和较大 $k$ 时的候选枯竭，分别由第 4 节运行时间和返回条数实验验证。

#### 3.2.5 OnePass+：保留双剪枝，但取消重启

**输入的精确构造**：初始状态与 MultiPass 相同，包含 $Q$、每节点 $\Lambda(n)$、标签重叠向量 $V_{Sim}$ 和 $P_{LO}=\{p_0\}$；差别只在结果接受后的控制流。

**核心机制**：算法 3 复用 MultiPass 的 `Label` 和两条剪枝函数，但只初始化一次队列和标签集：

```cpp
// graph/src/dst/theta/k 的含义同 multiPass，返回单次扫描接受的路径
std::vector<Path> onePassPlus(
    const Graph& graph, Node src, Node dst, double theta, int k)
{
    auto p_lo = std::vector<Path>({shortestPath(graph, src, dst)});
    p_lo.reserve(k);
    auto q = MinPriorityQueue<Label>([](const Label& label) {
        return length(label.path_);
    });
    q.push({src, Path { src }});
    auto labels = std::vector<std::vector<Label>>(graph.nodeCount());
    while (p_lo.size() < k && !q.empty()) {
        auto [n, p_n] = q.pop();
        if (n == dst) {
            p_lo.emplace_back(std::move(p_n));
            // 接受结果后不重启，只按更新后的 p_lo 清理现有队列
            q.removeIf([&](const Label& label) {
                return hasExcessiveOverlap(label.path_, p_lo, theta);
            });
            continue;
        }
        for (const auto& edge : graph.outEdges(n)) {
            const auto n_c = edge.target;
            const auto p_c = concat(p_n, edge);
            if (hasExcessiveOverlap(p_c, p_lo, theta)) {
                continue;
            }
            if (isDominated(labels[n_c], p_c, p_lo)) {
                continue;
            }
            removeDominatedLabels(q, labels[n_c], p_c, p_lo);
            q.push({n_c, p_c});
            labels[n_c].push_back({n_c, p_c});
        }
    }
    return p_lo;
}
```

取消重启避免重复扩展，却也改变了精确性：某路径在旧 $P_{LO}$ 下被引理 2 永久删除后，新结果加入可能使支配条件不再成立；MultiPass 能通过重启找回它，OnePass+ 不能。因此 OnePass+ 不保证精确最短替代集合，也不保证与精确算法相同的完整率。作者认为受影响路径通常只占小部分，并用平均长度和完整率实验检验这一经验判断，而不是给出近似比。

最坏情况下两条引理都不产生有效剪枝，OnePass+ 等价于 OnePass/Fox 式枚举，时间复杂度仍为

$$
O(|E|+K|N|\log|N|),
$$

其中 $K$ 的含义与 MultiPass 复杂度式相同。论文未给出其空间复杂度或近似比。

**输出与衔接**：输出单次扫描中依次接受的路径；若 $Q$ 提前耗尽则返回不完整集合。它与 MultiPass 使用同样的局部规则，差异完全来自“是否重建全局搜索状态”。

#### 3.2.6 ESX：逐步删边，把替代搜索化为普通最短路

**输入的精确构造**：ESX 维护当前删边图、$P_{LO}$、每条结果路径 $p_i$ 对应的最大堆 $H_i$，以及不可删除边集合 $E_{DNR}$。堆中元素是结果路径上的边及其优先级；实际实现只标记边被忽略，并不物理删除图对象。

**核心机制 A——删边优先级**：对结果路径上的边 $e=(a,b)$，令 $E_{inc}(a)$ 为除来自 $b$ 外的入边，$E_{out}(b)$ 为除通向 $a$ 外的出边。对所有入边起点 $n_i$ 和出边终点 $n_j$ 求局部最短路，组成 $P_s$；其中经过 $e$ 的路径组成 $P_s'$，优先级为

$$
\operatorname{prio}(e)=|P_s'|.
$$

(a) $P_s$ 是局部节点对之间的最短路径集合，$P_s'$ 是其子集，优先值为非负整数。(b) 定义来自“越多最短路经过该边，删除后越可能立即造成绕行”的启发观察。(c) 它只是删边顺序，不是重叠约束或最优性证明。(d) 各边按此值进入 $H_i$，决定后续每次最短路查询作用于哪张删边图。原文例子中 $\operatorname{prio}(n_3,n_5)=3$，而 $(s,n_3)$ 和 $(n_5,t)$ 的优先级均为 0。

**核心机制 B——删边、查询与恢复**：`buildEdgeHeap` 按前述 $\operatorname{prio}(e)$ 建最大堆；`maxActiveOverlap` 和 `selectMaxOverlapHeap` 只考虑堆非空的已有结果：

```cpp
// graph/src/dst/theta/k 的含义同 multiPass，返回删边搜索接受的路径
std::vector<Path> esx(
    const Graph& graph, Node src, Node dst, double theta, int k)
{
    auto p_lo = std::vector<Path>({shortestPath(graph, src, dst)});
    p_lo.reserve(k);
    // 删边图、结果边堆和不可删边集合都跨轮保留
    auto working_graph = graph;
    auto heaps = std::vector<MaxPriorityQueue<Edge>>();
    heaps.reserve(k);
    heaps.emplace_back(buildEdgeHeap(working_graph, p_lo.front()));
    std::unordered_set<Edge> non_removable;
    while (p_lo.size() < k && anyNonEmpty(heaps)) {
        auto p_c = p_lo.back();
        while (maxActiveOverlap(p_c, p_lo, heaps) > theta) {
            // 从重叠最大的活跃结果中，弹出优先级最高的边
            auto& h_max = selectMaxOverlapHeap(p_c, p_lo, heaps);
            const auto e_tmp = h_max.pop();
            if (non_removable.count(e_tmp) > 0) {
                continue;
            }
            // 实际实现可只标记删除，使最短路搜索忽略该边
            working_graph.remove(e_tmp);
            auto p_tmp = shortestPath(working_graph, src, dst);
            if (p_tmp.empty()) {
                // 若删边导致源目不连通，则永久禁止删除该边
                working_graph.restore(e_tmp);
                non_removable.insert(e_tmp);
                continue;
            }
            p_c = std::move(p_tmp);
        }
        if (!hasExcessiveOverlap(p_c, p_lo, theta)) {
            p_lo.emplace_back(std::move(p_c));
            heaps.emplace_back(buildEdgeHeap(working_graph, p_lo.back()));
        }
    }
    return p_lo;
}
```

ESX 的近似性来自两点：删边启发式不按全局路径长度枚举候选，且被排除的边会持续改变后续候选图。因此它优先追求快速找到可行绕行，不保证当前可行路径是精确最短替代路径。

**输出与衔接**：每接受一条路径就新增一个边堆，下一轮继续基于当前删边图查询。论文将主循环归结为普通最短路查询，所需查询次数与 $k$ 及结果路径总边数呈线性关系，并说明反向 Dijkstra 下界优化可显著降低单次查询成本；但没有把局部优先级计算进一步汇总成完整的大 O 表达式。

#### 3.2.7 四种输出语义对照

| 算法 | 候选单位 | 接受新结果后的控制 | 精确性 | 可能不足 $k$ 条的原因 |
|---|---|---|---|---|
| MultiPass | 非支配部分路径 | 清空并重启 | 精确 | 可行路径空间耗尽 |
| OnePass+ | 非支配部分路径 | 原位更新 $Q$ | 不保证 | 永久剪枝或搜索耗尽 |
| SVP+ | 至多 $\lvert N\rvert$ 条 single-via 路径 | 弹出下一节点 | 不保证 | single-via 候选不足 |
| ESX | 删边图上的完整最短路 | 保留删边并继续 | 不保证 | 可删边或候选不足 |

所有方法共用式 (1) 和“最短路径先入集”的输入输出接口；真正的算法差异是候选空间与状态是否重建，而不是相似度公式不同。

### 3.3 专项补充

**距离下界优化**：MultiPass 可先将所有边反向，从 $t$ 运行 Dijkstra，得到每个 $n$ 的精确 $d(n,t)$，再把它作为 A* 式下界 $\underline d(n,t)=d(n,t)$。该下界不会高估剩余距离，只改变扩展顺序，不改变引理 1、2 的可行性和最优性逻辑。论文也称 ESX 的实现采用此优化。

**当前仓库代码事实**：以下只描述本仓库，不回推论文实验所用实现。

- 相似度按 `overlap / another.getCost()` 计算，与式 (1) 以已有路径长度为分母一致，见 `src/util/path.cpp:126`；MultiPass 和 SVP+ 都以 `>= theta` 拒绝，见 `src/solver/exact_solver/multi_pass_solver.cpp:88`、`src/solver/heuristic_solver/SVP_plus_solver.cpp:33`。
- 当前 `MultiPassSolver` 在扩展时显式跳过已包含节点，见 `src/solver/exact_solver/multi_pass_solver.cpp:43`；论文则称引理 2 使 MultiPass 无需显式简单性检查。这是实现上的额外防护，不改变笔记对论文算法的转述。
- 当前 `OnePassSolver` 同时使用两条引理，对应论文 OnePass+ 的机制，但接受新结果后的队列保留条件是“存在一条已有路径使相似度 `< theta`”，见 `src/solver/exact_solver/one_pass_solver.cpp:38`；这与论文要求对全部已有路径满足重叠限制的表述不同，不能混作同一行为。
- 配置注释声称支持 ESX，但工厂只显式创建 OnePass、MultiPass、SVPPlus，其余字符串回退到 MultiPass，见 `src/solver/solver.cpp:13`；因此本仓库当前代码不能作为论文 ESX 实验实现的证据。

**论文未给出的实现细节**：并列路径的 tie-breaking、各算法统一空间复杂度、OnePass+ 近似比，以及 ESX 优先级计算的完整渐近开销均未明确说明，不应从实验曲线反推形式保证。

## 第 4 节：实验评估

### 4.1 设置与指标

实验使用七个真实道路网：Oldenburg（6,105 节点、14,058 边）、San Joaquin（18,263、47,594）、Vienna（19,826、54,918）、Denver（73,166、196,630）、San Francisco（174,956、443,604）、New York City（264,346、730,100）和 Colorado（435,666、1,057,066）。

所有算法用 C++ 实现，平台为 4 个 Intel Xeon X5550 2.67 GHz 处理器、48 GB 内存和 Ubuntu Linux。每组设置使用 1,000 个随机源目点对，默认 $k=3$、$\theta=0.5$，扫描一个参数时固定另一个；单查询超时为 120 秒。指标包括平均响应时间、检查标签数、超时率、返回 $k$ 条的查询比例、每次查询平均返回条数，以及结果平均长度相对最短路径的增幅。

性能图 8、9 只统计所有参与算法都成功完成的查询；质量实验只统计每个算法都返回 $k$ 条的查询。【补充】这意味着相应曲线是“共同成功查询上的条件比较”，不能直接解读为全部 1,000 个随机查询的无条件均值；超时率与完整率表用于补足这一部分。

### 4.2 精确算法：双剪枝是否值得重启

MultiPass 与 OnePass 的初步比较只在 Oldenburg 和 San Joaquin 上进行。随 $k$ 增大，两者都变慢，但 MultiPass 在多数设置至少快 2 倍；在 $\theta=0.1,0.3$ 时至少快一个数量级，$\theta=0.9$ 时两者接近。即使把 MultiPass 各轮重复检查的标签全部计数，它检查的路径仍显著少于 OnePass，支持引理 2 的实际剪枝作用。

Oldenburg 上 MultiPass 的超时率在所有测试设置低于 10%；San Joaquin 上除 $k>3$ 的部分设置外也低于 10%，而 OnePass 在该网多数设置即使 120 秒仍有超过 30% 的失败率。这里的收益是经验剪枝收益，不与第 3 节更差的最坏渐近界矛盾。

### 4.3 精确与近似的效率对比

原文图 8（第 10 页）显示，近似算法随 $k$ 的耗时增长较缓，MultiPass 在大 $k$ 时显著恶化：$k>3$ 时比 OnePass+ 慢约一个数量级，比 ESX、SVP+ 慢两个以上数量级。固定 $k=3$ 扫描 $\theta$ 时，$\theta<0.7$ 的多数设置中 MultiPass 比 OnePass+ 慢约一个数量级；在 $\theta=0.3$ 附近，比 ESX、SVP+ 慢约两个数量级。到 $\theta=0.9$，MultiPass 反而快于 ESX 和 SVP+，说明严格多样性要求较高或较低时，各算法的相对优势并不相同。

![图 8：精确与近似算法的响应时间](fig/fig8_exact_vs_approximate.png)

图 8（原文第 10 页）同时扫描 $k$ 和 $\theta$，用于验证 MultiPass 的重启成本以及近似算法在多数中小图设置下的效率优势。

MultiPass 和 OnePass+ 在 $\theta\approx0.3$ 出现局部耗时峰值，作者用两种相反作用解释：$\theta$ 增大时，引理 1 剪枝变弱、构造的部分路径增多，但下一条可行结果更容易找到；$\theta$ 减小时，引理 2 支配更强，却可能需要更长搜索才能遇到可行结果。论文没有提供支持部分路径数量的附图，因此这里应把它视为作者对曲线的解释。

### 4.4 大图与大 $k$ 的可扩展性

MultiPass 和 OnePass+ 在 $k>2$ 时即使对 Denver 也可能过于昂贵，因此大图实验聚焦 ESX 与 SVP+，取 $k\in\{4,8,12,16\}$。San Francisco 和 Colorado 上 ESX 全面更快；Denver 和 New York 上 ESX 只在小 $k$ 时更快，$k=12,16$ 时 SVP+ 更快。

![图 10：ESX 与 SVP+ 的大图扩展性](fig/fig10_scalability.png)

图 10（原文第 11 页）比较大图、大 $k$ 下的响应时间，但其快慢必须与下一节的实际返回条数一起解释。

作者特别指出，SVP+ 在这些设置下返回的路径明显更少，且不是超时造成，而是候选耗尽；当 ESX 与 SVP+ 返回数量近似相同时，ESX 明显更快。因此图 10 中 SVP+ 的部分低耗时不能用“同等输出下更高效”解释。

### 4.5 路径长度与结果完整性

OnePass+ 的平均路径长度最接近精确 k-SPwLO；ESX 与 SVP+ 的替代路径平均最多比精确结果长约 15%，且 ESX 多数时候短于 SVP+。这支持 OnePass+“虽然可能永久剪枝，但丢失通常不严重”的经验判断，也说明 ESX 的删边顺序仍能找到长度较合理的绕行。

![图 11：近似结果相对最短路径的长度增幅](fig/fig11_result_quality.png)

图 11（原文第 12 页）以精确结果为参照比较路径质量，验证不同候选空间对替代路径长度的影响。

表 3（原文第 11 页）进一步区分“路径较短”和“能否凑满 $k$ 条”。Oldenburg 在 $k=5$ 时，精确算法、OnePass+、ESX、SVP+ 的完整查询比例分别为 99.9%、98.2%、95.8%、85.6%；San Joaquin 对应为 100%、99.3%、95.6%、94.3%。OnePass+ 在 San Joaquin 的全部测试 $k$ 上均超过 99%，ESX 各格均高于 95%。

![表 3：各算法返回恰好 k 条路径的查询比例](fig/table3_completeness.png)

表 3（原文第 11 页）给出 $\theta=0.5$ 时的完整率，量化近似算法永久剪枝或候选不足造成的输出缺失。

大 $k$ 下差距更明显。表 4 中 $k=16$ 时，ESX 在 Denver、San Francisco、New York、Colorado 平均分别返回 14.94、15.55、15.02、15.71 条，SVP+ 仅为 7.25、8.80、5.91、12.55 条。作者据此归因于 single-via 集合中缺乏足够多满足重叠要求的路径。

![表 4：大 k 时每次查询的平均返回条数](fig/table4_returned_results.png)

表 4（原文第 11 页）把大图性能比较所需的输出数量补齐，说明 ESX 的扩展性优势与其接近 $k$ 的返回数量同时成立。

论文未设置去除单一组件的消融实验；$k$ 与 $\theta$ 扫描属于参数敏感性分析，不能当作引理 1、引理 2 或 ESX 优先级规则的独立消融。

## 第 5 节：结论与落地视角

### 5.1 主要贡献与结论

1. 以非对称重叠比式 (1) 定义按长度排序且两两相异的 k-SPwLO 输出，使“替代路线”同时具备长度顺序和集合级多样性。
2. MultiPass 在 OnePass 的前缀剪枝上加入同节点标签支配，通过每接受一条结果就重启保持精确性；实验中几乎在所有 $k,\theta$ 组合上快于 OnePass。
3. OnePass+ 取消重启以减少重复扩展，平均长度和完整率接近精确结果，但不保留最优性保证。
4. ESX 用带连通性恢复的逐步删边和重复最短路查询替代路径枚举，在大图、大 $k$ 下最具整体扩展性，同时通常比 SVP+ 返回更多结果。
5. SVP+ 表明仅缩小候选集并不足够：single-via 候选在大 $k$ 时容易耗尽，较低耗时可能对应明显更少的输出。

### 5.2 作者承认的边界与未来方向

- MultiPass 虽有更强剪枝，仍需多轮重复扩展，无法在大规模道路网上实用扩展；OnePass+ 在大图、较大 $k$ 或中间 $\theta$ 下也不够实用。
- 近似算法不保证精确结果，且都可能返回少于 $k$ 条；SVP+ 的完整性受 single-via 候选空间限制，ESX 的结果质量与删边顺序有关。
- $\theta\to1$ 时引理 1 几乎不剪枝，MultiPass 退化为普通 $K$ 最短路式搜索；最坏情况下精确算法仍可能枚举全部源目路径。
- 作者计划加入重叠和长度之外的约束与评价标准，开展用户定性研究以确定真正受重视的路线标准，并研究社交网络、Web 图等其他网络类型。

### 5.3 工程开销与参数整定

论文支持的落地判断是：精确性优先时选 MultiPass，但需接受重启和最坏枚举成本；结果质量接近精确且希望减少重复搜索时可考虑 OnePass+；大图或大 $k$ 下 ESX 更有扩展性，但必须同时检查返回条数和平均长度，而不能只比较响应时间。SVP+ 的运行时间也必须与其候选枯竭一起解读。

参数 $\theta$ 同时改变可行路径数量和两条引理的剪枝强度，并非单调地“越大越慢”或“越小越快”；$k$ 增大则会放大 MultiPass 重启、SVP+ 候选不足和 ESX 多次最短路查询的差异。论文未讨论动态图更新、并行实现、内存实测、实时保证或权重扰动鲁棒性，论文在此处未明确说明这些工程情形。

## 图表说明

- 图 1（原文第 1 页）：最短与次短路径高度重合，说明单纯按长度提供替代路线的不足。
- 图 2（原文第 3 页）：给出共享边权、路径长度和相似度计算所用的运行示例。
- 图 3（原文第 4 页）：展示同一节点两条前缀在相同后缀下的支配关系。
- 图 4（原文第 5 页）：展示 $\theta=0.5,k=3$ 时 MultiPass 依次返回的三条路径。
- 图 8（原文第 10 页）：比较精确与近似算法随 $k,\theta$ 变化的响应时间。
- 图 10（原文第 11 页）：比较 ESX 和 SVP+ 在大图、大 $k$ 下的扩展性。
- 图 11（原文第 12 页）：比较精确与近似结果的路径长度质量。
- 表 3（原文第 11 页）：列出各算法完整返回 $k$ 条结果的查询比例。
- 表 4（原文第 11 页）：列出大 $k$ 下 ESX 与 SVP+ 的平均实际返回条数。
