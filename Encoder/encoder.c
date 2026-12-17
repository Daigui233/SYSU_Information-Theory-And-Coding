#include "encoder.h"

// (1, 15/13) RSC卷积码编码器。约束长度 K = 4，生成多项式 G1 = 15 (1101)，G2 = 13 (1011)

/* forward_table[当前状态][输入位]，每个表项为 {next_state, output}。 */
static const ForwardTransition forward_table[8][2] = {
    /* 输入 0  输入 1    当前状态 */
    {{0, 0}, {4, 3}},  /* 000 */
    {{4, 0}, {0, 3}},  /* 001 */
    {{5, 1}, {1, 2}},  /* 010 */
    {{1, 1}, {5, 2}},  /* 011 */
    {{2, 1}, {6, 2}},  /* 100 */
    {{6, 1}, {2, 2}},  /* 101 */
    {{7, 0}, {3, 3}},  /* 110 */
    {{3, 0}, {7, 3}}   /* 111 */
};

ForwardTransition RSC_transition(int input, int state)
{
    return forward_table[state][input];
}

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
            ForwardTransition input_0 = RSC_transition(0, state); // 计算输入为 0 时的下一个状态
            input = (input_0.next_state == target) ? 0 : 1; // 如果输入为 0 可以到达目标状态，则选择输入为 0，否则选择输入为 1
        }      // 尾比特处理   

        // 根据当前输入和状态查表
        ForwardTransition next_info = RSC_transition(input, state);

        // 按系统位、校验位的顺序写入码字
        codeword[2 * i] = next_info.output >> 1;
        codeword[2 * i + 1] = next_info.output & 1;
        // 更新寄存器状态
        state = next_info.next_state;
    }
}

