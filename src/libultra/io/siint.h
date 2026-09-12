#ifndef _SIINT_H_
#define _SIINT_H_

/* One accessor per object in this library, so __osSiDeviceBusy is only ever
 * declared here -- it lives at vram 0x801CF4A0 in an object of its own. */
extern s32 __osSiDeviceBusy(void);

#endif
