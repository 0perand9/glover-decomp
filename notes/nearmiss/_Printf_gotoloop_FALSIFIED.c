/* _Printf with the outer format loop written as a goto rather than a for.
 * FALSIFIED: 342 instructions, 248 LCS. Removing the loop notes does stop
 * loop.c hoisting &fbits out of the outer loop, but it also stops it hoisting
 * &fchars, which the ROM DOES hoist ($s5 from the prologue). So the outer
 * loop is a real front-end loop and this is not the mechanism. Kept so the
 * experiment is not repeated. See _Printf_346of348.c. */
