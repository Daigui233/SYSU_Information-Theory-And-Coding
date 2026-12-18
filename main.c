#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#include "Encoder/encoder.h"
#include "Decoder/decoder.h"
#include "Channel/modulation.h"
#include "Channel/awgn.h"

/* ==================== 仿真参数设置 ==================== */

/*
 * 编译码方式选择（合法取值：0、1；2 暂未接入）
 * 0 : RSC + Hard-decision Viterbi
 * 1 : RSC + Soft-decision Viterbi
 * 2 : RSC + BCJR（待接入）
 */
#define MODE        0

#define K           1000     // 信息序列长度（bit），合法范围：1 ~ MAX_INFO_LENGTH（即 1 ~ 10000）
#define SNR_START   -2.0     // 起始信噪比（单位：dB，有限实数，需满足 SNR_START <= SNR_END）
#define SNR_END      6.0     // 终止信噪比（单位：dB，有限实数，需满足 SNR_END >= SNR_START）
#define SNR_STEP     1.0     // 信噪比步长（单位：dB，合法范围：> 0 的有限实数）
#define FRAME_NUM   10000    // 每个信噪比下的仿真帧数（单位：帧，合法范围：正整数，> 0）

int main(void)
{
	/* ==================== 仿真参数合法性检查 ==================== */

#if K < 1 || K > MAX_INFO_LENGTH
#error "K must be in the range [1, MAX_INFO_LENGTH]."
#endif
	if (MODE == 2)
	{
		fprintf(stderr, "MODE = 2 (RSC + BCJR) is not integrated yet.\n");
		return EXIT_FAILURE;
	}
	if (MODE != 0 && MODE != 1)
	{
		fprintf(stderr, "Invalid MODE: %d. Valid modes are 0, 1, 2.\n", MODE);
		return EXIT_FAILURE;
	}
	if (!isfinite(SNR_START) || !isfinite(SNR_END) || !isfinite(SNR_STEP) ||
		SNR_STEP <= 0.0 || SNR_END < SNR_START)
	{
		fprintf(stderr, "Invalid SNR parameters.\n");
		return EXIT_FAILURE;
	}
	if (FRAME_NUM <= 0)
	{
		fprintf(stderr, "Invalid FRAME_NUM: must be greater than 0.\n");
		return EXIT_FAILURE;
	}

	/* ==================== 参数及变量定义 ==================== */

	enum { N = 2 * (K + 3) };
	const double R = (double)K / N;
	static int message[K], de_message[K];
	static int codeword[N], re_codeword[N];
	static double tx_symbol[N][2], rx_symbol[N][2];
	int i;
	long long step, seq, bit_error;
	double SNR, BER, progress;

	/* ==================== 仿真参数初始化 ==================== */

	srand((unsigned int)time(NULL));

	/* ==================== SNR 循环 ==================== */

	for (step = 0; ; step++)
	{
		SNR = SNR_START + step * SNR_STEP;
		if (SNR > SNR_END + SNR_STEP * 1e-9)
			break;
		if (fabs(SNR) < SNR_STEP * 1e-9)
			SNR = 0.0;

		const double N0 = (1.0 / R) / pow(10.0, SNR / 10.0);
		if (!isfinite(N0) || N0 <= 0.0)
		{
			fprintf(stderr, "Invalid noise parameter N0.\n");
			return EXIT_FAILURE;
		}
		const double sgm = sqrt(N0 / 2.0);
		if (!isfinite(sgm) || SNR + SNR_STEP == SNR)
		{
			fprintf(stderr, "SNR out of range.\n");
			return EXIT_FAILURE;
		}

		bit_error = 0;

		/* ==================== 帧循环 ==================== */

		for (seq = 1; seq <= FRAME_NUM; seq++)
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

			/* ==================== 解调及译码 ==================== */

			switch (MODE)
			{
			case 0:
				demodulation(rx_symbol, N, re_codeword);
				Viterbi_decoder(re_codeword, NULL, N, de_message, K, VITERBI_HARD);
				break;
			case 1:
				Viterbi_decoder(NULL, rx_symbol, N, de_message, K, VITERBI_SOFT);
				break;
			default:
				break;
			}

			/* ==================== BER 统计及结果输出 ==================== */

			for (i = 0; i < K; i++)
			{
				if (message[i] != de_message[i])
					bit_error++;
			}

			progress = (double)seq * 100.0 / FRAME_NUM;
			BER = (double)bit_error / ((double)K * seq);
			printf("Progress=%.1f%%, SNR=%.2f, Bit Errors=%lld, BER=%E%c",
				   progress, SNR, bit_error, BER, seq == FRAME_NUM ? '\n' : '\r');
		}
	}

	return EXIT_SUCCESS;
}
