#ifndef COURSEWORK_MODULATION_H
#define COURSEWORK_MODULATION_H

void modulation(const int codeword[], int codeword_length, double tx_symbol[][2]);
void demodulation(const double rx_symbol[][2], int codeword_length, int re_codeword[]);

#endif
