#include "encoder.h"

// (1, 15/13) RSC卷积码编码器。约束长度 K = 4，生成多项式 G1 = 15 (1101)，G2 = 13 (1011)

static const Transition state_table[2][8] = {
    {   /* input = 0 */
        /* next_state, parity */
        {0, 0},  /* 000 */
        {4, 0},  /* 001 */
        {5, 1},  /* 010 */
        {1, 1},  /* 011 */
        {2, 1},  /* 100 */
        {6, 1},  /* 101 */
        {7, 0},  /* 110 */
        {3, 0}   /* 111 */
    },
    {   /* input = 1 */
        /* next_state, parity */
        {4, 1},  /* 000 */
        {0, 1},  /* 001 */
        {1, 0},  /* 010 */
        {5, 0},  /* 011 */
        {6, 0},  /* 100 */
        {2, 0},  /* 101 */
        {3, 1},  /* 110 */
        {7, 1}   /* 111 */
    }
};  // 状态转移表，输入当前输入(0/1)和当前状态(0-7)

Transition RSC_transition(int input, int state)
{
    return state_table[input][state];
}   // 状态转移函数，返回给定输入和当前状态的下一个状态和校验位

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
            Transition input_0 = RSC_transition(0, state); // 计算输入为 0 时的下一个状态
            input = (input_0.next_state == target) ? 0 : 1; // 如果输入为 0 可以到达目标状态，则选择输入为 0，否则选择输入为 1
        }      // 尾比特处理   

        // 根据当前输入和状态查表
        Transition next_info = RSC_transition(input, state);

        // 写入系统位和校验位
        codeword[2 * i] = input;
        codeword[2 * i + 1] = next_info.parity;
        // 更新寄存器状态
        state = next_info.next_state;
    }
}

