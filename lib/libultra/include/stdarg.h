#ifndef _STDARG_H_
#define _STDARG_H_

/* The o32 variable-argument interface the SDK's libc was built against.
 *
 * va_start is the compiler builtin and not the portable
 * "(char *)&parmN + sizeof(parmN)" spelling, and the ROM says which: sprintf
 * at 0x801D2150 forms its va_list with a bare "addiu $a3, $sp, 0x20" in the
 * delay slot of the call to _Printf and never stores fmt a second time. Taking
 * the address of the parameter makes it addressable and costs an extra
 * "sw $a2, 0x1C($sp)" that the ROM does not have. */
typedef char *va_list;

/* va_arg ALIGNS the pointer before it reads, and the ROM spells out both
 * cases. _Putfld fetches a four-byte argument as
 *
 *     lw $v0, 0($t0) / addiu $v0, $v0, 3 / and $v0, $v0, -4
 *     addiu $v1, $v0, 4 / sw $v1, 0($t0) / lw $v0, 0($v0)
 *
 * at 0x801D2814, and an eight-byte one with 7 and -8 in place of 3 and -4 at
 * 0x801D27F4 -- so the step is the type's alignment, 8 for a double or a
 * long long and 4 for everything else, and the value is read from the aligned
 * pointer while the stored pointer is that plus the size. A macro that just
 * did "ap += sizeof(type)" would be three instructions, not six, and would
 * mis-read every %f on an odd slot. */
#define va_start(ap, parmN) (ap = (va_list)__builtin_next_arg(parmN))
#define __va_step(type)     ((int)(sizeof(type) > 4 ? 8 : 4))
#define va_arg(ap, type)                                                      \
    (ap = (va_list)((((int)(ap) + __va_step(type) - 1) & -__va_step(type))     \
                    + sizeof(type)),                                          \
     *(type *)(void *)((ap) - sizeof(type)))
#define va_end(ap)          ((void)0)

#endif /* _STDARG_H_ */
