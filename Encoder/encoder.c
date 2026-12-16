#include "encoder.h"

/* (1, 15/13) in octal. Row S = 4*s0 + 2*s1 + s2. */
static const int state_table[8][4] = {
    /* next_0, parity_0, next_1, parity_1 */
    {0, 0, 4, 1},  /* 000 */
    {4, 0, 0, 1},  /* 001 */
    {5, 1, 1, 0},  /* 010 */
    {1, 1, 5, 0},  /* 011 */
    {2, 1, 6, 0},  /* 100 */
    {6, 1, 2, 0},  /* 101 */
    {7, 0, 3, 1},  /* 110 */
    {3, 0, 7, 1}   /* 111 */
};

const int *encoder_state_row(int state)
{
    return state_table[state];
}

void encoder(const int message[], int info_length, int codeword[])
{
    /* TODO: Start each frame in the zero state and encode the information bits.
       Use the resulting state to select the tail inputs and emit their outputs. */
}
