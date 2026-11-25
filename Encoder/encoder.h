#ifndef COURSEWORK_ENCODER_H
#define COURSEWORK_ENCODER_H

#define RSC_CODEWORD_LENGTH(info_length) ... /* N: transmitted bits including termination, for K = info_length. */

void statetable(void);
int encoder_state_count(void);
/* Read-only after statetable(); state is in [0, encoder_state_count()). */
const int *encoder_state_row(int state);

/* Read info_length bits and write RSC_CODEWORD_LENGTH(info_length) bits. */
void encoder(const int message[], int info_length, int codeword[]);

#endif
