# GemMatch · 宝石消除实训

用 Visual Studio 2022 打开 GemMatch.sln，选择 x64，按 Ctrl+F5。当前 main.cpp 展示随机棋盘并检查三连及可用交换。为兼容本机工具链，工程暂未生成调试符号。

## 分工与提交

首次克隆后，按分工切换到 dev-A、dev-B、dev-C 或 dev-D。每次开发前先提交当前改动，再运行 git fetch origin 和 git merge origin/main。只提交自己模块的源码，推送到个人分支后向 main 发起 Pull Request。合并前确认工程能编译、运行。组长负责 main.cpp 和工程配置。独立测试的 main 函数不要加入公共工程。

## A 模块

包含 A.h 并将 A.cpp 加入工程。主程序设置一次随机种子，分配并释放 8 行、每行 8 格的 int** graph。坐标先行后列，下标 0～7。0 是空位，宝石为 1～6。

- InitGraph(graph) 生成没有三连且至少存在一步有效交换的棋盘。
- Isnum(n) 检查下标。Isneighbor(r1,c1,r2,c2) 判断合法坐标是否上下左右相邻。
- 只在棋盘已填满且没有三连时调用 Swap(graph,r1,c1,r2,c2) 和 HasMove(graph)。交换成功保留结果，失败自动还原。HasMove 不改变棋盘。
- FindMatch(graph) 只判断是否存在三连。FindMatch(graph,mark) 会先清空再标记所有命中位置，调用方提供已分配的 bool** mark，包含 8 个有效行指针，每行 8 格。
- 交换成功后，循环调用 FindMatch(graph,mark)，每轮统一消除标记位置、下落、补充。无三连时再检测死局。
