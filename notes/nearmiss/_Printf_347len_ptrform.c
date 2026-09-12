/* _Printf variant: the flag-bit lookup written as *(fbits + (q - fchars))
 * rather than fbits[q - fchars]. 347 instructions against the target 348,
 * one closer than _Printf_346of348.c, but the same LCS and the same &fbits
 * hoist. See _Printf_346of348.c for the full diagnosis. */
