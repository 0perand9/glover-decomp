#ifndef _SIINT_H_
#define _SIINT_H_

/* One accessor per object in this library, so __osSiDeviceBusy is only ever
 * declared here -- it lives at vram 0x801CF4A0 in an object of its own. */
extern s32 __osSiDeviceBusy(void);

/* The SI access queue, io/siacs.c at 0x801CF7D0-0x801CF8B8. Three functions
 * over one one-message queue: create, take, release. Every SI client in this
 * library brackets its transfer with the second and third, and neither
 * returns anything any caller uses -- osEepromProbe at 0x801CFBDC and
 * 0x801CFC28 discards $v0 in both cases. */
extern void __osSiCreateAccessQueue(void);
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);

#endif
