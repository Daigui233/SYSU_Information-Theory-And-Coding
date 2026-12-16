# SYSU_Information-Theory-And-Coding
### 简单说一下，这个仓库是在原有template上进行拆包模块化做的，增强一下可读性，至于提交就fork到本地改完后再给我提PR吧，也不用开分支，交接的话提完PR我会看一把，最好在readme里面在给一下日志
### 目录结构

```text
.
├── main.c              # 仿真程序入口
├── common.h            # 公共参数配置
├── Encoder/            # 编码模块
│   ├── encoder.c
│   └── encoder.h
├── Decoder/            # 译码模块
│   ├── decoder.c
│   └── decoder.h
├── Channel/            # 调制与信道模块
│   ├── modulation.c
│   ├── modulation.h
│   ├── awgn.c
│   └── awgn.h
└── Reference/          # 课程设计要求及原始模板
    ├── Course Work.pdf
    └── Template.c
```

### 模块功能

- **Main**：负责随机信息生成、有效码率计算、SNR 设置、各模块调用、BER 统计及仿真结果输出。
- **Encoder**：负责编码器状态表管理、信息编码及尾比特处理，后续计划实现 RSC 和 Turbo 编码器。
- **Channel**：负责 BPSK 调制、AWGN 信道模拟及硬判决解调。
- **Decoder**：负责接收序列的译码与信息恢复，后续计划实现硬判决 Viterbi、软判决 Viterbi、BCJR 和 Turbo 译码器。
- **Common**：负责公共参数及信息帧长度的配置。

### 仿真流程

随机信息生成 → 编码 → BPSK 调制 → AWGN 信道 → 解调 → 译码 → BER 统计

各模块通过函数参数传递数据，降低模块间的耦合度，便于独立开发、调试及算法替换。

### 当前进度

- [x] 原始模板模块化重构
- [x] BPSK 调制与硬判决解调
- [x] AWGN 信道模拟
- [ ] RSC 编码器
- [ ] Hard-decision Viterbi Decoder
- [ ] Soft-decision Viterbi Decoder
- [ ] BCJR Decoder
- [ ] Turbo Encoder / Decoder
- [ ] BER 性能仿真与对比分析

