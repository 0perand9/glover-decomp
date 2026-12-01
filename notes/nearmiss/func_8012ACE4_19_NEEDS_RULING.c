/*
 * func_8012ACE4 (src/code_8012ACC0.c): 19/19 ONLY with the list count
 * D_801F9688 declared as a member of one object with the head D_801F9628.
 * Kept as GLOBAL_ASM because that aggregate is not established elsewhere
 * (code_80139D70.c declares `extern s32 D_801F9688;`, code_8011C7F0.c and
 * code_8019A990.c `extern NodeK D_801F9628;`) and the contract forbids
 * inventing an aggregate to host a member.
 *
 * With the plain scalar (the spelling the matched files use) the same body
 * is 12/19: sched1 moves the count's load and store above the
 * `seq->next->prev = seq` store, because a fixed-address scalar is exempt
 * from aliasing a varying-address in-struct MEM (gcc 2.7 true_dependence /
 * anti_dependence). The ROM keeps strict source order: lw seq->next,
 * sw prev, then lw/addiu/sw of the count. Statement orders tried with the
 * scalar: count++ last (12), before the final store (12), first (12);
 * `D_801F9628.prev->next = seq` instead of `seq->prev->next` (10).
 *
 * What supports the aggregate: the bss has the head at 0x801F9628 spanning
 * 0x60 bytes (D_801F9628 4 + D_801F962C 0x5C) and the count directly behind
 * it at +0x60, the same shape as code_8011C7F0.c's LinkJ
 * ({ Link sentinel; pad; s32 count; } at 0x80299250). Needs a ruling on
 * whether the head+count record may be declared.
 */

typedef struct SeqStep {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s16 unk08;
} SeqStep;

typedef struct Seq {
    /* 0x00 */ struct Seq *next;
    /* 0x04 */ struct Seq *prev;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ SeqStep *unk10[1];
} Seq;

/* 19/19 */
typedef struct SeqList {
    /* 0x00 */ Seq      head;
    /* 0x14 */ SeqStep *pad14[19];
    /* 0x60 */ s32      count;
} SeqList;
extern SeqList D_801F9628;

void func_8012ACE4(Seq *seq) {
    if (seq->next == NULL) {
        seq->next = &D_801F9628.head;
        seq->prev = D_801F9628.head.prev;
        seq->prev->next = seq;
        seq->next->prev = seq;
        D_801F9628.count++;
    }
}

#if 0
/* 12/19, with `extern Seq D_801F9628; extern s32 D_801F9688;` */
void func_8012ACE4(Seq *seq) {
    if (seq->next == NULL) {
        seq->next = &D_801F9628;
        seq->prev = D_801F9628.prev;
        seq->prev->next = seq;
        seq->next->prev = seq;
        D_801F9688++;
    }
}
#endif
