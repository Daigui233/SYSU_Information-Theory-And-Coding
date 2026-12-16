#define  _CRT_SECURE_NO_WARNINGS
#include<stdio.h>
#include<stdlib.h>
#include<time.h>
#include<math.h>

#include "Encoder/encoder.h"
#include "Decoder/decoder.h"
#include "Channel/modulation.h"
#include "Channel/awgn.h"

int main(void)
{
	// Each information bit and each of the three tail inputs produces two bits.
	enum { K = 5, N = 2 * (K + 3) };
	static int message[K], de_message[K];
	static int codeword[N], re_codeword[N];
	static double tx_symbol[N][2], rx_symbol[N][2];
	const double code_rate = (double)K / N;
	int i;
	float SNR, start, finish;
	long int bit_error, seq, seq_num;
	double BER;
	double progress = 0.0;

	//random seed
	srand((int)time(0));

	//input the SNR and frame number
	printf("\nEnter start SNR: ");
	if (scanf("%f", &start) != 1)
		return EXIT_FAILURE;
	printf("\nEnter finish SNR: ");
	if (scanf("%f", &finish) != 1)
		return EXIT_FAILURE;
	printf("\nPlease input the number of message: ");
	if (scanf("%ld", &seq_num) != 1 || seq_num <= 0)
		return EXIT_FAILURE;

	for (SNR = start; SNR <= finish; SNR++)
	{
		//channel noise
		const double N0 = (1.0 / code_rate) / pow(10.0, (float)(SNR) / 10.0);
		const double sgm = sqrt(N0 / 2);
		
		bit_error = 0;

		for (seq = 1; seq<=seq_num; seq++)
		{
			// Generate only the information bits. The encoder owns termination.
			for (i = 0; i<K; i++)
			{
				message[i] = rand() % 2;
			}

			//convolutional encoder
			encoder(message, K, codeword);

			//BPSK modulation
			modulation(codeword, N, tx_symbol);

			//AWGN channel
			channel(tx_symbol, N, sgm, rx_symbol);

			// Hard-decision input for the decoder.
			demodulation(rx_symbol, N, re_codeword);

			//convolutional decoder
			decoder(re_codeword, N, de_message, K);

			//calculate the number of bit error
			for (i = 0; i<K; i++)
			{
				if (message[i] != de_message[i])
					bit_error++;
			}

			progress = (double)seq * 100 / seq_num;

			//calculate the BER
			BER = (double)bit_error / ((double)K * seq);

			//print the intermediate result
			printf("Progress=%2.1f, SNR=%2.1f, Bit Errors=%ld, BER=%E\r", progress, SNR, bit_error, BER);
		}

		//calculate the BER
		BER = (double)bit_error / ((double)K * seq_num);

		//print the final result
		printf("Progress=%2.1f, SNR=%2.1f, Bit Errors=%ld, BER=%E\n", progress, SNR, bit_error, BER);
	}
	system("pause");
	return EXIT_SUCCESS;
}
