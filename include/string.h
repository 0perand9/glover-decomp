#ifndef _STRING_H_
#define _STRING_H_

#include <stddef.h>

/* Only the three the ROM's libc/string.c object actually defines, vram
 * 0x801D20C0-0x801D2144. The real <string.h> declares the rest of the
 * library; nothing here is invented beyond what this ROM links. */
extern void *memcpy(void *, const void *, size_t);
extern char *strchr(const char *, int);
extern size_t strlen(const char *);

#endif /* _STRING_H_ */
