# SYSU_Information-Theory-And-Coding
### 简单说一下，这个仓库是在原有template上进行拆包模块化做的，增强一下可读性，至于提交就fork到本地改完后再给我提PR吧，也不用开分支，交接的话提完PR我会看一把，最好在readme里面在给一下日志
### 目录结构

```text
.
├── main.c              # 帧长、仿真数组与主流程
├── Encoder/            # 固定 RSC 状态表与编码接口
│   ├── encoder.c
│   └── encoder.h
├── Decoder/            # 译码接口
│   ├── decoder.c
│   └── decoder.h
├── Channel/            # 调制与信道模块
│   ├── modulation.c
│   ├── modulation.h
│   ├── awgn.c
│   └── awgn.h
├── Pictures/           # 编码器结构图、状态表和 Trellis
├── Result/             # 预留的仿真结果目录
└── Reference/          # 课程设计要求及原始模板
    ├── Course Work.pdf
    └── Template.c
```

### 模块功能

- **Main** 在 `main()` 中定义 `K`、`N` 和各阶段的数组，生成随机信息，设置 SNR，调用各模块，并对每帧的 `K` 个信息位统计 BER。
- **Encoder** 仅使用固定的 $(1,15/13)_8$ RSC 编码器，含 3 个寄存器、8 个状态，标称码率为 $1/2$。`encoder.c` 已定义静态只读状态表，`encoder()` 的信息位编码和零状态终止待实现。后续 Turbo 的两路分量编码器复用该表，各自维护当前状态。
- **Channel** 负责 BPSK 调制、AWGN 信道模拟及硬判决解调。
- **Decoder** 目前保留硬判决译码接口，后续计划实现硬判决和软判决 Viterbi、BCJR 及 Turbo 译码。

### 仿真流程

随机信息生成 → 编码 → BPSK 调制 → AWGN 信道 → 解调 → 译码 → BER 统计

`encoder()` 和 `decoder()` 目前均为占位函数，程序输出的 BER 暂不能用于评估编码性能。

### 当前进度

- [x] 原始模板模块化重构
- [x] BPSK 调制与硬判决解调
- [x] AWGN 信道模拟
- [x] 固定 RSC 状态转移表及只读接口
- [x] RSC 信息位编码与零状态终止
- [ ] Hard-decision Viterbi Decoder
- [ ] Soft-decision Viterbi Decoder
- [ ] BCJR Decoder
- [ ] Turbo Encoder / Decoder
- [ ] BER 性能仿真与对比分析

## 见解与记录

### 设计RSC编码器
- **交织可以增大码字重量**：首先，选取RSC。**S for systematic** ，使用系统编码从而实现第一路直接为信息位，第二路为校验位，交织前如果信息序列的信息位中1相邻很近，那么输出码重就会相对较小，通过交织器使得交织后信息位中1相隔远一些，从而可以让第二路的输出码字重更大；而如果原始信息位中1相隔很远，则第一路就可以保证输出较大码字重量，第二路造成码字低重可以考第一路补偿；**R for recursive** ，递归进行校验位编码，即在寄存器中存取的是过去的校验输出而不只是过去的校验输入。存历史的校验位输出，可以使得新增的校验位和每一位历史输入都有关，比如传统的非递归是p4=u4+u3，但是在递归下p4=p3+u4=p2+u3+u4=p1+u2+u3+u4=u1+u2+u3+u4，校验位和过去的多个输入都有一定关系。
- **生成多项式的确定**：选用*本原多项式*作为反馈多项式，使递归被抵消的最小时间间隔最大化，从而让信息位的影响持续更久，为前馈产生更高重量的校验序列提供条件。[常用本原多项式查询表（Wikipedia）](https://en.wikipedia.org/wiki/Linear-feedback_shift_register#Example_polynomials_for_maximal_LFSRs)  前馈多项式应与反馈多项式**互素**，避免公因式约分导致递归特性受损。为兼顾 Turbo 码和独立卷积码的纠错性能，应尽可能增大重量为 2 的回零输入对应的最小校验重量，以及编码器的自由距离。固定反馈多项式为 $13_8$ 后，通过枚举不同的前馈结构，选取前馈多项式 $g(D)=1+D+D^3=15_8$，上述两项指标均达到 6，整体结构与Assignment 6中第一题一致。
<p align="center">
  <img src="./Pictures/RSC_structure.png"
       alt="RSC编码器结构" width="58%" align="middle">
  <img src="./Pictures/RSC_trellis_handwritten.jpg"
       alt="RSC状态转移表与Trellis手稿" width="40%" align="middle">
</p>

<p align="center">
  <img src="./Pictures/RSC_trellis.png"
       alt="RSC状态转移表与Trellis重绘版" width="80%">
</p>


### Viterbi 译码器设计

硬判决和软判决 Viterbi 译码的核心区别在于 BM（Branch Metric，分支度量）的计算方式。硬判决使用解调后的二进制序列计算汉明距离，软判决直接使用接收符号计算欧氏距离的平方，保留了信道观测的可靠性信息。因此，在设计 Viterbi 译码器时，只需针对两种判决方式分别设计分支度量计算函数，其余部分包括 PM（Path Metric，路径度量）的计算、幸存路径的选择以及最终的回溯译码均可复用。具体函数设计如下，供对照：

| 函数名称 | 功能 | 适用范围 |
|---|---|---|
| `Viterbi_hard_BM_cal()` | 计算汉明距离，获得硬判决分支度量 | 硬判决 |
| `Viterbi_soft_BM_cal()` | 计算欧氏距离平方，获得软判决分支度量 | 软判决 |
| `Viterbi_PM_cal()` | 执行 ACS（Add-Compare-Select），计算累计路径度量并记录幸存路径 | 共用 |
| `Viterbi_traceback()` | 从已知终止状态开始回溯，恢复原始信息序列 | 共用 |
| `Viterbi_decoder()` | 初始化译码器、选择判决模式、控制 Trellis 遍历及回溯流程 | 共用 |
