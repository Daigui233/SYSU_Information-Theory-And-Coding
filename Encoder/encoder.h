#ifndef COURSEWORK_ENCODER_H
#define COURSEWORK_ENCODER_H

/* Read info_length bits and write 2 * (info_length + 3) bits. */
void RSC_encoder(const int message[], int info_length, int codeword[]);

#endif
