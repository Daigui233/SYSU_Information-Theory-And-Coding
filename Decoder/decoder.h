#ifndef COURSEWORK_DECODER_H
#define COURSEWORK_DECODER_H

/* Consume the full hard-decision codeword and write only the information bits. */
void decoder(const int re_codeword[], int codeword_length, int de_message[], int info_length);

#endif
