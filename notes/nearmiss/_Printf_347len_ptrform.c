/* HEADER ONLY -- NO C BODY. This file was preserved with its diagnosis but
 * without the code it describes, so the candidate itself was lost. It is
 * superseded by _Printf_346of348_338LCS.c, which was rebuilt from the ROM and
 * carries both a body and a corrected diagnosis (BLOCKER 1 below is wrong:
 * the &fbits hoist has a source cause, not a move_movables one).
 */
/* _Printf variant: the flag-bit lookup written as *(fbits + (q - fchars))
 * rather than fbits[q - fchars]. 347 instructions against the target 348,
 * one closer than _Printf_346of348.c, but the same LCS and the same &fbits
 * hoist. See _Printf_346of348.c for the full diagnosis. */
