#ifndef COURSEWORK_TRELLIS_H
#define COURSEWORK_TRELLIS_H

typedef struct {
    int next_state;
    int output;  /* 高位为系统位，低位为校验位，0~3 依次表示 00、01、10、11 */
} ForwardTransition; // 正向状态转移结构体，根据输入位和前驱状态确定目的状态和编码输出

typedef struct {
    int prev_state;
    int output;  // 与 BM 下标一致，0~3 依次表示 00、01、10、11（系统位在前）
} BackwardTransition; // 根据目的状态和假定输入位确定前驱状态和编码输出

/* 两张表均按 [状态][输入位] 索引，正向表查出边，反向表查入边。 */
extern const ForwardTransition forward_table[8][2];
extern const BackwardTransition backward_table[8][2];

#endif
