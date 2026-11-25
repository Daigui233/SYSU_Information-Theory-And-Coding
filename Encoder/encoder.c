#include "encoder.h"

/* Rows are encoder states. Both dimensions depend on the RSC design. */
static int state_table[...][...];

void statetable(void)
{
}

int encoder_state_count(void)
{
    return (int)(sizeof state_table / sizeof state_table[0]);
}

const int *encoder_state_row(int state)
{
    return state_table[state];
}

void encoder(const int message[], int info_length, int codeword[])
{
    /* TODO: Start each frame in the zero state and encode the information bits.
       Use the resulting state to select the tail inputs and emit their outputs. */
}
