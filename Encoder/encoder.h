#ifndef COURSEWORK_ENCODER_H
#define COURSEWORK_ENCODER_H

/* ==================== RSC 编码 ==================== */

void RSC_encoder(const int message[], int info_length, int codeword[]);

/* ==================== Turbo 编码 ==================== */

typedef enum {
    TURBO_UNPUNCTURED,  // Turbo 未打孔
    TURBO_PUNCTURED     // Turbo 交替打孔
} TurboMode;

extern int interleaved_message[];
extern int codeword1[];
extern int codeword2[];

/* 未打孔输出 3 * info_length + 12 位，交替打孔输出 2 * info_length + 12 位。 */
void Turbo_encoder(const int message[], int info_length,
                   const int interleave_map[], int codeword[],
                   TurboMode mode);

#endif
