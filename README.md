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
- **Encoder** 仅使用固定的 $`(1,15/13)_8`$ RSC 编码器，含 3 个寄存器、8 个状态，标称码率为 $1/2$。`encoder.c` 已定义静态只读状态表，`encoder()` 的信息位编码和零状态终止待实现。后续 Turbo 的两路分量编码器复用该表，各自维护当前状态。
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
- **生成多项式的确定**：选用*本原多项式*作为反馈多项式，使递归被抵消的最小时间间隔最大化，从而让信息位的影响持续更久，为前馈产生更高重量的校验序列提供条件。[常用本原多项式查询表（Wikipedia）](https://en.wikipedia.org/wiki/Linear-feedback_shift_register#Example_polynomials_for_maximal_LFSRs)  前馈多项式应与反馈多项式**互素**，避免公因式约分导致递归特性受损。为兼顾 Turbo 码和独立卷积码的纠错性能，应尽可能增大重量为 2 的回零输入对应的最小校验重量，以及编码器的自由距离。固定反馈多项式为 $`13_8`$ 后，通过枚举不同的前馈结构，选取前馈多项式 $`g(D)=1+D+D^3=15_8`$，上述两项指标均达到 6，整体结构与Assignment 6中第一题一致。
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

### BCJR 译码器设计

Viterbi 译码追求**整个信息序列**的最优判决，而 BCJR 译码追求**每一个信息位**的最优判决，通过最大后验概率（Maximum A Posteriori, MAP）判决最小化比特误码率。BCJR 属于软输入软输出（Soft Input Soft Output, SISO）译码算法，同时也是后续 Turbo 迭代译码的基础。

- **单步转移度量（Transition Metric）**

  对于 Trellis 中某一时刻 $`t'`$ 的状态转移 $`\Omega\rightarrow\Omega'`$，假设输入信息位为 $`u_{t'}`$，对应的编码输出为 $`(c_{t'}^1,c_{t'}^2)`$，则其单步转移度量为

  ```math
  \Gamma_{\Omega\rightarrow\Omega'}
  =P_a(u_{t'})P_{\mathrm{ch}}(c_{t'}^1)P_{\mathrm{ch}}(c_{t'}^2)
  ```

  其中，$`P_a(u_{t'})`$ 为**发送先验概率（A Priori Probability）**。由于本设计中原始信息序列随机生成，0 与 1 等概率出现，因此 $`P_a(u_{t'}=0)=P_a(u_{t'}=1)=0.5`$。在后续 Turbo 迭代译码中，该先验概率可以由另一个分量译码器提供的外信息更新。

  $`P_{\mathrm{ch}}`$ 为**信道似然（Channel Likelihood）**。考虑 AWGN 信道模型 $`y_t=s+n`$，由于接收符号 $`y_t`$ 已知，因此可以根据假定的发送符号 $s$ 反推出信道需要产生的噪声 $`n=y_t-s`$。将该噪声代入高斯概率密度函数，即可得到对应的信道似然。

  由于高斯白噪声的实部与虚部相互独立，且方差均为 $`\sigma^2=N_0/2`$，结合本设计采用的 BPSK 调制方式，有

  ```math
  P_{\mathrm{ch}}(c_{t'}^1=0)
  \propto\exp\left(-\frac{\|y_t-(1,0)\|^2}{N_0}\right)
  ```

  ```math
  P_{\mathrm{ch}}(c_{t'}^1=1)
  \propto\exp\left(-\frac{\|y_t-(-1,0)\|^2}{N_0}\right)
  ```

  校验位 $`P_{\mathrm{ch}}(c_{t'}^2)`$ 同理计算。由于高斯概率密度函数的系数对于各个发送假设均相同，因此可以省略，后续统一归一化。

  BTW，此前软判决 Viterbi 的 BM 已经计算了两个接收符号与假定发送符号之间的欧氏距离平方和，因此两者在数学上存在以下关系（考虑到模块独立性及后续 Turbo 译码的需求，实际实现中不复用 BM 计算函数）。

  ```math
  \boxed{
  \Gamma_{\Omega\rightarrow\Omega'}
  \propto P_a(u_{t'})\exp\left(-\frac{BM}{N_0}\right)
  }
  ```

- **前向递推（Forward Trace）与后向递推（Backward Trace）**

  在确定各条边的转移度量 $`\Gamma`$ 后，即可计算 Trellis 中各个节点的前向度量 $A$ 和后向度量 $B$。

  **前向递推**利用过去的信道观测信息，计算到达当前状态的概率。查询当前状态的所有入边，根据全概率公式，将各前驱状态的前向度量与对应的转移度量相乘后求和。

  ```math
  \boxed{
  A_{t'}(\Omega)=N_A\sum_{\Omega_0\to\Omega}
  A_{t'-1}(\Omega_0)\Gamma_{\Omega_0\to\Omega}
  }
  ```

  **后向递推**假定当前处于某一状态，计算产生后续实际信道观测并最终回到零状态的似然。查询当前状态的所有出边，将各后继状态的后向度量与对应的转移度量相乘后求和。

  ```math
  \boxed{
  B_{t'}(\Omega)=N_B\sum_{\Omega\to\Omega'}
  \Gamma_{\Omega\to\Omega'}B_{t'+1}(\Omega')
  }
  ```

  其中 $`N_A`$、$`N_B`$ 为归一化系数。由于编码器采用零状态起始和零状态终止，设 $T=K+3$，则初始化为

  ```math
  A_0(\Omega)=B_T(\Omega)=
  \begin{cases}
  1,&\Omega=000\\
  0,&\text{otherwise}
  \end{cases}
  ```

  **个人理解**：将 Trellis 看作一个闯关游戏，前向递推关心从起点出发有多少人能到达当前关卡，后向递推关心从当前关卡出发有多少人能够最终通关。由于需要先知道后续关卡的通关率才能确定当前关卡的通关率，因此需要反向递推。整个过程中所有人的前进方向始终不变，这也解释了为什么前后向递推可以共用同一张转移度量表 $`\Gamma`$。

- **归一化处理（Normalization）**：由于概率度量的连续相乘可能导致数值下溢，因此在前向和后向递推过程中，每完成一个时刻的全部 8 个状态的计算后，分别进行统一归一化。由于归一化不会改变各状态之间的相对比例，因此不影响最终译码结果。

- **后验概率与对数似然比（LLR）**：对于 Trellis 中的任意一条边，$`A\Gamma B`$ 正比于所有经过该边的完整路径的权重之和。分别对输入为 0 和 1 的所有分支求和，记为

  ```math
  W_b=\sum_{(\Omega,\Omega')_b}
  A_{t'}(\Omega)\Gamma_{\Omega\to\Omega'}B_{t'+1}(\Omega'),
  \quad b\in\{0,1\}
  ```

  对其进行归一化即可得到后验概率，也可以直接计算对数似然比（Log-Likelihood Ratio, LLR），此时归一化系数自动抵消。

  ```math
  P(u_{t'}=b\mid\boldsymbol y)=\frac{W_b}{W_0+W_1}
  \qquad
  L_p(u_{t'})=\ln\frac{W_0}{W_1}
  ```

  LLR 的符号决定判决结果，绝对值反映判决的可靠程度。最终根据最大后验概率准则完成译码。

  ```math
  \hat u_{t'}=
  \begin{cases}
  0,&L_p(u_{t'})\geq 0\\
  1,&L_p(u_{t'})<0
  \end{cases}
  ```