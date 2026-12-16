#ifndef COURSEWORK_ENCODER_H
#define COURSEWORK_ENCODER_H

/* State 0..7. Columns: next_0, parity_0, next_1, parity_1. */
const int *encoder_state_row(int state);

/* Read info_length bits and write 2 * (info_length + 3) bits. */
void encoder(const int message[], int info_length, int codeword[]);

#endif
