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

#define va_start(ap, parmN) (ap = (va_list)__builtin_next_arg(parmN))
#define va_arg(ap, type)    (*(type *)((ap += sizeof(type)) - sizeof(type)))
#define va_end(ap)          ((void)0)

#endif /* _STDARG_H_ */
