#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#include "Encoder/encoder.h"
#include "Decoder/decoder.h"
#include "Channel/modulation.h"
#include "Channel/awgn.h"

int main(void)
{
	/* ==================== 参数及变量定义 ==================== */

	enum { K = 5, N = 2 * (K + 3) };
	const double R = (double)K / N;
	static int message[K], de_message[K];
	static int codeword[N], re_codeword[N];
	static double tx_symbol[N][2], rx_symbol[N][2];
	ViterbiMode mode;
	char choice[3];
	int i;
	float SNR, start, finish;
	long int seq_num;
	long long seq, bit_error;
	double BER, progress;

	/* ==================== 编译码方式选择 ==================== */

	printf("0. RSC + Hard-decision Viterbi\n");
	printf("1. RSC + Soft-decision Viterbi\n");
	printf("Select mode (0/1): ");
	if (scanf("%2s", choice) != 1 || choice[1] != '\0' ||
		(choice[0] != '0' && choice[0] != '1'))
	{
		fprintf(stderr, "Invalid mode. Please enter 0 or 1.\n");
		return EXIT_FAILURE;
	}
	mode = (choice[0] == '0') ? VITERBI_HARD : VITERBI_SOFT;

	/* ==================== 仿真参数初始化 ==================== */

	srand((unsigned int)time(NULL));

	printf("\nEnter start SNR: ");
	if (scanf("%f", &start) != 1 || !isfinite(start))
		return EXIT_FAILURE;
	printf("\nEnter finish SNR: ");
	if (scanf("%f", &finish) != 1 || !isfinite(finish) || finish < start)
		return EXIT_FAILURE;
	printf("\nEnter the number of frames: ");
	if (scanf("%ld", &seq_num) != 1 || seq_num <= 0)
		return EXIT_FAILURE;

	for (SNR = start; SNR <= finish; SNR++)
	{
		const double N0 = (1.0 / R) / pow(10.0, SNR / 10.0);
		const double sgm = sqrt(N0 / 2.0);
		if (!isfinite(sgm) || SNR + 1.0f == SNR)
		{
			fprintf(stderr, "SNR out of range.\n");
			return EXIT_FAILURE;
		}

		bit_error = 0;

		for (seq = 1; seq <= seq_num; seq++)
		{
			/* ==================== 随机信息序列生成 ==================== */

			for (i = 0; i < K; i++)
			{
				message[i] = rand() % 2;
			}

			/* ==================== RSC 编码 ==================== */

			RSC_encoder(message, K, codeword);

			/* ==================== BPSK 调制 ==================== */

			modulation(codeword, N, tx_symbol);

			/* ==================== AWGN 信道 ==================== */

			channel(tx_symbol, N, sgm, rx_symbol);

			/* ==================== 解调及 Viterbi 译码 ==================== */

			if (mode == VITERBI_HARD)
			{
				demodulation(rx_symbol, N, re_codeword);
				Viterbi_decoder(re_codeword, NULL, N, de_message, K, mode);
			}
			else
			{
				Viterbi_decoder(NULL, rx_symbol, N, de_message, K, mode);
			}

			/* ==================== BER 统计及结果输出 ==================== */

			for (i = 0; i < K; i++)
			{
				if (message[i] != de_message[i])
					bit_error++;
			}

			progress = (double)seq * 100 / seq_num;
			BER = (double)bit_error / ((double)K * seq);
			printf("Progress=%.1f%%, SNR=%.1f, Bit Errors=%lld, BER=%E%c",
				   progress, SNR, bit_error, BER, seq == seq_num ? '\n' : '\r');
		}
	}

	return EXIT_SUCCESS;
}
