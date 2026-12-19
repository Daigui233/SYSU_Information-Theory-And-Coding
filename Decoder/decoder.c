#include "decoder.h"
#include "../Tables/tables.h"

#include <math.h>
#include <stdio.h>

/* 保留 main.c 使用的硬判决译码入口。 */
void decoder(const int re_codeword[], int codeword_length, int de_message[], int info_length)
{
}

/* ============================== Viterbi 译码 ============================== */

/* 硬判决，计算接收比特对与四种编码输出的汉明距离。 */
static void Viterbi_hard_BM_cal(const int received[2], double BM[4])
{
    /* 将接收bit和假定输出bit进行^(异或)来进行硬判决 */
    BM[0] = (received[0] ^ 0) + (received[1] ^ 0);  // 假定输出为 00 的边
    BM[1] = (received[0] ^ 0) + (received[1] ^ 1);  // 假定输出为 01 的边
    BM[2] = (received[0] ^ 1) + (received[1] ^ 0);  // 假定输出为 10 的边
    BM[3] = (received[0] ^ 1) + (received[1] ^ 1);  // 假定输出为 11 的边
}

/* 软判决，计算接收符号对与四种候选 BPSK 符号对的欧氏距离平方。 */
static void Viterbi_soft_BM_cal(const double received[2][2], double BM[4])
{
    double r0 = received[0][0];  // 系统位(索引[0])，接收符号实部（索引[0]）
    double r1 = received[1][0];  // 校验位(索引[1])，接收符号实部（索引[0]）

    // 两个接收符号的虚部距离平方和
    double imag = received[0][1] * received[0][1]
                + received[1][1] * received[1][1];

    BM[0] = (r0-1)*(r0-1) + (r1-1)*(r1-1) + imag;  // 假定输出为 00 的边
    BM[1] = (r0-1)*(r0-1) + (r1+1)*(r1+1) + imag;  // 假定输出为 01 的边
    BM[2] = (r0+1)*(r0+1) + (r1-1)*(r1-1) + imag;  // 假定输出为 10 的边
    BM[3] = (r0+1)*(r0+1) + (r1+1)*(r1+1) + imag;  // 假定输出为 11 的边
}

/* 结合 prev_row 中的累计 PM 和当前 BM，将各状态的最小累计 PM、前驱状态和输入位写入 curr_row。 */
static void Viterbi_PM_cal(const double BM[4], const Survivor prev_row[8],
                           Survivor curr_row[8])
{
    for (int i = 0; i < 8; i++)
    {
        BackwardTransition edge0 = backward_table[i][0]; // 输入为 0 的入边
        BackwardTransition edge1 = backward_table[i][1]; // 输入为 1 的入边

        double PM0 = prev_row[edge0.prev_state].PM + BM[edge0.output]; //计算输入为 0 的入边的累计路径度量
        double PM1 = prev_row[edge1.prev_state].PM + BM[edge1.output]; //计算输入为 1 的入边的累计路径度量
        
        /* 更新survivor_table，即每一个当前时刻对应的PM、前驱状态、输入 */
        if (PM0 == INFINITY && PM1 == INFINITY)
        {
            curr_row[i].PM = INFINITY;
            curr_row[i].prev_state = -1;
            curr_row[i].input = -1;
        }   // 处理初始时可能存在的不可达问题
        else if (PM0 <= PM1)
        {
            curr_row[i].PM = PM0;
            curr_row[i].prev_state = edge0.prev_state;
            curr_row[i].input = 0;
        }
        else
        {
            curr_row[i].PM = PM1;
            curr_row[i].prev_state = edge1.prev_state;
            curr_row[i].input = 1;
        }
    }  
}

/* 从零终态回溯幸存路径，只恢复 info_length 个信息位。 */
static void Viterbi_traceback(const Survivor survivor_table[][8],
                              int info_length, int de_message[])
{
    int state = 0;  // 已知终止状态为 000

    /* t=0 时为初始状态时为survivor_table预留的一行，只有初始000有效，所以t=0到1的边才有信息bit */ 
    for (int t = info_length + 3; t > 0; t--) 
    {
        Survivor current = survivor_table[t][state];

        // 跳过尾比特，只保存有效信息位
        if (t <= info_length)
        {
            de_message[t - 1] = current.input;
        }

        // 更新状态，继续向前回溯
        state = current.prev_state;
    }
}

/* 总体 Viterbi 译码函数 */
void Viterbi_decoder(const int re_codeword[], const double rx_symbol[][2],
                     int codeword_length, int de_message[], int info_length,
                     ViterbiMode mode)
{
    /* ==================== 参数及变量定义 ==================== */

    int T = codeword_length / 2;
    double BM[4];

    /* ==================== 幸存路径表初始化 ==================== */

    /* 第 0 行为初始状态，编码器从零状态出发，没有前驱分支；第 1~T 行将在 Trellis 遍历中逐行覆盖。 */
    for (int s = 0; s < 8; s++)
    {
        survivor_table[0][s].prev_state = -1;
        survivor_table[0][s].input = -1;
        survivor_table[0][s].PM = (s == 0) ? 0.0 : INFINITY;
    }

    /* ==================== Trellis 遍历 ==================== */

    for (int t = 0; t < T; t++)
    {
        /* 传入首地址，BM计算器内把首地址对应的两位存入对应received内 */
        if (mode == VITERBI_HARD)
            Viterbi_hard_BM_cal(&re_codeword[2 * t], BM);
        else
            Viterbi_soft_BM_cal(&rx_symbol[2 * t], BM);

        Viterbi_PM_cal(BM, survivor_table[t], survivor_table[t + 1]);
    }

    /* ==================== 幸存路径回溯 ==================== */

    Viterbi_traceback(survivor_table, info_length, de_message);
}


/* ================================== BCJR 译码 ================================== */

/* 对数域加法：Log-MAP 计算 Jacobian 修正项，Max-Log-MAP 舍弃修正项直接取最大值。 */
static double BCJR_max_star(double x, double y, MAPMode map_mode)
{
    /* 我不会，但是感觉是用log的八股文：处理特殊情况，避免 log1p(exp(-|x-y|)) 出现 NaN 或 Inf */
    if (isnan(x) || isnan(y))
        return NAN;
    if (x == -INFINITY)
        return y;
    if (y == -INFINITY)
        return x;

    /* 计算对数域对应的概率域加法结果 */
    double max_val = (x > y) ? x : y;
    if (map_mode == MAP_LOG)
        return max_val + log1p(exp(-fabs(x - y)));  // log-map含有修正项
    else
        return max_val;
}

/* 计算当前时刻的信道似然及单步转移度量 Gamma */
static void BCJR_Gamma_cal(const double received[2][2],
                           double N0, const double Pa[2],
                           double Gamma[4], MAPMode map_mode)
{
    double x_u = received[0][0], y_u = received[0][1]; // 系统位接收符号的实部和虚部
    double x_p = received[1][0], y_p = received[1][1]; // 校验位接收符号的实部和虚部

    if (map_mode == MAP_PROB)
    {
        /* ==================== 概率域 MAP ==================== */

        /* 变量定义 */
        double Pch_u[2];  // 系统位的信道似然
        double Pch_p[2];  // 校验位的信道似然

        /* 信道似然计算，假定发送 0 和 1 时的 BPSK 符号分别为 (1, 0) 和 (-1, 0) */
        Pch_u[0] = exp(-((x_u - 1) * (x_u - 1) + y_u * y_u) / N0);
        Pch_u[1] = exp(-((x_u + 1) * (x_u + 1) + y_u * y_u) / N0);
        Pch_p[0] = exp(-((x_p - 1) * (x_p - 1) + y_p * y_p) / N0);
        Pch_p[1] = exp(-((x_p + 1) * (x_p + 1) + y_p * y_p) / N0);

        /* 单步转移概率计算，按系统位选取当前信息位的先验概率 */
        Gamma[0] = Pa[0] * Pch_u[0] * Pch_p[0];  // 转移边 output = 00
        Gamma[1] = Pa[0] * Pch_u[0] * Pch_p[1];  // 转移边 output = 01
        Gamma[2] = Pa[1] * Pch_u[1] * Pch_p[0];  // 转移边 output = 10
        Gamma[3] = Pa[1] * Pch_u[1] * Pch_p[1];  // 转移边 output = 11
    }
    else
    {
        /* ==================== Log-MAP / Max-Log-MAP（两者处理方法一样） ==================== */

        double log_Pa[2];     // 信息位的对数先验概率
        double log_Pch_u[2];  // 系统位的对数信道似然
        double log_Pch_p[2];  // 校验位的对数信道似然

        /* 对数先验概率计算，先验概率为 0 时对数度量为 -INFINITY，小于零无效NAN（not a number） */
        log_Pa[0] = (Pa[0] > 0.0) ? log(Pa[0]) : ((Pa[0] == 0.0) ? -INFINITY : NAN);
        log_Pa[1] = (Pa[1] > 0.0) ? log(Pa[1]) : ((Pa[1] == 0.0) ? -INFINITY : NAN);

        /* 对数信道似然计算，直接计算指数项，避免先 exp 再 log */
        log_Pch_u[0] = -((x_u - 1) * (x_u - 1) + y_u * y_u) / N0;
        log_Pch_u[1] = -((x_u + 1) * (x_u + 1) + y_u * y_u) / N0;
        log_Pch_p[0] = -((x_p - 1) * (x_p - 1) + y_p * y_p) / N0;
        log_Pch_p[1] = -((x_p + 1) * (x_p + 1) + y_p * y_p) / N0;

        /* 单步对数转移度量计算 */
        Gamma[0] = log_Pa[0] + log_Pch_u[0] + log_Pch_p[0];  // 转移边 output = 00
        Gamma[1] = log_Pa[0] + log_Pch_u[0] + log_Pch_p[1];  // 转移边 output = 01
        Gamma[2] = log_Pa[1] + log_Pch_u[1] + log_Pch_p[0];  // 转移边 output = 10
        Gamma[3] = log_Pa[1] + log_Pch_u[1] + log_Pch_p[1];  // 转移边 output = 11
    }
}

/* 通过 backward_table 查询入边，结合 A_prev 和 Gamma 递推并归一化 A_curr。 */
static void BCJR_forward(const double Gamma[4],
                         const double A_prev[8], double A_curr[8],
                         MAPMode map_mode)
{
    if (map_mode == MAP_PROB)
    {
        /* ==================== 概率域 MAP ==================== */

        double sum = 0.0; // 累积概率和为归一化准备

        /* 前向递推，遍历每个目的状态的两条入边 */
        for (int i = 0; i < 8; i++)
        {
            BackwardTransition edge0 = backward_table[i][0];
            BackwardTransition edge1 = backward_table[i][1];

            A_curr[i] = A_prev[edge0.prev_state] * Gamma[edge0.output]
                      + A_prev[edge1.prev_state] * Gamma[edge1.output];

            sum += A_curr[i];
        }

        /* 对当前时刻的 8 个状态统一归一化 */
        if (sum <= 0.0 || !isfinite(sum))
        {
            fprintf(stderr, "BCJR_forward: invalid sum.\n");
            return;
        }   // 虽然归一化能够缓解下溢，但仍然需要检查 sum 是否有效，避免除以 0 或者非有限数。

        for (int i = 0; i < 8; i++)
        {
            A_curr[i] /= sum;
        }
    }
    else
    {
        /* ==================== Log-MAP / Max-Log-MAP ==================== */

        /* 用 max_val 归一化只需极低的比较和减法开销，就能在不改变状态相对
        差值（不影响译码结果）的前提下，把每拍最大值锁在 0、避免 -∞ 异常，
        同时彻底防止溢出和长帧精度丢失 */

        double max_val = -INFINITY; // 记录当前时刻最大对数度量，为归一化准备

        /* 对数域前向递推，遍历每个目的状态的两条入边 */
        for (int i = 0; i < 8; i++)
        {
            BackwardTransition edge0 = backward_table[i][0];
            BackwardTransition edge1 = backward_table[i][1];

            double path0 = A_prev[edge0.prev_state] + Gamma[edge0.output];
            double path1 = A_prev[edge1.prev_state] + Gamma[edge1.output];

            A_curr[i] = BCJR_max_star(path0, path1, map_mode);

            if (A_curr[i] > max_val)
                max_val = A_curr[i];    // 更新对应的最大值，为归一化做准备
        }

        /* 对当前时刻的 8 个状态统一减去最大值完成归一化
         *（原理：同减 max_val 等于将概率域中最大度量的值归一化） */
        if (!isfinite(max_val))
        {
            fprintf(stderr, "BCJR_forward: invalid max_val.\n");
            return;
        }

        for (int i = 0; i < 8; i++)
        {
            if (A_curr[i] != -INFINITY)
                A_curr[i] -= max_val;   // 归一化处理
        }
    }
}


/* 通过 forward_table 查询出边，结合 B_next 和 Gamma 递推并归一化 B_curr。 */
static void BCJR_backward(const double Gamma[4],
                          const double B_next[8], double B_curr[8],
                          MAPMode map_mode)
{
    if (map_mode == MAP_PROB)
    {
        /* ==================== 概率域 MAP ==================== */

        double sum = 0.0;

        /* 后向递推，遍历每个起始状态的两条出边 */
        for (int i = 0; i < 8; i++)
        {
            ForwardTransition edge0 = forward_table[i][0];
            ForwardTransition edge1 = forward_table[i][1];

            B_curr[i] = B_next[edge0.next_state] * Gamma[edge0.output]
                      + B_next[edge1.next_state] * Gamma[edge1.output];

            sum += B_curr[i];
        }

        /* 对当前时刻的 8 个状态统一归一化 */
        if (sum <= 0.0 || !isfinite(sum))
        {
            fprintf(stderr, "BCJR_backward: invalid sum.\n");
            return;
        }   // 虽然归一化能够缓解下溢，但仍然需要检查 sum 是否有效，避免除以 0 或者非有限数。

        for (int i = 0; i < 8; i++)
        {
            B_curr[i] /= sum;
        }
    }
    else
    {
        /* ==================== Log-MAP / Max-Log-MAP（整体逻辑同forward） ==================== */

        double max_val = -INFINITY; // 记录当前时刻最大对数度量，为归一化准备

        /* 对数域后向递推，遍历每个起始状态的两条出边 */
        for (int i = 0; i < 8; i++)
        {
            ForwardTransition edge0 = forward_table[i][0];
            ForwardTransition edge1 = forward_table[i][1];

            double path0 = B_next[edge0.next_state] + Gamma[edge0.output];
            double path1 = B_next[edge1.next_state] + Gamma[edge1.output];

            B_curr[i] = BCJR_max_star(path0, path1, map_mode);

            if (B_curr[i] > max_val)
                max_val = B_curr[i];
        }

        /* 对当前时刻的 8 个状态统一减去最大值完成归一化 */
        if (!isfinite(max_val))
        {
            fprintf(stderr, "BCJR_backward: invalid max_val.\n");
            return;
        }

        for (int i = 0; i < 8; i++)
        {
            if (B_curr[i] != -INFINITY)
                B_curr[i] -= max_val;
        }
    }
}

/* 根据分支起点的 A_curr、转移度量 Gamma 和终点的 B_next，计算并输出输入位为 0 和 1 的后验概率。 */
static void BCJR_posterior_prob_cal(const double Gamma[4],
                                    const double A_curr[8],
                                    const double B_next[8],
                                    double posterior_prob[2],
                                    MAPMode map_mode)
{
    if (map_mode == MAP_PROB)
    {
        /* ==================== 概率域 MAP ==================== */

        /* 初始化两条后验权重（归一化前的后验“概率”）*/
        double posterior_weight0 = 0.0, posterior_weight1 = 0.0;    

        /* 遍历所有起始状态，分别累加输入为 0 和 1 的路径权重 */
        for (int i = 0; i < 8; i++)
        {
            ForwardTransition edge0 = forward_table[i][0];
            ForwardTransition edge1 = forward_table[i][1];

            posterior_weight0 += A_curr[i] * Gamma[edge0.output] * B_next[edge0.next_state];
            posterior_weight1 += A_curr[i] * Gamma[edge1.output] * B_next[edge1.next_state];
        }

        /* 后验概率归一化 */
        double sum = posterior_weight0 + posterior_weight1;

        /* 同上，归一化缓解了下溢，但仍然需要检查 sum 是否有效，避免除以 0 或者非有限数。（说实话这我真想不到） */
        if (sum <= 0.0 || !isfinite(sum))
        {
            fprintf(stderr, "BCJR_posterior_prob_cal: invalid sum.\n");
            posterior_prob[0] = NAN;
            posterior_prob[1] = NAN;
            return;
        }
        /* 正常情况，由后验权重归一化计算后验概率 */
        posterior_prob[0] = posterior_weight0 / sum;
        posterior_prob[1] = posterior_weight1 / sum;
    }
    else
    {
        /* ==================== Log-MAP / Max-Log-MAP ==================== */

        /* 初始化两条对数后验权重（概率域为0，log 域为 -INFINITY） */
        double posterior_weight0 = -INFINITY, posterior_weight1 = -INFINITY;

        /* 遍历所有起始状态，分别按 max* 合并输入为 0 和 1 的路径对数权重 */
        for (int i = 0; i < 8; i++)
        {
            ForwardTransition edge0 = forward_table[i][0];
            ForwardTransition edge1 = forward_table[i][1];

            double path0 = A_curr[i] + Gamma[edge0.output] + B_next[edge0.next_state];
            double path1 = A_curr[i] + Gamma[edge1.output] + B_next[edge1.next_state];

            posterior_weight0 = BCJR_max_star(posterior_weight0, path0, map_mode);
            posterior_weight1 = BCJR_max_star(posterior_weight1, path1, map_mode);
        }

        /* 平移减去较大值后再取指数，稳定转换为归一化的普通后验概率 */
        double max_weight = (posterior_weight0 > posterior_weight1)
                          ? posterior_weight0 : posterior_weight1;

        if (isnan(posterior_weight0) || isnan(posterior_weight1) || !isfinite(max_weight))
        {
            fprintf(stderr, "BCJR_posterior_prob_cal: invalid weight.\n");
            posterior_prob[0] = NAN;
            posterior_prob[1] = NAN;
            return;
        }

        /* 先在对数域中取大补偿后再转移到概率域归一化 */
        double weight0 = (posterior_weight0 == -INFINITY) ? 0.0 : exp(posterior_weight0 - max_weight);
        double weight1 = (posterior_weight1 == -INFINITY) ? 0.0 : exp(posterior_weight1 - max_weight);
        double sum = weight0 + weight1;
        
        /* 得到概率域归一化后验概率 */
        posterior_prob[0] = weight0 / sum;
        posterior_prob[1] = weight1 / sum;
    }
}

/*
 * 仅在此处区分模式，两种模式共用 Gamma 计算、前后向递推及后验概率计算。
 * 独立译码用长度为 2 的局部数组暂存当前位的后验概率，Turbo 分量译码输出 Pp 供外部提取外信息。
 * 尾比特阶段统一使用等权重，不访问 Pa 和 Pp。
 */
/* 总体 BCJR 译码函数 */
void BCJR_decoder(const double rx_symbol[][2],
                  int codeword_length,
                  int de_message[],
                  int info_length,
                  double N0,
                  const double Pa[][2],
                  double Pp[][2],
                  BCJRMode mode,
                  MAPMode map_mode)
{
    /* ==================== 参数及变量定义 ==================== */

    int T = codeword_length / 2;    // enum无法通过extern传递，故在此重新定义
    const double default_Pa[2] = {0.5, 0.5};  // 默认等概先验

    /* ==================== 前后向概率初始化 ==================== */

    if (map_mode == MAP_PROB)
    {
        /* ==================== 概率域 MAP ==================== */

        for (int i = 0; i < 8; i++)
        {
            A[0][i] = (i == 0) ? 1.0 : 0.0;  // 零状态起始
            B[T][i] = (i == 0) ? 1.0 : 0.0;  // 零状态终止
        }
    }
    else
    {
        /* ==================== Log-MAP / Max-Log-MAP ==================== */

        for (int i = 0; i < 8; i++)
        {
            A[0][i] = (i == 0) ? 0.0 : -INFINITY;  // 零状态起始
            B[T][i] = (i == 0) ? 0.0 : -INFINITY;  // 零状态终止
        }
    }

    /* ==================== 单步转移度量计算 ==================== */

    for (int t = 0; t < T; t++)
    {
        const double *current_Pa = default_Pa;

        // Turbo 迭代译码时读取外部提供的先验概率，尾比特仍使用等权先验
        if (mode == BCJR_TURBO && t < info_length)
        {
            current_Pa = Pa[t];
        }

        BCJR_Gamma_cal(&rx_symbol[2 * t], N0, current_Pa, Gamma[t], map_mode);
    }

    /* ==================== 前向递推 ==================== */

    for (int t = 0; t < T; t++)
    {
        BCJR_forward(Gamma[t], A[t], A[t + 1], map_mode);
    }

    /* ==================== 后向递推 ==================== */

    for (int t = T - 1; t >= 0; t--)
    {
        BCJR_backward(Gamma[t], B[t + 1], B[t], map_mode);
    }

    /* ==================== 后验概率计算及判决 ==================== */

    for (int t = 0; t < info_length; t++)
    {
        if (mode == BCJR_ONLY)
        {
            // 独立 BCJR 译码，直接输出硬判决结果
            double posterior_prob[2];

            BCJR_posterior_prob_cal(Gamma[t], A[t], B[t + 1], posterior_prob, map_mode);

            /* 最大后验概率判决，直接比较，没有必要上LLR */
            if (!isfinite(posterior_prob[0]) || !isfinite(posterior_prob[1]))
                de_message[t] = -1;
            else
            {
                /* 有一个小细节，这里取等了，如果两个后验概率相等，理论上可以随便取，这里就取了0 */
                de_message[t] = (posterior_prob[0] >= posterior_prob[1]) ? 0 : 1;
            }
        }
        else
        {
            // Turbo 分量译码，输出后验概率供后续提取外信息
            BCJR_posterior_prob_cal(Gamma[t], A[t], B[t + 1], Pp[t], map_mode);
        }
    }
}

/* ================================== Turbo 译码 ================================== */

/*
 * 根据接收到的 Turbo 码字符号序列，重构两路分量 RSC 译码器的接收符号序列。
 * 编码过程细节体会：被打孔的校验位没有信道观测，将其接收符号填为 (0.0, 0.0) 后，
 * 到 BPSK 符号 (+1, 0) 与 (-1, 0) 的距离严格相等，代入 BCJR_Gamma_cal() 后天然满足
 * Pch_p[0] == Pch_p[1]（等价于各 0.5），无需额外修改 BCJR_Gamma_cal() 即可完成打孔恢复。
 */
static void Turbo_reconstruct(const double rx_symbol[][2],
                              int info_length,
                              const int interleave_map[],
                              double rx_symbol1[][2],
                              double rx_symbol2[][2],
                              TurboMode mode)
{
    /* =============== 系统位及校验位拆分（含打孔恢复） =============== */

    for (int i = 0; i < info_length; i++)
    {
        if (mode == TURBO_UNPUNCTURED)
        {
            // 未打孔码字排列：[u_i, p1_i, p2_i]
            rx_symbol1[2 * i][0]     = rx_symbol[3 * i][0];
            rx_symbol1[2 * i][1]     = rx_symbol[3 * i][1];

            rx_symbol1[2 * i + 1][0] = rx_symbol[3 * i + 1][0];
            rx_symbol1[2 * i + 1][1] = rx_symbol[3 * i + 1][1];

            rx_symbol2[2 * i + 1][0] = rx_symbol[3 * i + 2][0];
            rx_symbol2[2 * i + 1][1] = rx_symbol[3 * i + 2][1];
        }
        else
        {
            // 交替打孔码字排列：系统位始终保留，偶数下标保留第二路校验位，奇数下标保留第一路校验位
            rx_symbol1[2 * i][0] = rx_symbol[2 * i][0];
            rx_symbol1[2 * i][1] = rx_symbol[2 * i][1];

            if (i % 2 == 0)
            {
                // 第一路校验位被打孔，补 (0.0, 0.0) 等效于 Pch_p = {0.5, 0.5}
                rx_symbol1[2 * i + 1][0] = 0.0;
                rx_symbol1[2 * i + 1][1] = 0.0;

                rx_symbol2[2 * i + 1][0] = rx_symbol[2 * i + 1][0];
                rx_symbol2[2 * i + 1][1] = rx_symbol[2 * i + 1][1];
            }
            else
            {
                rx_symbol1[2 * i + 1][0] = rx_symbol[2 * i + 1][0];
                rx_symbol1[2 * i + 1][1] = rx_symbol[2 * i + 1][1];

                // 第二路校验位被打孔，补 (0.0, 0.0) 等效于 Pch_p = {0.5, 0.5}
                rx_symbol2[2 * i + 1][0] = 0.0;
                rx_symbol2[2 * i + 1][1] = 0.0;
            }
        }
    }

    /* =============== 第二路系统位交织 =============== */

    // 第二路分量编码器对交织后的信息序列编码，因此将其系统位按 interleave_map 交织重构
    for (int i = 0; i < info_length; i++)
    {
        int original_index = interleave_map[i];
        rx_symbol2[2 * i][0] = rx_symbol1[2 * original_index][0];
        rx_symbol2[2 * i][1] = rx_symbol1[2 * original_index][1];
    }

    /* =============== 终止序列拆分追加 =============== */

    int rsc_tail_start = 2 * info_length;
    int turbo_tail_start = (mode == TURBO_UNPUNCTURED) ? 3 * info_length : 2 * info_length;

    // 两路终止序列各 6 个符号，均未打孔，按第一路、第二路的顺序依次追加
    for (int i = 0; i < 6; i++)
    {
        rx_symbol1[rsc_tail_start + i][0] = rx_symbol[turbo_tail_start + i][0];
        rx_symbol1[rsc_tail_start + i][1] = rx_symbol[turbo_tail_start + i][1];

        rx_symbol2[rsc_tail_start + i][0] = rx_symbol[turbo_tail_start + 6 + i][0];
        rx_symbol2[rsc_tail_start + i][1] = rx_symbol[turbo_tail_start + 6 + i][1];
    }
}

/*
 * 根据当前分量 BCJR 的后验概率 Pp、先验概率 Pa 和系统位接收符号，提取归一化的外信息 Pe。
 * 公式：Pe(u_t = b) ∝ Pp(u_t = b) / (Pa(u_t = b) * Pch(u_t = b))。
 *
 * 数值夹紧保护说明（这个我真的想不到，Neon大人发力了，但是分析之后还是觉得是必要的，make sense）：
 * 经过多轮迭代后，译码器对某些信息位高度确信，浮点计算可能将 Pp 或 Pa 截断为精确的 0.0 和 1.0。
 * 此时直接求外信息会在概率域出现 0.0 / 0.0 = NaN，在对数域出现 (-INFINITY) - (-INFINITY) = NaN，
 * 且下一轮若把精确的 0.0 当作先验传入 BCJR，会导致对应分支永远锁死。
 * 因此在计算前后将概率夹紧在 [prob_floor, 1 - prob_floor] 内，几乎不影响正常数值精度，同时彻底避免 NaN 与锁死。
 */
static void Turbo_extrinsic_cal(const double rx_component[][2],
                                int info_length,
                                double N0,
                                const double Pa[][2],
                                const double Pp[][2],
                                double Pe[][2],
                                MAPMode map_mode)
{
    const double prob_floor = 1e-12;  // 概率下限保护阈值，避免 0/0 与 (-INFINITY)-(-INFINITY)

    for (int t = 0; t < info_length; t++)
    {
        if (!isfinite(Pa[t][0]) || !isfinite(Pa[t][1]) ||
            !isfinite(Pp[t][0]) || !isfinite(Pp[t][1]))
        {
            fprintf(stderr, "Turbo_extrinsic_cal: invalid Pa or Pp.\n");
            Pe[t][0] = NAN;
            Pe[t][1] = NAN;
            continue;
        }

        /* 夹紧保护：防止 Pa 或 Pp 落到精确的 0.0 / 1.0 */
        double pa0 = (Pa[t][0] < prob_floor) ? prob_floor : ((Pa[t][0] > 1.0 - prob_floor) ? (1.0 - prob_floor) : Pa[t][0]);
        double pa1 = (Pa[t][1] < prob_floor) ? prob_floor : ((Pa[t][1] > 1.0 - prob_floor) ? (1.0 - prob_floor) : Pa[t][1]);
        double pp0 = (Pp[t][0] < prob_floor) ? prob_floor : ((Pp[t][0] > 1.0 - prob_floor) ? (1.0 - prob_floor) : Pp[t][0]);
        double pp1 = (Pp[t][1] < prob_floor) ? prob_floor : ((Pp[t][1] > 1.0 - prob_floor) ? (1.0 - prob_floor) : Pp[t][1]);

        /* 当前分量译码器第 t 拍的系统位接收符号 */
        double x_u = rx_component[2 * t][0];
        double y_u = rx_component[2 * t][1];

        /* 归一化前的外信息权重 */
        double weight0, weight1;

        if (map_mode == MAP_PROB)
        {
            /* ==================== 概率域 MAP ==================== */

            double Pch_u[2];
            Pch_u[0] = exp(-((x_u - 1) * (x_u - 1) + y_u * y_u) / N0);
            Pch_u[1] = exp(-((x_u + 1) * (x_u + 1) + y_u * y_u) / N0);

            double pa_pch0 = pa0 * Pch_u[0];
            double pa_pch1 = pa1 * Pch_u[1];

            if (pa_pch0 <= 0.0 || pa_pch1 <= 0.0 || !isfinite(pa_pch0) || !isfinite(pa_pch1))
            {
                fprintf(stderr, "Turbo_extrinsic_cal: invalid Pa * Pch.\n");
                Pe[t][0] = NAN;
                Pe[t][1] = NAN;
                continue;
            }

            /* 概率域直接相除剔除先验与系统位信道似然 */
            weight0 = pp0 / pa_pch0;
            weight1 = pp1 / pa_pch1;
        }
        else
        {
            /* ==================== Log-MAP / Max-Log-MAP ==================== */

            double log_Pch_u[2];
            log_Pch_u[0] = -((x_u - 1) * (x_u - 1) + y_u * y_u) / N0;
            log_Pch_u[1] = -((x_u + 1) * (x_u + 1) + y_u * y_u) / N0;

            /* 对数域相减剔除先验与系统位信道似然：ln Pe = ln Pp - ln Pa - ln Pch_u */
            double log_w0 = log(pp0) - log(pa0) - log_Pch_u[0];
            double log_w1 = log(pp1) - log(pa1) - log_Pch_u[1];

            /* 平移减去较大值后再取指数，稳定还原为普通权重 */
            double max_w = (log_w0 > log_w1) ? log_w0 : log_w1;
            weight0 = exp(log_w0 - max_w);
            weight1 = exp(log_w1 - max_w);
        }

        /* 统一归一化并夹紧输出，供交织/解交织后作为下一路先验概率 */
        double sum = weight0 + weight1;
        if (sum <= 0.0 || !isfinite(sum))
        {
            fprintf(stderr, "Turbo_extrinsic_cal: invalid sum.\n");
            Pe[t][0] = NAN;
            Pe[t][1] = NAN;
            continue;
        }

        double pe0 = weight0 / sum;
        if (pe0 < prob_floor) pe0 = prob_floor;
        if (pe0 > 1.0 - prob_floor) pe0 = 1.0 - prob_floor;

        Pe[t][0] = pe0;
        Pe[t][1] = 1.0 - pe0;
    }
}

/* 总体 Turbo 迭代译码函数 */
void Turbo_decoder(const double rx_symbol[][2],
                   int info_length,
                   const int interleave_map[],
                   const int deinterleave_map[],
                   int de_message[],
                   double N0,
                   int iter_num,
                   TurboMode turbo_mode,
                   MAPMode map_mode)
{
    /* ==================== 参数及变量定义 ==================== */

    int rsc_length = 2 * (info_length + 3);  // 单路 RSC 含尾比特的码字长度

    /* ==================== 两路接收符号重构 ==================== */

    Turbo_reconstruct(rx_symbol, info_length, interleave_map,
                      rx_symbol1, rx_symbol2, turbo_mode);

    /* ==================== 先验概率初始化 ==================== */

    for (int i = 0; i < info_length; i++)
    {
        Pa[i][0] = 0.5;
        Pa[i][1] = 0.5;
    }

    /* ==================== Turbo 迭代译码 ==================== */

    for (int iter = 0; iter < iter_num; iter++)
    {
        /* 分量译码器 1：原始顺序 */
        BCJR_decoder(rx_symbol1, rsc_length, NULL, info_length, N0,
                     Pa, Pp, BCJR_TURBO, map_mode);

        Turbo_extrinsic_cal(rx_symbol1, info_length, N0, Pa, Pp, Pe, map_mode);

        // 将第一路外信息交织后，作为第二路分量译码器的先验概率
        for (int i = 0; i < info_length; i++)
        {
            int origin = interleave_map[i];
            Pa[i][0] = Pe[origin][0];
            Pa[i][1] = Pe[origin][1];
        }

        /* 分量译码器 2：交织后顺序 */
        BCJR_decoder(rx_symbol2, rsc_length, NULL, info_length, N0,
                     Pa, Pp, BCJR_TURBO, map_mode);

        // 非最后一轮时，提取第二路外信息并解交织送回第一路进入下一轮迭代
        if (iter < iter_num - 1)
        {
            Turbo_extrinsic_cal(rx_symbol2, info_length, N0, Pa, Pp, Pe, map_mode);

            for (int i = 0; i < info_length; i++)
            {
                int interleaved = deinterleave_map[i];
                Pa[i][0] = Pe[interleaved][0];
                Pa[i][1] = Pe[interleaved][1];
            }
        }
    }

    /* ==================== 解交织及最终判决 ==================== */

    // 对最后一轮分量译码器 2 输出的后验概率解交织并硬判决
    for (int i = 0; i < info_length; i++)
    {
        int interleaved = deinterleave_map[i];
        double p0 = Pp[interleaved][0];
        double p1 = Pp[interleaved][1];

        if (!isfinite(p0) || !isfinite(p1))
            de_message[i] = -1;
        else
            de_message[i] = (p0 >= p1) ? 0 : 1;
    }
}
