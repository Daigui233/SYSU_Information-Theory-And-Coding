#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdint.h>
#include <time.h>
#include <math.h>

#include "Encoder/encoder.h"
#include "Decoder/decoder.h"
#include "Tables/tables.h"
#include "Channel/modulation.h"
#include "Channel/awgn.h"

/* ==================== 仿真参数设置 ==================== */

/*
 * 编译码方式选择
 * 0 : RSC + Hard-decision Viterbi
 * 1 : RSC + Soft-decision Viterbi
 * 2 : RSC + BCJR
 * 3 : Turbo 未打孔
 * 4 : Turbo 交替打孔
 */
#define MODE        0

/*
 * MAP 译码判决方式选择（仅 MODE = 2、3、4 生效）
 * 0 : 概率域 MAP（MAP_PROB）
 * 1 : 对数域 Log-MAP（MAP_LOG）
 * 2 : 对数域 Max-Log-MAP（MAP_MAX_LOG）
 */
#define MAP_MODE    0

/*
 * 信息序列长度 K
 * 独立 RSC 模式：K 为正整数，调试推荐 5，仿真推荐 100~10000。
 * Turbo 模式：K 仅允许使用 LTE 标准规定的 188 种交织长度。
 *     40 ~  512  步长 8
 *    528 ~ 1024  步长 16
 *   1056 ~ 2048  步长 32
 *   2112 ~ 6144  步长 64
 *   调试推荐 40，仿真推荐 1024。
 */
#define K           1000
#define SNR_START   -2.0    // 起始信噪比（dB），推荐-2.0
#define SNR_END      6.0    // 终止信噪比（dB），须不小于起始值，推荐6.0
#define SNR_STEP     1.0    // 信噪比步长（dB），须大于0，推荐0.5或1.0
#define FRAME_NUM   10000   // 每个SNR下的仿真帧数，正整数，推荐1000~10000
#define ITER_NUM    6       // Turbo 迭代轮次（仅 MODE = 3、4 生效），正整数，参考 MATLAB LTE 默认 6 轮

#if K <= 0
#error "K must be a positive integer."
#endif
#if MODE == 3 && K > (INT_MAX - 12) / 3
#error "K is too large and causes int overflow in N = 3 * K + 12."
#elif MODE == 4 && K > (INT_MAX - 12) / 2
#error "K is too large and causes int overflow in N = 2 * K + 12."
#elif K > (INT_MAX / 2) - 3
#error "K is too large and causes int overflow in N = 2 * (K + 3)."
#endif
#if FRAME_NUM <= 0 || FRAME_NUM > LLONG_MAX - 1
#error "FRAME_NUM must be a positive integer within valid range."
#endif
#if ITER_NUM <= 0
#error "ITER_NUM must be a positive integer."
#endif

/* ==================== 编码参数计算 ==================== */

enum {
	T = K + 3,       // 包含尾比特的 Trellis 长度
#if MODE == 3
	N = 3 * K + 12   // Turbo 未打孔
#elif MODE == 4
	N = 2 * K + 12   // Turbo 交替打孔
#else
	N = 2 * T        // 独立 RSC
#endif
};

/* ==================== Turbo 编码器数组定义 ==================== */

int interleaved_message[K];  // 交织后的信息序列
int codeword1[2 * T];        // 第一路 RSC 编码输出
int codeword2[2 * T];        // 第二路 RSC 编码输出

/* ==================== 译码器数组定义 ==================== */

/* Viterbi */
Survivor survivor_table[T + 1][8];

/* BCJR */
double Gamma[T][4];
double A[T + 1][8];
double B[T + 1][8];

/* Turbo */
double rx_symbol1[2 * T][2];
double rx_symbol2[2 * T][2];
double Pa[K][2];
double Pp[K][2];
double Pe[K][2];

/* ==================== 交织器数组定义 ==================== */

static int interleave_map[K];    // 交织索引表
static int deinterleave_map[K];  // 解交织索引表

int main(void)
{
	/* ==================== 仿真参数合法性检查 ==================== */

	int interleaver_index = -1;	// 初始化交织器表系数，不能选择0（0是表中有效值）

	if (MODE < 0 || MODE > 4)
	{
		fprintf(stderr, "Invalid MODE: %d. Valid modes are 0, 1, 2, 3, 4.\n", MODE);
		return EXIT_FAILURE;
	}
	if (MODE >= 2 && (MAP_MODE < 0 || MAP_MODE > 2))
	{
		fprintf(stderr, "Invalid MAP_MODE: %d. Valid modes are 0, 1, 2.\n", MAP_MODE);
		return EXIT_FAILURE;
	}

	/* 仅 Turbo 模式需要查找 LTE 交织器参数。 */
	if (MODE == 3 || MODE == 4)
	{
		for (int i = 0; i < 188; i++)
		{
			if (interleaver_table[i].info_length == K)
			{
				interleaver_index = i;
				break;
			}
		}
		/* 如果没有找到对应的交织器参数，则报错并退出。 */
		if (interleaver_index == -1)
		{
			fprintf(stderr, "Invalid Turbo length K = %d. Use one of the 188 LTE interleaver lengths.\n", K);
			return EXIT_FAILURE;
		}
	}

	if (!isfinite(SNR_START) || !isfinite(SNR_END) || !isfinite(SNR_STEP) ||
		SNR_STEP <= 0.0 || SNR_END < SNR_START)
	{
		fprintf(stderr, "Invalid SNR parameters.\n");
		return EXIT_FAILURE;
	}

	/* ==================== 参数及变量定义 ==================== */

	const double R = (double)K / N;
	static int message[K], de_message[K];
	static int codeword[N], re_codeword[N];
	static double tx_symbol[N][2], rx_symbol[N][2];
	int i;
	long long step, seq, bit_error;
	double SNR, BER, progress;

	/* ==================== 仿真参数初始化 ==================== */

	srand((unsigned int)time(NULL));

	/* ==================== 交织器初始化 ==================== */

	if (MODE == 3 || MODE == 4)
	{
		const int64_t f1 = interleaver_table[interleaver_index].f1;
		const int64_t f2 = interleaver_table[interleaver_index].f2;

		// 交织：interleaved[i] = original[interleave_map[i]]
		// 解交织：original[i] = interleaved[deinterleave_map[i]]
		for (i = 0; i < K; i++)
		{
			int j = (int)((f1 * i + f2 * i * i) % K);
			interleave_map[i] = j;
			deinterleave_map[j] = i;
		}
	}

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

			/* ==================== 信道编码 ==================== */

			switch (MODE)
			{
			case 3:
				Turbo_encoder(message, K, interleave_map, codeword, TURBO_UNPUNCTURED);
				break;
			case 4:
				Turbo_encoder(message, K, interleave_map, codeword, TURBO_PUNCTURED);
				break;
			default:
				RSC_encoder(message, K, codeword);
				break;
			}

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
			case 2:
				BCJR_decoder(rx_symbol, N, de_message, K, N0,
							 NULL, NULL, BCJR_ONLY, (MAPMode)MAP_MODE);
				break;
			case 3:
				Turbo_decoder(rx_symbol, K, interleave_map, deinterleave_map,
							  de_message, N0, ITER_NUM, TURBO_UNPUNCTURED, (MAPMode)MAP_MODE);
				break;
			case 4:
				Turbo_decoder(rx_symbol, K, interleave_map, deinterleave_map,
							  de_message, N0, ITER_NUM, TURBO_PUNCTURED, (MAPMode)MAP_MODE);
				break;
			default:
				break;
			}

			/* ==================== BER 统计及结果输出 ==================== */

			for (i = 0; i < K; i++)
			{
				if (de_message[i] != 0 && de_message[i] != 1)
				{
					fprintf(stderr, "\nInvalid decoded bit at SNR=%.2f dB, frame=%lld, de_message[%d]=%d.\n",
							SNR, seq, i, de_message[i]);
					return EXIT_FAILURE;
				}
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
