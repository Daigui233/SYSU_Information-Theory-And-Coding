<div align="center">

# SYSU_Information-Theory-And-Coding

<p>
  <img src="./Pictures/badge_sysu.svg" alt="SYSU">
  <img src="https://img.shields.io/badge/Language-C11-00599C" alt="Language C11">
  <a href="./Reference/3GPP%20LTE.pdf"><img src="https://img.shields.io/badge/Standard-3GPP%20LTE-D97706" alt="3GPP LTE"></a>
  <a href="./LICENSE"><img src="https://img.shields.io/badge/License-MIT-2563EB" alt="MIT License"></a>
</p>

<p>
  <a href="#目录结构">目录结构</a> ·
  <a href="#项目结构图">项目结构图</a> ·
  <a href="#设计过程笔记">设计过程笔记</a> ·
  <a href="#实验结果">实验结果</a> ·
  <a href="#个人心得">个人心得</a>
</p>

</div>

<details>
<summary><b>展开完整子目录</b></summary>

- [目录结构](#目录结构)
- [项目结构图](#项目结构图)
- [设计过程笔记](#设计过程笔记)
  - [设计RSC编码器](#设计rsc编码器)
  - [Viterbi 译码器设计](#viterbi-译码器设计)
  - [BCJR 译码器设计](#bcjr-译码器设计)
  - [Turbo 编码器设计](#turbo-编码器设计)
  - [Turbo 译码器设计](#turbo-译码器设计)
  - [Log-MAP 与 Max-Log-MAP](#log-map-与-max-log-map)
- [实验结果](#实验结果)
  - [香农限评判基准](#香农限评判基准)
  - [实验一：各编译码方案误码率性能对比](#实验一各编译码方案误码率性能对比)
  - [实验二：三种 MAP 算法性能与耗时对比](#实验二三种-map-算法性能与耗时对比)
  - [实验三：Turbo 迭代轮次对比](#实验三turbo-迭代轮次对比)
  - [实验四：交织长度对比](#实验四交织长度对比)
- [个人心得](#个人心得)

</details>

## 目录结构

```text
.
├── main.c                  # 仿真参数配置、静态数组定义与主仿真流程
├── LICENSE                 # MIT 开源许可证
├── Tables/                 # RSC 状态转移表与 LTE QPP 交织器参数表
│   ├── tables.c
│   └── tables.h
├── Encoder/                # RSC 编码器与 Turbo 编码器（未打孔 / 交替打孔）
│   ├── encoder.c
│   └── encoder.h
├── Decoder/                # 硬/软判决 Viterbi、BCJR（Prob/Log/Max-Log）与 Turbo 译码器
│   ├── decoder.c
│   └── decoder.h
├── Channel/                # BPSK 调制解调与 AWGN 信道模块
│   ├── modulation.c
│   ├── modulation.h
│   ├── awgn.c
│   └── awgn.h
├── Pictures/               # 项目结构图、编码器结构图、状态表、Trellis 与 LTE 标准参考图
├── Result/                 # 仿真数据与 MATLAB 绘图结果
│   ├── Data/               # 按 4 组实验分类的原始 CSV 数据
│   └── Figures/            # 实验对比曲线与耗时柱状图（300 DPI PNG）
└── Reference/              # 课程设计要求、LTE 标准与原始模板
    ├── 3GPP LTE.pdf
    ├── Course Work.pdf
    └── Template.c
```

## 项目结构图

<p align="center">
  <img src="./Pictures/Project_Architecture.png" alt="项目结构与函数调用关系总览" width="96%">
</p>

## 设计过程笔记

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

> [!TIP]
> 想看译码器如何在 Trellis 上一步步选择幸存路径？可以试试 [Triwalt](https://github.com/Triwalt/Viewterbi) 开发的 [Viewterbi 在线演示](https://viewterbi.vercel.app/)。
> 除了硬判决和软判决 Viterbi 译码，还可以逐步观察 BCJR 的前向和后向递推过程。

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

$`P_{\mathrm{ch}}`$ 为**信道似然（Channel Likelihood）**。考虑 AWGN 信道模型 $`y_t=s+n`$，由于接收符号 $`y_t`$ 已知，因此可以根据假定的发送符号 $`s`$ 反推出信道需要产生的噪声 $`n=y_t-s`$。将该噪声代入高斯概率密度函数，即可得到对应的信道似然。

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

在确定各条边的转移度量 $`\Gamma`$ 后，即可计算 Trellis 中各个节点的前向度量 $`A`$ 和后向度量 $`B`$。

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

其中 $`N_A`$、$`N_B`$ 为归一化系数。由于编码器采用零状态起始和零状态终止，设 $`T=K+3`$，则初始化为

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

### Turbo 编码器设计

本设计参考 3GPP TS 36.212 中 LTE 的 Turbo 编码器结构，采用两个相同的八状态 RSC 编码器进行并行级联。恰好此前本设计选取的 RSC 生成多项式 $`(1,15/13)_8`$ 与 LTE 标准中的分量编码器一致，因此可以直接复用此前实现的 RSC 编码器。（说实话本来没发现，当时只是觉得看Assignment 6的RSC结构挺顺眼，就用了，在找interleaver设计的时候发现LTE标准给了参考，就拿过来用呗）

<p align="center">
  <a href="https://www.etsi.org/deliver/etsi_ts/136200_136299/136212/19.02.00_60/ts_136212v190200p.pdf#page=16">
    <img src="./Pictures/LTE_Turbo_encoder.png" width="650">
  </a>
  <br>
  <sub>Figure 5.1.3-2 — Structure of rate 1/3 turbo encoder（点击图片可直接跳转至标准原文）</sub>
</p>

- **编码器结构**

原始信息序列直接送入第一个 RSC 编码器，同时经过交织器后送入第二个 RSC 编码器。由于两个分量编码器均采用系统编码，第二路系统位可以通过第一路系统位交织得到，因此无需重复发送。最终每个信息位对应一个系统位及两个校验位，未打孔时标称码率为 $`1/3`$。

- **交织器设计（Interleaver）**

对于 RSC 编码器，某些低信息重的输入序列可能使递归过程迅速抵消，从而产生低码重的编码序列。交织器通过改变信息位之间的相对位置，降低同一信息序列在两个分量编码器中同时产生低码重输出的可能性，从而改善 Turbo 码的距离特性及纠错性能。

本设计采用 LTE 标准中规定的二次置换多项式交织器，其交织规则见 [3GPP TS 36.212 Section 5.1.3.2.3](https://www.etsi.org/deliver/etsi_ts/136200_136299/136212/19.02.00_60/ts_136212v190200p.pdf#page=17)。

```math
\boxed{\Pi(i)=(f_1i+f_2i^2)\bmod K}
```

```math
u'_i=u_{\Pi(i)},\quad i=0,1,\ldots,K-1
```

其中 $`K`$ 为交织长度，$`f_1`$ 和 $`f_2`$ 为与交织长度对应的参数。参数的选取首先需要保证置换的合法性，即交织前后的每个索引均有且仅有一个对应关系。在此基础上，进一步考虑交织扩散度、Turbo 码的最小码距以及硬件并行实现复杂度等因素，通过参数搜索及性能评估确定合适的参数组合。（这个应该是LTE标准确定交织器表所考虑的因素，能力有限直接拿来主义了）。此外，由于LTE标准只提供了188种交织长度及其对应的参数组合，当信息序列长度不在这188种内时，常通过在序列起始位置添加填充位来补齐到相邻的 **“合法”** 信息序列长度。

<p align="center">
  <a href="https://www.etsi.org/deliver/etsi_ts/136200_136299/136212/19.02.00_60/ts_136212v190200p.pdf#page=18">
    <img src="./Pictures/LTE_QPP_table.png" width="60%">
  </a>
  <br>
  <sub>Table 5.1.3-3 — Turbo code internal interleaver parameters（点击图片可直接跳转至标准原文）</sub>
</p>

- **尾比特处理（Trellis Termination）**

此前在设计 RSC 编码器时已经考虑了尾比特处理，因此仅需对有效信息序列进行交织，两个分量编码器分别复用 `RSC_encoder()` 完成编码及零状态终止，共额外产生 12 bit 编码输出。

- **打孔处理（Puncturing）**

LTE 标准采用速率匹配机制，通过循环缓冲区及比特选择实现不同码率
（[3GPP TS 36.212 Section 5.1.4.1.2](https://www.etsi.org/deliver/etsi_ts/136200_136299/136212/19.02.00_60/ts_136212v190200p.pdf#page=23)），
为简化实现，本设计采用第六章作业中的固定打孔矩阵。

```math
P=\begin{bmatrix}
0&1\\
1&0
\end{bmatrix}
```

系统位始终保留，奇数时刻发送第二路校验位，偶数时刻发送第一路校验位。**注意！！！终止阶段不参与打孔。由于编码器采用零状态终止，最终状态已知，完整保留终止阶段的编码输出可以为 BCJR 的后向递推提供更多信道观测信息，从而提高末尾信息位的译码可靠性。**

- **码字排列**

记两个分量编码器产生的终止编码序列分别为 $`\boldsymbol{\tau}_1`$ 和 $`\boldsymbol{\tau}_2`$，均置于码字末尾。

未打孔时，$`N=3K+12`$，标称码率为 $`1/3`$。

```math
\boldsymbol{c}=[u_1,p_1^{(1)},p_1^{(2)},u_2,p_2^{(1)},p_2^{(2)},\ldots,\boldsymbol{\tau}_1,\boldsymbol{\tau}_2]
```

交替打孔后，$`N=2K+12`$，标称码率为 $`1/2`$。

```math
\boldsymbol{c}=[u_1,p_1^{(2)},u_2,p_2^{(1)},u_3,p_3^{(2)},u_4,p_4^{(1)},\ldots,\boldsymbol{\tau}_1,\boldsymbol{\tau}_2]
```

### Turbo 译码器设计

Turbo 译码器由两个软输入软输出（SISO）的 BCJR 译码器组成，分别对应编码端的两个 RSC 编码器。两个译码器通过不断交换外信息（Extrinsic Information），逐步改善对各个信息位的判断。

- **接收序列拆分及打孔恢复**

根据编码时的码字排列方式，将接收符号拆分为系统位及两路校验位对应的接收符号，分别构造两个 BCJR 译码器的输入。由于第二路校验位本身就是由交织后的信息序列编码产生的，因此仅需对系统位接收符号进行交织。两个分量编码器的终止序列分别追加至对应的译码器输入末尾。

对于被打孔的校验位，由于信道没有提供任何关于该位的观测信息，因此假定发送 0 和 1 的信道似然相等。

```math
P_{\mathrm{ch}}(p_t=0)=P_{\mathrm{ch}}(p_t=1)=0.5
```

BTW，由于此前 BCJR 译码过程中只关心不同分支之间的相对度量，因此两者也可以同时取 1，直接消除该项对分支度量的影响。（Pch不必归一化）

- **外信息计算（Pe）**

回顾此前 BCJR 译码器中后验概率的计算，将单步转移度量 $`\Gamma`$ 展开，并提取具有相同输入位的分支所共有的先验概率及系统位信道似然，得到

```math
P_p(u_t=b)\propto
P_a(u_t=b)P_{\mathrm{ch}}(u_t=b)
\underbrace{
\sum_{(\Omega,\Omega')_b}
A_t(\Omega)P_{\mathrm{ch}}(p_t)B_{t+1}(\Omega')
}_{\text{Extrinsic Information}}
```

因此外信息可以通过以下公式求得，并对 0 和 1 两种取值进行归一化。

```math
\boxed{
P_e(u_t=b)\propto
\frac{P_p(u_t=b)}
{P_a(u_t=b)P_{\mathrm{ch}}(u_t=b)}
}
```

**个人理解**：两个 BCJR 译码器对于系统位的信道观测是共享的，但是两路校验位的信道观测是各自独有的。因此，在向另一个译码器传递对于某一信息位的认识时，需要剔除对方已经提供的先验概率以及双方共享的系统位信道观测，避免同一份信息被反复利用，导致译码器对错误的判断越来越确信。剩下的部分就是通过自身独有的校验位、其他时刻的信息以及 Trellis 约束推断出来的关于当前信息位的新认识，即外信息。

- **迭代译码（Iterative Decoding）**

初始时，BCJR 1 对于各个信息位均没有任何先验认识，因此初始化 $`P_a(u_t=0)=P_a(u_t=1)=0.5`$。经过第一次 BCJR 译码后，BCJR 1 根据自身的校验位及 Trellis 约束等获得对于各个信息位的外信息，经过交织后传递给 BCJR 2，作为其先验概率。此时 BCJR 2 已经具备了由 BCJR 1 提供的对于整帧信息序列的基础认识，在此基础上结合自身的校验位及 Trellis 约束进行译码，再将获得的外信息经过解交织后传递回 BCJR 1，作为下一轮迭代的先验概率。

**个人理解**：虽然在计算某一信息位的外信息时剔除了该位的先验概率，但是其他信息位的先验概率仍然参与了前向及后向递推。由于卷积码中不同信息位之间存在编码约束，因此对于某一信息位认识的改善，又可以帮助其他信息位的译码。通过交织及解交织，这种认识的改善可以在两个不同的 Trellis 中不断传播，这也是迭代译码能够获得性能增益的原因。

### Log-MAP 与 Max-Log-MAP

- **对数域运算（Log-MAP）**

此前 BCJR 译码过程中虽然采用了归一化处理，但仍然可能在信道似然计算及概率连续相乘时发生浮点数下溢。因此可以将整个译码过程转换至对数域，利用对数运算将乘法转换为加法。**简单地说，就是把所有概率全部取对数，把原来的概率乘改成加，概率加用log-MAP或max-log-MAP保留修正项/忽略修正项处理。**

对于概率域中的加法，令 $`x=\ln a`$，$`y=\ln b`$，则有

```math
\boxed{
\max^*(x,y)=\ln(e^x+e^y)
=\max(x,y)+\ln(1+e^{-|x-y|})
}
```

该运算称为 Jacobian Logarithm。其中第二项为修正项，当 $`x`$ 与 $`y`$ 差距较大时，修正项趋近于 0。直接舍弃修正项即可得到 Max-Log-MAP 算法，以一定的译码性能损失换取计算复杂度的降低。

```math
\boxed{\max^*(x,y)\approx\max(x,y)}
```

- **对数域 BCJR 递推**

记 $`A^*=\ln A`$、$`B^*=\ln B`$、$`\Gamma^*=\ln\Gamma`$，则单步转移度量、前向递推及后向递推分别转换为

```math
\Gamma^*_{\Omega\to\Omega'}
=\ln P_a(u_t)+\ln P_{\mathrm{ch}}(u_t)+\ln P_{\mathrm{ch}}(p_t)
```

```math
A^*_{t+1}(\Omega')
=\max_{\Omega\to\Omega'}^*
\left[A_t^*(\Omega)+\Gamma^*_{\Omega\to\Omega'}\right]
```

```math
B_t^*(\Omega)
=\max_{\Omega\to\Omega'}^*
\left[B_{t+1}^*(\Omega')+\Gamma^*_{\Omega\to\Omega'}\right]
```

其中概率域的 1 和 0 在对数域中分别对应 0 和 $`-\infty`$。归一化操作也可以简化为每完成一拍递推，将该时刻所有状态度量统一减去其中的最大值，从而保持各状态之间的相对差值不变。

- **后验信息及外信息计算**

分别对输入为 0 和 1 的所有分支进行 $`\max^*`$ 运算，得到

```math
W_b^*=\max_{(\Omega,\Omega')_b}^*
\left[A_t^*(\Omega)+\Gamma^*_{\Omega\to\Omega'}+B_{t+1}^*(\Omega')\right]
```

此时后验对数似然比（LLR）可以直接通过减法得到，外信息的计算也由此前的除法转换为减法。

```math
\boxed{L_p(u_t)=W_0^*-W_1^*}
```

```math
\boxed{L_e(u_t)=L_p(u_t)-L_a(u_t)-L_{\mathrm{ch}}(u_t)}
```

由于 LLR 本身已经体现了两种取值的相对可能性，因此 Turbo 迭代过程中可以直接传递外信息的 LLR，无需重新转换为概率并进行归一化。初始等概先验对应 $`L_a=0`$，被打孔的校验位对应 $`L_{\mathrm{ch}}=0`$，最终根据后验 LLR 的正负完成判决。

## 实验结果

所有实验均在 BPSK + AWGN 信道下完成仿真，原始数据存放于 `Result/Data/`，图像由 MATLAB 绘制并保存于 `Result/Figures/`。

### 香农限评判基准

由实值 AWGN 信道容量定理 $`C = \frac{1}{2}\log_2\!\left(1 + \frac{2 R E_b}{N_0}\right) \ge R`$，可得给定码率 $`R`$ 下实现可靠通信所需的理论最低信噪比（香农限）：

```math
\left(\frac{E_b}{N_0}\right)_{\min} = \frac{2^{2R} - 1}{2R}
```

代入本工程的两种码率，对应 $`R = 1/2`$ 为 $`0.00\text{ dB}`$、$`R = 1/3`$ 为 $`-0.55\text{ dB}`$。在图中引入香农限有三个作用：
- **理论天花板**：明确该码率下任意编码方案都无法突破的极限下界。
- **性能标尺**：用 BER 曲线距离香农限的差值，直观衡量编码方案逼近信道容量的程度。
- **区域划分**：香农限左侧基本无法实现可靠译码（迭代再多也无增益），右侧才是编码真正发挥纠错能力的瀑布区。

### 实验一：各编译码方案误码率性能对比

统一控制信息序列长度 $`K = 1024`$，对比未编码 BPSK 理论曲线、RSC（硬判决 Viterbi、软判决 Viterbi、BCJR Log-MAP）以及 Turbo 码（交替打孔 $`R=1/2`$、未打孔 $`R=1/3`$，均采用 Log-MAP 与 8 轮迭代）。

<p align="center">
  <img src="./Result/Figures/Exp1_All_Schemes_BER.png" alt="实验一：各编译码方案误码率性能对比" width="80%">
</p>

- 以 $`\text{BER} = 10^{-4}`$ 为基准，性能排序为：**未编码（约 8.4 dB）< 硬判决 Viterbi（约 7.1 dB）< 软判决 Viterbi / BCJR（约 4.7 dB）< Turbo 交替打孔 R=1/2（1.50 dB）< Turbo 未打孔 R=1/3（约 0.82 dB）**。
- 软判决相比硬判决获得约 **2.4 dB** 增益；BCJR 在低 SNR 下略优于软判决 Viterbi（MAP 最小化比特误码率），中高 SNR 下两者基本重合。
- 同为 $`1/2`$ 码率时，Turbo 码比单 RSC 再提升约 **3.2 dB**，距香农限仅 **1.5 dB**；未打孔 Turbo（$`R=1/3`$）进一步逼近至距香农限约 **1.4 dB**。

### 实验二：三种 MAP 算法性能与耗时对比

固定 Turbo 交替打孔（$`R=1/2`$）、$`K = 1024`$、6 轮迭代，对比概率域 MAP（Prob-MAP）、对数域 Log-MAP 与 Max-Log-MAP 的误码率及 500 帧单核平均译码耗时。

<p align="center">
  <img src="./Result/Figures/Exp2_MAP_Algorithms_BER.png" alt="实验二：三种 MAP 算法 BER 对比" width="54%" align="middle">
  <img src="./Result/Figures/Exp2_MAP_Runtime.png" alt="实验二：三种 MAP 算法运行耗时对比" width="44%" align="middle">
</p>

- **Prob-MAP 与 Log-MAP** 性能几乎完全重合，验证了精确 $`\max^*`$ 在数学上与概率域等价，同时 Log-MAP 彻底消除了高 SNR 下概率连乘下溢的风险。
- **Max-Log-MAP** 舍弃 Jacobian 修正项后，瀑布区右移约 **0.4 dB**，但单帧耗时由 `8.19 ms` 降至 `2.10 ms`（提速约 **3.9 倍**），体现了性能与复杂度的工程折中。

### 实验三：Turbo 迭代轮次对比

固定 Turbo 交替打孔（$`R=1/2`$）、$`K = 1024`$、Log-MAP，对比 1、2、4、6、8 轮迭代的误码率变化。

<p align="center">
  <img src="./Result/Figures/Exp3_Turbo_Iterations_BER.png" alt="实验三：迭代轮次对 Turbo 译码性能的影响" width="80%">
</p>

- 在香农限左侧（$`\text{SNR} < 0\text{ dB}`$）各轮次曲线几乎重合，噪声过大时迭代无法形成有效正反馈。
- 进入瀑布区后前 4 轮迭代增益最显著，**6 ~ 8 轮已基本收敛**，印证了 LTE 标准默认选用 6 ~ 8 轮迭代的合理性。

### 实验四：交织长度对比

固定 Turbo 交替打孔（$`R=1/2`$）、Log-MAP、6 轮迭代，对比 LTE 交织长度 $`K = 40, 256, 1024, 4096`$ 的误码率曲线。

<p align="center">
  <img src="./Result/Figures/Exp4_Interleaver_Length_BER.png" alt="实验四：交织长度对 Turbo 译码性能的影响" width="80%">
</p>

- 随着 $`K`$ 从 40 增大至 4096，瀑布区明显左移且更陡峭（$`K = 4096`$ 在 $`1.50\text{ dB}`$ 处 BER 已降至 $`2.44 \times 10^{-7}`$），直观印证了码长越长越逼近香农容量 $`C`$。
- $`K = 256`$ 在 $`2.75 \sim 3.50\text{ dB}`$ 处清晰出现了斜率放缓的 **Error Floor（约 $`10^{-6}`$ 量级）**；而 $`K = 1024`$ 与 $`4096`$ 借助 LTE QPP 交织器在更高 SNR 下（$`1.6 \times 10^7 \sim 2.0 \times 10^7\text{ bit}`$ 仿真）直接达到零误码，平层被进一步压低至 $`10^{-7}`$ 以下。

## 个人心得

- log 域计算相比于 prob 域需要多很多 `NaN` 和 `INFINITY` 的检查。
- 实际存储浮点数精度有限，所以一般会需要在对数域进行迭代；但是同时如果迭代后 $`P_p`$ 变为 0 或 1，则会导致计算 $`P_e`$ 外信息的时候可能出现 `0/0` 的情况，所以当接近 0/1 的时候就要保留一个接近 0/1 的上下限。
- 特别是像在 Turbo 译码（BCJR 没有迭代还好一些），很容易出现下溢，这个时候虽然用了对数域计算，但是也还是会存在问题，比如随着迭代过程中会越来越确信，最终可能达到精确的 0 和 1 的后验概率，这个时候计算外信息可能出现 `0/0` 的情况，所以要做很多合法性以及下溢的检验，这个单凭我的个人能力真的没办法考虑全部（无论是浮点精度问题还是合法性检验）。