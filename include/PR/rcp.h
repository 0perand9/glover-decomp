#ifndef _RCP_H_
#define _RCP_H_

/* RCP register addresses, as the SDK names them. Only the ones this ROM's
 * library objects actually touch are listed; each was read off the
 * disassembly rather than copied in bulk. */

#define SP_MEM_ADDR_REG      0x04040000
#define SP_DRAM_ADDR_REG     0x04040004
#define SP_RD_LEN_REG        0x04040008
#define SP_WR_LEN_REG        0x0404000C

#define SI_DRAM_ADDR_REG     0x04800000
#define SI_PIF_ADDR_RD64B_REG 0x04800004
#define SI_PIF_ADDR_WR64B_REG 0x04800010

#define PIF_RAM_START        0x1FC007C0

#endif
