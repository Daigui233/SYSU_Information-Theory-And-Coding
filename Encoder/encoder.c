#include "encoder.h"
#include "../Tables/tables.h"

/* ========================== RSC 编码 ========================== */

// (1, 15/13) RSC卷积码编码器。约束长度 K = 4，生成多项式 G1 = 15 (1101)，G2 = 13 (1011)

void RSC_encoder(const int message[], int info_length, int codeword[])
{
    int state = 0;  // 初始状态为 000

    for (int i = 0; i < info_length + 3; i++)
    {
        int input;

        if (i < info_length)    
        {
            input = message[i];
        }   // 正常信息位编码
        
        else 
        {
            int target = state / 2; // 目标状态为当前状态右移一位，确保寄存器最终清零

            // 假设输入为 0，检查能否到达目标状态
            ForwardTransition input_0 = forward_table[state][0]; // 查询输入为 0 时的下一个状态
            input = (input_0.next_state == target) ? 0 : 1; // 如果输入为 0 可以到达目标状态，则选择输入为 0，否则选择输入为 1
        }      // 尾比特处理   

        // 根据当前输入和状态查表
        ForwardTransition next_info = forward_table[state][input];

        // 按系统位、校验位的顺序写入码字
        codeword[2 * i] = next_info.output >> 1;
        codeword[2 * i + 1] = next_info.output & 1;
        // 更新寄存器状态
        state = next_info.next_state;
    }
}

/* ======================== Turbo 编码 ======================== */

void Turbo_encoder(const int message[], int info_length,
                   const int interleave_map[], int codeword[],
                   TurboMode mode)
{
    /* =============== 信息序列交织 =============== */

    for (int i = 0; i < info_length; i++)
    {
        interleaved_message[i] = message[interleave_map[i]];
    }

    /* =============== 两路 RSC 编码 =============== */

    RSC_encoder(message, info_length, codeword1);
    RSC_encoder(interleaved_message, info_length, codeword2);

    /* =============== 打孔及码字组合 =============== */

    for (int i = 0; i < info_length; i++)
    {
        int parity_index = 2 * i + 1;  // 两路 RSC 编码输出中校验位的索引

        if (mode == TURBO_UNPUNCTURED)
        {
            codeword[3 * i]     = message[i];
            codeword[3 * i + 1] = codeword1[parity_index];
            codeword[3 * i + 2] = codeword2[parity_index];
        }
        else
        {
            codeword[2 * i] = message[i];

            // 偶数下标保留第二路校验位，奇数下标保留第一路校验位
            codeword[2 * i + 1] = (i % 2 == 0) ? codeword2[parity_index] : codeword1[parity_index];
        }
    }

    /* =============== 终止序列追加 =============== */

    int rsc_tail_start = 2 * info_length;  // RSC 码字中终止序列的起始索引
    int turbo_tail_start = (mode == TURBO_UNPUNCTURED) ? 3 * info_length : 2 * info_length;

    // 两路终止序列各 6 位，按第一路、第二路的顺序追加，不参与打孔
    for (int i = 0; i < 6; i++)
    {
        codeword[turbo_tail_start + i]     = codeword1[rsc_tail_start + i];
        codeword[turbo_tail_start + 6 + i] = codeword2[rsc_tail_start + i];
    }
}

