/*
 * Glover (USA): the whole cartridge, in ROM order.
 *
 * This is the link. `make` hands it to ld as it stands: nothing generates it
 * and nothing rewrites it. Every file named in it is an input (ld opens a file
 * an input statement names; the Makefile builds the same list), and a section
 * it does not name is discarded.
 *
 *   ROM       VRAM        size      segment
 *   000000    -              0x40   header     the cartridge header (src/header.s)
 *   000040    -             0xFC0   boot       IPL3, the CIC-6102 boot code (extracted)
 *   001000    80100000       0x40   entry      crt0: clears .bss, sets the stack
 *   001040    80100040     0xC8E0   main       .rodata
 *   00D920    8010C920    0xC78B0              .text
 *   0D51D0    801D41D0    0x214B0              .data
 *   -         801F5680    0xBB690              .bss (not in the ROM)
 *   0F6680    -          0x709980   assets     packed from the extracted files
 *   800000                          end        (objcopy --pad-to; 8 MiB)
 *
 * Inside main each list runs in the original link's object order, which is
 * not quite the same in every section: data-only objects (the tables of
 * code_801D41D0, code_801DDE20, code_801E5840, code_801E7760, code_801EAB30)
 * sit where their bytes are, the microcode has only .text and .data, and the
 * SN exception code only .text.
 *
 * How the original linker placed things, and how this file says it
 * (notes/LINKER_FILL.md):
 *
 *   SUBALIGN(1)       every input section goes exactly where this file puts
 *                     it, whatever alignment its object declares.
 *   . = ALIGN(16);    ...and in .main's loaded part this file puts every
 *                     object's section on the next 16-byte line. SN's linker
 *                     did that; the zeros it leaves are FILL(0).
 *   linker_debris.o   what SN's linker left in some of those gaps instead of
 *                     zeros (src/sn/linker_debris.s), one section per piece,
 *                     named by its address, placed right behind the object
 *                     it follows. `tools/link_fill.py --check` fails the
 *                     build if a piece lands anywhere else.
 *   .bss              each object's .bss, then its COMMON (in the order
 *                     -G 0 --sort-common=ascending give, Makefile LDFLAGS),
 *                     object by object, no alignment between them. COMMON
 *                     has to be named in each object's own statement: a
 *                     tentative definition (`OSPiHandle CartRomHandle;`) is a
 *                     .comm and lives in no input section, and a single
 *                     `*(COMMON)` at the end puts every object's commons in
 *                     one run at the wrong address (notes/IO_REST_NOTES.md).
 *
 * The symbols <segment>_ROM_START/_ROM_END/_VRAM/_VRAM_END and
 * <segment>_<SECTION>_START/_END/_SIZE are the ones splat's script used to
 * define; they are kept so every symbol stays where it was.
 */
SECTIONS
{
    __romPos = 0;

    /* ---- header: ROM 0x0, 64 bytes; CRCs filled after the link ------ */
    header_ROM_START = __romPos;
    header_VRAM = ADDR(.header);
    .header : AT(header_ROM_START) SUBALIGN(16)
    {
        FILL(0x00000000);
        header_DATA_START = .;
        build/src/header.s.o(.data);
        header_DATA_END = .;
        header_DATA_SIZE = ABSOLUTE(header_DATA_END - header_DATA_START);
    }
    __romPos += SIZEOF(.header);
    header_ROM_END = __romPos;
    header_VRAM_END = .;

    /* ---- boot: ROM 0x40, IPL3 --------------------------------------- */
    /* Nintendo's CIC-6102 boot code, not the game's and not source: it is
     * extracted from your ROM into boot_dump/ (Makefile, "the boot code"). */
    boot_ROM_START = __romPos;
    boot_VRAM = ADDR(.boot);
    .boot : AT(boot_ROM_START) SUBALIGN(16)
    {
        FILL(0x00000000);
        boot_DATA_START = .;
        build/ipl3.o(.data);
        boot_DATA_END = .;
        boot_DATA_SIZE = ABSOLUTE(boot_DATA_END - boot_DATA_START);
    }
    __romPos += SIZEOF(.boot);
    boot_ROM_END = __romPos;
    boot_VRAM_END = .;

    /* ---- entry: ROM 0x1000, vram 0x80100000 (the header's entry point) */
    entry_ROM_START = __romPos;
    entry_VRAM = ADDR(.entry);
    .entry 0x80100000 : AT(entry_ROM_START) SUBALIGN(16)
    {
        FILL(0x00000000);
        entry_TEXT_START = .;
        build/asm/entry.s.o(.text);
        entry_TEXT_END = .;
        entry_TEXT_SIZE = ABSOLUTE(entry_TEXT_END - entry_TEXT_START);
        /* entry has no data, rodata or bss of its own */
        entry_DATA_START = .;
        entry_DATA_END = .;
        entry_DATA_SIZE = ABSOLUTE(entry_DATA_END - entry_DATA_START);
        entry_RODATA_START = .;
        entry_RODATA_END = .;
        entry_RODATA_SIZE = ABSOLUTE(entry_RODATA_END - entry_RODATA_START);
        entry_bss_VRAM = .;
        entry_BSS_START = .;
        entry_BSS_END = .;
        entry_BSS_SIZE = ABSOLUTE(entry_BSS_END - entry_BSS_START);
    }
    __romPos += SIZEOF(.entry);
    __romPos = ALIGN(__romPos, 16);
    entry_ROM_END = __romPos;
    entry_VRAM_END = .;

    /* ---- main: ROM 0x1040, vram 0x80100040 -------------------------- */
    main_ROM_START = __romPos;
    main_VRAM = ADDR(.main);
    .main 0x80100040 : AT(main_ROM_START) SUBALIGN(1)
    {
        FILL(0x00000000);
        /* .rodata: the objects' read-only data, in nearly the order of .text
         * below (the data-only objects sit where their bytes are). */
        main_RODATA_START = .;
        . = ALIGN(16); build/src/code_8010C920.c.o(.rodata);
        . = ALIGN(16); build/src/code_801E5840.c.o(.rodata);
        . = ALIGN(16); build/src/code_8010E0D0.c.o(.rodata);
        . = ALIGN(16); build/src/code_80110520.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.801003FC);
        . = ALIGN(16); build/src/code_80112830.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.801005F8);
        . = ALIGN(16); build/src/code_80114740.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80100838);
        . = ALIGN(16); build/src/code_80117020.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80100A6C);
        . = ALIGN(16); build/src/code_80118B70.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80100C24);
        . = ALIGN(16); build/src/code_8011AB30.c.o(.rodata);
        . = ALIGN(16); build/src/code_8011C7F0.c.o(.rodata);
        . = ALIGN(16); build/src/code_8012ACC0.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80101998);
        . = ALIGN(16); build/src/code_8012C2B0.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.801019C4);
        . = ALIGN(16); build/src/code_8012C5E0.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80101F63);
        . = ALIGN(16); build/src/code_801326F0.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80101F94);
        . = ALIGN(16); build/src/code_80132940.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80101FC9);
        . = ALIGN(16); build/src/code_801EAB30.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80105902);
        . = ALIGN(16); build/src/code_80133900.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80105938);
        . = ALIGN(16); build/src/code_80133E60.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80105B9C);
        . = ALIGN(16); build/src/code_80139C40.c.o(.rodata);
        . = ALIGN(16); build/src/code_80139D70.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80105D54);
        . = ALIGN(16); build/src/code_8013FBC0.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80105F44);
        . = ALIGN(16); build/src/code_801425D0.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.801060E4);
        . = ALIGN(16); build/src/code_80145680.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80106151);
        . = ALIGN(16); build/src/code_80147000.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80106434);
        . = ALIGN(16); build/src/code_8014A5C0.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.801065F4);
        . = ALIGN(16); build/src/code_8014F400.c.o(.rodata);
        . = ALIGN(16); build/src/code_80150110.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80106E9B);
        . = ALIGN(16); build/src/code_80155B90.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.801071B4);
        . = ALIGN(16); build/src/code_8015C350.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.80107498);
        . = ALIGN(16); build/src/code_80162BE0.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010770C);
        . = ALIGN(16); build/src/code_80165340.c.o(.rodata);
        . = ALIGN(16); build/src/code_801779C0.c.o(.rodata);
        . = ALIGN(16); build/src/code_80179810.c.o(.rodata);
        . = ALIGN(16); build/src/code_8017F25C.c.o(.rodata);
        . = ALIGN(16); build/src/code_801802E0.c.o(.rodata);
        . = ALIGN(16); build/src/code_80180A80.c.o(.rodata);
        . = ALIGN(16); build/src/code_80182090.c.o(.rodata);
        . = ALIGN(16); build/src/code_80188F90.c.o(.rodata);
        . = ALIGN(16); build/src/code_8018A9D0.c.o(.rodata);
        . = ALIGN(16); build/src/code_8018B310.c.o(.rodata);
        . = ALIGN(16); build/src/code_8018E380.c.o(.rodata);
        . = ALIGN(16); build/src/code_8018E660.c.o(.rodata);
        . = ALIGN(16); build/src/code_80191120.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010A47C);
        . = ALIGN(16); build/src/code_80197360.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010A82C);
        . = ALIGN(16); build/src/code_8019A990.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010B0DC);
        . = ALIGN(16); build/src/code_801A6820.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010B1F4);
        . = ALIGN(16); build/src/code_801A8E30.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010B568);
        . = ALIGN(16); build/src/code_801AE510.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010BAB4);
        . = ALIGN(16); build/src/code_801B4010.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010BCBC);
        . = ALIGN(16); build/src/code_801B6370.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010BDA8);
        . = ALIGN(16); build/src/code_801B7B40.c.o(.rodata);
        . = ALIGN(16); build/src/code_801BB710.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010C064);
        . = ALIGN(16); build/src/libgcc/udivmoddi4.c.o(.rodata);
        . = ALIGN(16); build/src/libgcc/umoddi3.c.o(.rodata);
        . = ALIGN(16); build/src/code_801BF800.c.o(.rodata);
        . = ALIGN(16); build/src/code_801C2C10.c.o(.rodata);
        . = ALIGN(16); build/src/code_801C3710.c.o(.rodata);
        . = ALIGN(16); build/asm/libultra/gu/sqrtf.s.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/cosf.c.o(.rodata);
        . = ALIGN(16); build/asm/data/libultra/gu/libm_vals.rodata.s.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/lookat.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/lookathil.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/mtxutil.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/mtxcatf.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/mtxcatl.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/perspective.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/rotate.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/normalize.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/scale.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/sinf.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/translate.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/gu/usprite.c.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/getcount.s.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/invaldcache.s.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/parameters.s.o(.rodata);
        . = ALIGN(16); build/asm/data/libultra/os/setintmask.rodata.s.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/writebackdcache.s.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/writebackdcacheall.s.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/createmesgqueue.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/createthread.c.o(.rodata);
        . = ALIGN(16); build/asm/data/libultra/os/exceptasm.rodata.s.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/interrupt.s.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/destroythread.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/gettime.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/initialize.c.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/getsr.s.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/invalicache.s.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/setfpccsr.s.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/setsr.s.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/maptlbrdb.s.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/recvmesg.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/sendmesg.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/seteventmesg.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/setthreadpri.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/settimer.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/startthread.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/stopthread.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/thread.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/timerintr.c.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/setcompare.s.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/virtualtophysical.c.o(.rodata);
        . = ALIGN(16); build/asm/libultra/os/probetlb.s.o(.rodata);
        . = ALIGN(16); build/src/libaudio/drvrnew.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/load.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/auxbus.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/env.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/debug/assert.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/filter.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/mainbus.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/resample.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/reverb.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/save.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010C61B);
        . = ALIGN(16); build/src/libaudio/sl.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/heapinit.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/heapalloc.c.o(.rodata);
        . = ALIGN(16); build/src/copy.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/synthesizer.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/synaddplayer.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/synallocvoice.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/synstopvoice.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/synstartvoice.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/synsetpitch.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/synsetvol.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/synsetfxmix.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/synsetpan.c.o(.rodata);
        . = ALIGN(16); build/src/libaudio/synallocfx.c.o(.rodata);
        . = ALIGN(16); build/src/sp/color.c.o(.rodata);
        . = ALIGN(16); build/src/sp/clearattribute.c.o(.rodata);
        . = ALIGN(16); build/src/sp/spscale.c.o(.rodata);
        . = ALIGN(16); build/src/sp/sprite.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/aigetlen.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/aisetfreq.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/aisetnextbuf.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/ai.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/sptask.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/sp.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/spsetstat.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/spsetpc.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/sprawdma.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/sptaskyield.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/sptaskyielded.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/spgetstat.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/vigetcurrframebuf.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/vi.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/vigetnextframebuf.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/vimgr.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/getthreadpri.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/vigetcurrcontext.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/visetevent.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/visetmode.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/visetspecial.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/visetyscale.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/viswapbuf.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/viswapcontext.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/viblack.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/sirawread.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/si.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/sirawwrite.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010C6C1);
        . = ALIGN(16); build/src/libultra/io/contreaddata.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/sirawdma.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/siacs.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/controller.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/conteepprobe.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/conteepwrite.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/conteepread.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/conteeplongwrite.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/conteeplongread.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/pirawread.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/pimgr.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/pirawdma.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/epirawdma.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/epidma.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/jammesg.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/pigetcmdq.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/cartrominit.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/leodiskinit.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/leointerrupt.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/driverominit.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/devmgr.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/resetglobalintmask.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/setglobalintmask.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/os/yieldthread.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/epirawread.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010C721);
        . = ALIGN(16); build/src/libultra/io/epirawwrite.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/piacs.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/io/pidma.c.o(.rodata);
        . = ALIGN(16); build/asm/libultra/libc/bcopy.s.o(.rodata);
        . = ALIGN(16); build/asm/libultra/libc/bzero.s.o(.rodata);
        . = ALIGN(16); build/src/libultra/libc/string.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/libc/sprintf.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/libc/xprintf.c.o(.rodata);
                       build/sn/linker_debris.o(.debris.8010C8A8);
        . = ALIGN(16); build/src/libultra/libc/xlitob.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/libc/ldiv.c.o(.rodata);
        . = ALIGN(16); build/src/libultra/libc/xldtob.c.o(.rodata);
        . = ALIGN(16); build/src/libgcc/divdi3.c.o(.rodata);
        . = ALIGN(16); build/src/libgcc/udivdi3.c.o(.rodata);
        main_RODATA_END = .;
        main_RODATA_SIZE = ABSOLUTE(main_RODATA_END - main_RODATA_START);

        /* .text */
        main_TEXT_START = .;

        /* SN's PC file-server client, then SN's hand-written exception code */
        . = ALIGN(16); build/src/code_8010C920.c.o(.text);
        . = ALIGN(16); build/sn/exception.o(.text);

        /* the game's code (rspboot is linked in among it) */
        . = ALIGN(16); build/src/code_8010E0D0.c.o(.text);
                       build/sn/linker_debris.o(.debris.80110518);
        . = ALIGN(16); build/src/code_80110520.c.o(.text);
                       build/sn/linker_debris.o(.debris.8011282C);
        . = ALIGN(16); build/src/code_80112830.c.o(.text);
                       build/sn/linker_debris.o(.debris.80114738);
        . = ALIGN(16); build/src/code_80114740.c.o(.text);
                       build/sn/linker_debris.o(.debris.80117018);
        . = ALIGN(16); build/src/code_80117020.c.o(.text);
                       build/sn/linker_debris.o(.debris.80118B68);
        . = ALIGN(16); build/src/code_80118B70.c.o(.text);
                       build/sn/linker_debris.o(.debris.8011AB24);
        . = ALIGN(16); build/src/code_8011AB30.c.o(.text);
        . = ALIGN(16); build/rsp/rspboot.o(.text);
        . = ALIGN(16); build/src/code_8011C7F0.c.o(.text);
                       build/sn/linker_debris.o(.debris.8012ACB8);
        . = ALIGN(16); build/src/code_8012ACC0.c.o(.text);
                       build/sn/linker_debris.o(.debris.8012C2A8);
        . = ALIGN(16); build/src/code_8012C2B0.c.o(.text);
                       build/sn/linker_debris.o(.debris.8012C5D8);
        . = ALIGN(16); build/src/code_8012C5E0.c.o(.text);
                       build/sn/linker_debris.o(.debris.801326E4);
        . = ALIGN(16); build/src/code_801326F0.c.o(.text);
                       build/sn/linker_debris.o(.debris.80132934);
        . = ALIGN(16); build/src/code_80132940.c.o(.text);
                       build/sn/linker_debris.o(.debris.801338F8);
        . = ALIGN(16); build/src/code_80133900.c.o(.text);
        . = ALIGN(16); build/src/code_80133E60.c.o(.text);
                       build/sn/linker_debris.o(.debris.80139C34);
        . = ALIGN(16); build/src/code_80139C40.c.o(.text);
        . = ALIGN(16); build/src/code_80139D70.c.o(.text);
                       build/sn/linker_debris.o(.debris.8013FBB8);
        . = ALIGN(16); build/src/code_8013FBC0.c.o(.text);
                       build/sn/linker_debris.o(.debris.801425C8);
        . = ALIGN(16); build/src/code_801425D0.c.o(.text);
                       build/sn/linker_debris.o(.debris.80145674);
        . = ALIGN(16); build/src/code_80145680.c.o(.text);
                       build/sn/linker_debris.o(.debris.80146FF4);
        . = ALIGN(16); build/src/code_80147000.c.o(.text);
        . = ALIGN(16); build/src/code_8014A5C0.c.o(.text);
                       build/sn/linker_debris.o(.debris.8014F3F4);
        . = ALIGN(16); build/src/code_8014F400.c.o(.text);
        . = ALIGN(16); build/src/code_80150110.c.o(.text);
                       build/sn/linker_debris.o(.debris.80155B84);
        . = ALIGN(16); build/src/code_80155B90.c.o(.text);
                       build/sn/linker_debris.o(.debris.8015C34C);
        . = ALIGN(16); build/src/code_8015C350.c.o(.text);
                       build/sn/linker_debris.o(.debris.80162BD4);
        . = ALIGN(16); build/src/code_80162BE0.c.o(.text);
                       build/sn/linker_debris.o(.debris.80165338);
        . = ALIGN(16); build/src/code_80165340.c.o(.text);
                       build/sn/linker_debris.o(.debris.801779BC);
        . = ALIGN(16); build/src/code_801779C0.c.o(.text);
                       build/sn/linker_debris.o(.debris.80179808);
        . = ALIGN(16); build/src/code_80179810.c.o(.text);
        . = ALIGN(16); build/src/code_8017F25C.c.o(.text);
                       build/sn/linker_debris.o(.debris.801802D8);
        . = ALIGN(16); build/src/code_801802E0.c.o(.text);
                       build/sn/linker_debris.o(.debris.80180A7C);
        . = ALIGN(16); build/src/code_80180A80.c.o(.text);
        . = ALIGN(16); build/src/code_80182090.c.o(.text);
                       build/sn/linker_debris.o(.debris.80188F88);
        . = ALIGN(16); build/src/code_80188F90.c.o(.text);
                       build/sn/linker_debris.o(.debris.8018A9C8);
        . = ALIGN(16); build/src/code_8018A9D0.c.o(.text);
                       build/sn/linker_debris.o(.debris.8018B30C);
        . = ALIGN(16); build/src/code_8018B310.c.o(.text);
                       build/sn/linker_debris.o(.debris.8018E37C);
        . = ALIGN(16); build/src/code_8018E380.c.o(.text);
                       build/sn/linker_debris.o(.debris.8018E658);
        . = ALIGN(16); build/src/code_8018E660.c.o(.text);
                       build/sn/linker_debris.o(.debris.80191114);
        . = ALIGN(16); build/src/code_80191120.c.o(.text);
        . = ALIGN(16); build/src/code_80197360.c.o(.text);
                       build/sn/linker_debris.o(.debris.8019A988);
        . = ALIGN(16); build/src/code_8019A990.c.o(.text);
                       build/sn/linker_debris.o(.debris.801A6814);
        . = ALIGN(16); build/src/code_801A6820.c.o(.text);
                       build/sn/linker_debris.o(.debris.801A8E28);
        . = ALIGN(16); build/src/code_801A8E30.c.o(.text);
                       build/sn/linker_debris.o(.debris.801AE508);
        . = ALIGN(16); build/src/code_801AE510.c.o(.text);
        . = ALIGN(16); build/src/code_801B4010.c.o(.text);
                       build/sn/linker_debris.o(.debris.801B6364);
        . = ALIGN(16); build/src/code_801B6370.c.o(.text);
                       build/sn/linker_debris.o(.debris.801B7B34);
        . = ALIGN(16); build/src/code_801B7B40.c.o(.text);
                       build/sn/linker_debris.o(.debris.801BB704);
        . = ALIGN(16); build/src/code_801BB710.c.o(.text);

        /* RSP microcode: graphics, sprite, audio (armips, src/rsp/) */
        . = ALIGN(16); build/rsp/gspF3DEX_fifo.o(.text);
        . = ALIGN(16); build/rsp/gspSprite2D.o(.text);
        . = ALIGN(16); build/rsp/aspMain.o(.text);

        /* the audio sequencer, manager and synth setup (IDO 7.1) */
        . = ALIGN(16); build/src/code_801BF800.c.o(.text);
        . = ALIGN(16); build/src/code_801C2C10.c.o(.text);
        . = ALIGN(16); build/src/code_801C3710.c.o(.text);

        /* libultra: gu */
        . = ALIGN(16); build/asm/libultra/gu/sqrtf.s.o(.text);
        . = ALIGN(16); build/src/libultra/gu/cosf.c.o(.text);
        . = ALIGN(16); build/src/libultra/gu/lookat.c.o(.text);
        . = ALIGN(16); build/src/libultra/gu/lookathil.c.o(.text);
        . = ALIGN(16); build/src/libultra/gu/mtxutil.c.o(.text);
        . = ALIGN(16); build/src/libultra/gu/mtxcatf.c.o(.text);
        . = ALIGN(16); build/src/libultra/gu/mtxcatl.c.o(.text);
        . = ALIGN(16); build/src/libultra/gu/perspective.c.o(.text);
        . = ALIGN(16); build/src/libultra/gu/rotate.c.o(.text);
        . = ALIGN(16); build/src/libultra/gu/normalize.c.o(.text);
        . = ALIGN(16); build/src/libultra/gu/scale.c.o(.text);
        . = ALIGN(16); build/src/libultra/gu/sinf.c.o(.text);
        . = ALIGN(16); build/src/libultra/gu/translate.c.o(.text);
        . = ALIGN(16); build/src/libultra/gu/usprite.c.o(.text);

        /* libultra: os */
        . = ALIGN(16); build/asm/libultra/os/getcount.s.o(.text);
        . = ALIGN(16); build/asm/libultra/os/invaldcache.s.o(.text);
        . = ALIGN(16); build/asm/libultra/os/parameters.s.o(.text);
        . = ALIGN(16); build/asm/libultra/os/setintmask.s.o(.text);
        . = ALIGN(16); build/asm/libultra/os/writebackdcache.s.o(.text);
        . = ALIGN(16); build/asm/libultra/os/writebackdcacheall.s.o(.text);
        . = ALIGN(16); build/src/libultra/os/createmesgqueue.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/createthread.c.o(.text);
        . = ALIGN(16); build/asm/libultra/os/exceptasm.s.o(.text);
        . = ALIGN(16); build/asm/libultra/os/interrupt.s.o(.text);
        . = ALIGN(16); build/src/libultra/os/destroythread.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/gettime.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/initialize.c.o(.text);
        . = ALIGN(16); build/asm/libultra/os/getsr.s.o(.text);
        . = ALIGN(16); build/asm/libultra/os/invalicache.s.o(.text);
        . = ALIGN(16); build/asm/libultra/os/setfpccsr.s.o(.text);
        . = ALIGN(16); build/asm/libultra/os/setsr.s.o(.text);
        . = ALIGN(16); build/asm/libultra/os/maptlbrdb.s.o(.text);
        . = ALIGN(16); build/src/libultra/os/recvmesg.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/sendmesg.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/seteventmesg.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/setthreadpri.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/settimer.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/startthread.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/stopthread.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/thread.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/timerintr.c.o(.text);
        . = ALIGN(16); build/asm/libultra/os/setcompare.s.o(.text);
        . = ALIGN(16); build/src/libultra/os/virtualtophysical.c.o(.text);
        . = ALIGN(16); build/asm/libultra/os/probetlb.s.o(.text);

        /* libaudio (with the assert handler among it) */
        . = ALIGN(16); build/src/libaudio/drvrnew.c.o(.text);
        . = ALIGN(16); build/src/libaudio/load.c.o(.text);
        . = ALIGN(16); build/src/libaudio/auxbus.c.o(.text);
        . = ALIGN(16); build/src/libaudio/env.c.o(.text);
        . = ALIGN(16); build/src/libultra/debug/assert.c.o(.text);
        . = ALIGN(16); build/src/libaudio/filter.c.o(.text);
        . = ALIGN(16); build/src/libaudio/mainbus.c.o(.text);
        . = ALIGN(16); build/src/libaudio/resample.c.o(.text);
        . = ALIGN(16); build/src/libaudio/reverb.c.o(.text);
        . = ALIGN(16); build/src/libaudio/save.c.o(.text);
        . = ALIGN(16); build/src/libaudio/sl.c.o(.text);
        . = ALIGN(16); build/src/libaudio/heapinit.c.o(.text);
        . = ALIGN(16); build/src/libaudio/heapalloc.c.o(.text);
        . = ALIGN(16); build/src/copy.c.o(.text);
        . = ALIGN(16); build/src/libaudio/synthesizer.c.o(.text);
        . = ALIGN(16); build/src/libaudio/synaddplayer.c.o(.text);
        . = ALIGN(16); build/src/libaudio/synallocvoice.c.o(.text);
        . = ALIGN(16); build/src/libaudio/synstopvoice.c.o(.text);
        . = ALIGN(16); build/src/libaudio/synstartvoice.c.o(.text);
        . = ALIGN(16); build/src/libaudio/synsetpitch.c.o(.text);
        . = ALIGN(16); build/src/libaudio/synsetvol.c.o(.text);
        . = ALIGN(16); build/src/libaudio/synsetfxmix.c.o(.text);
        . = ALIGN(16); build/src/libaudio/synsetpan.c.o(.text);
        . = ALIGN(16); build/src/libaudio/synallocfx.c.o(.text);

        /* the sprite library */
        . = ALIGN(16); build/src/sp/color.c.o(.text);
        . = ALIGN(16); build/src/sp/clearattribute.c.o(.text);
        . = ALIGN(16); build/src/sp/spscale.c.o(.text);
        . = ALIGN(16); build/src/sp/sprite.c.o(.text);

        /* libultra: io */
        . = ALIGN(16); build/src/libultra/io/aigetlen.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/aisetfreq.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/aisetnextbuf.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/ai.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/sptask.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/sp.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/spsetstat.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/spsetpc.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/sprawdma.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/sptaskyield.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/sptaskyielded.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/spgetstat.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/vigetcurrframebuf.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/vi.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/vigetnextframebuf.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/vimgr.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/getthreadpri.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/vigetcurrcontext.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/visetevent.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/visetmode.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/visetspecial.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/visetyscale.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/viswapbuf.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/viswapcontext.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/viblack.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/sirawread.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/si.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/sirawwrite.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/contreaddata.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/sirawdma.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/siacs.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/controller.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/conteepprobe.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/conteepwrite.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/conteepread.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/conteeplongwrite.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/conteeplongread.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/pirawread.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/pimgr.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/pirawdma.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/epirawdma.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/epidma.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/jammesg.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/pigetcmdq.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/cartrominit.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/leodiskinit.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/leointerrupt.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/driverominit.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/devmgr.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/resetglobalintmask.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/setglobalintmask.c.o(.text);
        . = ALIGN(16); build/src/libultra/os/yieldthread.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/epirawread.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/epirawwrite.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/piacs.c.o(.text);
        . = ALIGN(16); build/src/libultra/io/pidma.c.o(.text);

        /* libultra: libc */
        . = ALIGN(16); build/asm/libultra/libc/bcopy.s.o(.text);
        . = ALIGN(16); build/asm/libultra/libc/bzero.s.o(.text);
        . = ALIGN(16); build/src/libultra/libc/string.c.o(.text);
        . = ALIGN(16); build/src/libultra/libc/sprintf.c.o(.text);
        . = ALIGN(16); build/src/libultra/libc/xprintf.c.o(.text);
        . = ALIGN(16); build/src/libultra/libc/xlitob.c.o(.text);
        . = ALIGN(16); build/src/libultra/libc/ldiv.c.o(.text);
        . = ALIGN(16); build/src/libultra/libc/xldtob.c.o(.text);

        /* libgcc: 64-bit division */
        . = ALIGN(16); build/src/libgcc/divdi3.c.o(.text);
                       build/sn/linker_debris.o(.debris.801D3B38);
        . = ALIGN(16); build/src/libgcc/udivdi3.c.o(.text);
        . = ALIGN(16); build/src/libgcc/udivmoddi4.c.o(.text);
                       build/sn/linker_debris.o(.debris.801D419C);
        . = ALIGN(16); build/src/libgcc/umoddi3.c.o(.text);
                       build/sn/linker_debris.o(.debris.801D41CC);
        main_TEXT_END = .;
        main_TEXT_SIZE = ABSOLUTE(main_TEXT_END - main_TEXT_START);

        /* .data, in the order of .text again, with the data-only objects'
         * tables where their bytes are. */
        main_DATA_START = .;
        . = ALIGN(16); build/src/code_8010C920.c.o(.data);
        . = ALIGN(16); build/src/code_801D41D0.c.o(.data);
        . = ALIGN(16); build/src/code_801DDE20.c.o(.data);
        . = ALIGN(16); build/src/code_801E5840.c.o(.data);
        . = ALIGN(16); build/src/code_8010E0D0.c.o(.data);
                       build/sn/linker_debris.o(.debris.801E659C);
        . = ALIGN(16); build/src/code_80110520.c.o(.data);
                       build/sn/linker_debris.o(.unowned.801E65BC);
        . = ALIGN(16); build/src/code_80112830.c.o(.data);
                       build/sn/linker_debris.o(.debris.801E662D);
        . = ALIGN(16); build/src/code_80114740.c.o(.data);
                       build/sn/linker_debris.o(.debris.801E66A4);
        . = ALIGN(16); build/src/code_80117020.c.o(.data);
                       build/sn/linker_debris.o(.debris.801E66BC);
        . = ALIGN(16); build/src/code_80118B70.c.o(.data);
        . = ALIGN(16); build/src/code_8011AB30.c.o(.data);
                       build/sn/linker_debris.o(.debris.801E6784);
        . = ALIGN(16); build/src/code_8011C7F0.c.o(.data);
                       build/sn/linker_debris.o(.debris.801E76A6);
        . = ALIGN(16); build/src/code_8012ACC0.c.o(.data);
                       build/sn/linker_debris.o(.debris.801E76B4);
        . = ALIGN(16); build/src/code_8012C2B0.c.o(.data);
                       build/sn/linker_debris.o(.debris.801E76C8);
        . = ALIGN(16); build/src/code_8012C5E0.c.o(.data);
                       build/sn/linker_debris.o(.debris.801E774C);
        . = ALIGN(16); build/src/code_801326F0.c.o(.data);
                       build/sn/linker_debris.o(.debris.801E7754);
        . = ALIGN(16); build/src/code_801E7760.c.o(.data);
                       build/sn/linker_debris.o(.debris.801EA9D4);
        . = ALIGN(16); build/src/code_80132940.c.o(.data);
        . = ALIGN(16); build/src/code_80133900.c.o(.data);
        . = ALIGN(16); build/src/code_801EAB30.c.o(.data);
        . = ALIGN(16); build/src/code_80133E60.c.o(.data);
        . = ALIGN(16); build/src/code_80139C40.c.o(.data);
        . = ALIGN(16); build/src/code_80139D70.c.o(.data);
                       build/sn/linker_debris.o(.debris.801EC7FC);
        . = ALIGN(16); build/src/code_8013FBC0.c.o(.data);
        . = ALIGN(16); build/src/code_801425D0.c.o(.data);
                       build/sn/linker_debris.o(.debris.801EC8F4);
        . = ALIGN(16); build/src/code_80145680.c.o(.data);
        . = ALIGN(16); build/src/code_80147000.c.o(.data);
                       build/sn/linker_debris.o(.debris.801ED3F4);
        . = ALIGN(16); build/src/code_8014A5C0.c.o(.data);
                       build/sn/linker_debris.o(.debris.801ED66C);
        . = ALIGN(16); build/src/code_8014F400.c.o(.data);
        . = ALIGN(16); build/src/code_80150110.c.o(.data);
                       build/sn/linker_debris.o(.debris.801ED674);
        . = ALIGN(16); build/src/code_80155B90.c.o(.data);
                       build/sn/linker_debris.o(.debris.801ED8E4);
        . = ALIGN(16); build/src/code_8015C350.c.o(.data);
                       build/sn/linker_debris.o(.debris.801EEB6C);
        . = ALIGN(16); build/src/code_80162BE0.c.o(.data);
                       build/sn/linker_debris.o(.objdata.801EEBC8);
                       build/sn/linker_debris.o(.debris.801EEBCA);
        . = ALIGN(16); build/src/code_80165340.c.o(.data);
                       build/sn/linker_debris.o(.debris.801EF47C);
        . = ALIGN(16); build/src/code_801779C0.c.o(.data);
                       build/sn/linker_debris.o(.debris.801EFC74);
        . = ALIGN(16); build/src/code_80179810.c.o(.data);
                       build/sn/linker_debris.o(.debris.801EFC88);
        . = ALIGN(16); build/src/code_8017F25C.c.o(.data);
                       build/sn/linker_debris.o(.objdata.801EFCA0);
                       build/sn/linker_debris.o(.debris.801EFCA1);
        . = ALIGN(16); build/src/code_801802E0.c.o(.data);
        . = ALIGN(16); build/src/code_80180A80.c.o(.data);
        . = ALIGN(16); build/src/code_80182090.c.o(.data);
                       build/sn/linker_debris.o(.objdata.801EFD44);
                       build/sn/linker_debris.o(.debris.801EFD46);
        . = ALIGN(16); build/src/code_80188F90.c.o(.data);
                       build/sn/linker_debris.o(.debris.801EFD54);
        . = ALIGN(16); build/src/code_8018A9D0.c.o(.data);
        . = ALIGN(16); build/src/code_8018B310.c.o(.data);
                       build/sn/linker_debris.o(.objdata.801EFDB8);
                       build/sn/linker_debris.o(.debris.801EFDBA);
        . = ALIGN(16); build/src/code_8018E380.c.o(.data);
                       build/sn/linker_debris.o(.debris.801EFDC4);
        . = ALIGN(16); build/src/code_8018E660.c.o(.data);
        . = ALIGN(16); build/src/code_80191120.c.o(.data);
                       build/sn/linker_debris.o(.debris.801F01A4);
        . = ALIGN(16); build/src/code_80197360.c.o(.data);
        . = ALIGN(16); build/src/code_8019A990.c.o(.data);
                       build/sn/linker_debris.o(.objdata.801F0228);
                       build/sn/linker_debris.o(.debris.801F022E);
        . = ALIGN(16); build/src/code_801A6820.c.o(.data);
                       build/sn/linker_debris.o(.objdata.801F0278);
                       build/sn/linker_debris.o(.debris.801F027A);
        . = ALIGN(16); build/src/code_801A8E30.c.o(.data);
                       build/sn/linker_debris.o(.unowned.801F1A88);
                       build/sn/linker_debris.o(.debris.801F1A8C);
        . = ALIGN(16); build/src/code_801AE510.c.o(.data);
                       build/sn/linker_debris.o(.debris.801F1AF8);
        . = ALIGN(16); build/src/code_801B4010.c.o(.data);
                       build/sn/linker_debris.o(.debris.801F1B18);
        . = ALIGN(16); build/src/code_801B6370.c.o(.data);
                       build/sn/linker_debris.o(.debris.801F20E4);
        . = ALIGN(16); build/src/code_801B7B40.c.o(.data);
                       build/sn/linker_debris.o(.objdata.801F2180);
                       build/sn/linker_debris.o(.debris.801F2181);
        . = ALIGN(16); build/src/code_801BB710.c.o(.data);
                       build/sn/linker_debris.o(.debris.801F263C);
        . = ALIGN(16); build/rsp/gspF3DEX_fifo.o(.data);
        . = ALIGN(16); build/rsp/gspSprite2D.o(.data);
                       build/sn/linker_debris.o(.unowned.801F3640);
        . = ALIGN(16); build/rsp/aspMain.o(.data);
        . = ALIGN(16); build/src/code_801BF800.c.o(.data);
        . = ALIGN(16); build/src/code_801C2C10.c.o(.data);
        . = ALIGN(16); build/src/code_801C3710.c.o(.data);
        . = ALIGN(16); build/asm/libultra/gu/sqrtf.s.o(.data);
        . = ALIGN(16); build/src/libultra/gu/cosf.c.o(.data);
        . = ALIGN(16); build/src/libultra/gu/lookat.c.o(.data);
        . = ALIGN(16); build/src/libultra/gu/lookathil.c.o(.data);
        . = ALIGN(16); build/src/libultra/gu/mtxutil.c.o(.data);
        . = ALIGN(16); build/src/libultra/gu/mtxcatf.c.o(.data);
        . = ALIGN(16); build/src/libultra/gu/mtxcatl.c.o(.data);
        . = ALIGN(16); build/src/libultra/gu/perspective.c.o(.data);
        . = ALIGN(16); build/src/libultra/gu/rotate.c.o(.data);
        . = ALIGN(16); build/src/libultra/gu/normalize.c.o(.data);
        . = ALIGN(16); build/src/libultra/gu/scale.c.o(.data);
        . = ALIGN(16); build/src/libultra/gu/sinf.c.o(.data);
        . = ALIGN(16); build/src/libultra/gu/translate.c.o(.data);
        . = ALIGN(16); build/src/libultra/gu/usprite.c.o(.data);
        . = ALIGN(16); build/asm/libultra/os/getcount.s.o(.data);
        . = ALIGN(16); build/asm/libultra/os/invaldcache.s.o(.data);
        . = ALIGN(16); build/asm/libultra/os/parameters.s.o(.data);
        . = ALIGN(16); build/asm/libultra/os/setintmask.s.o(.data);
        . = ALIGN(16); build/asm/libultra/os/writebackdcache.s.o(.data);
        . = ALIGN(16); build/asm/libultra/os/writebackdcacheall.s.o(.data);
        . = ALIGN(16); build/src/libultra/os/createmesgqueue.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/createthread.c.o(.data);
        . = ALIGN(16); build/asm/data/libultra/os/exceptasm.data.s.o(.data);
        . = ALIGN(16); build/asm/libultra/os/interrupt.s.o(.data);
        . = ALIGN(16); build/src/libultra/os/destroythread.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/gettime.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/initialize.c.o(.data);
        . = ALIGN(16); build/asm/libultra/os/getsr.s.o(.data);
        . = ALIGN(16); build/asm/libultra/os/invalicache.s.o(.data);
        . = ALIGN(16); build/asm/libultra/os/setfpccsr.s.o(.data);
        . = ALIGN(16); build/asm/libultra/os/setsr.s.o(.data);
        . = ALIGN(16); build/asm/libultra/os/maptlbrdb.s.o(.data);
        . = ALIGN(16); build/src/libultra/os/recvmesg.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/sendmesg.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/seteventmesg.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/setthreadpri.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/settimer.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/startthread.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/stopthread.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/thread.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/timerintr.c.o(.data);
        . = ALIGN(16); build/asm/libultra/os/setcompare.s.o(.data);
        . = ALIGN(16); build/src/libultra/os/virtualtophysical.c.o(.data);
        . = ALIGN(16); build/asm/libultra/os/probetlb.s.o(.data);
        . = ALIGN(16); build/src/libaudio/drvrnew.c.o(.data);
        . = ALIGN(16); build/src/libaudio/load.c.o(.data);
        . = ALIGN(16); build/src/libaudio/auxbus.c.o(.data);
        . = ALIGN(16); build/src/libaudio/env.c.o(.data);
        . = ALIGN(16); build/src/libultra/debug/assert.c.o(.data);
        . = ALIGN(16); build/src/libaudio/filter.c.o(.data);
        . = ALIGN(16); build/src/libaudio/mainbus.c.o(.data);
        . = ALIGN(16); build/src/libaudio/resample.c.o(.data);
        . = ALIGN(16); build/src/libaudio/reverb.c.o(.data);
        . = ALIGN(16); build/src/libaudio/save.c.o(.data);
        . = ALIGN(16); build/src/libaudio/sl.c.o(.data);
        . = ALIGN(16); build/src/libaudio/heapinit.c.o(.data);
        . = ALIGN(16); build/src/libaudio/heapalloc.c.o(.data);
        . = ALIGN(16); build/src/copy.c.o(.data);
        . = ALIGN(16); build/src/libaudio/synthesizer.c.o(.data);
        . = ALIGN(16); build/src/libaudio/synaddplayer.c.o(.data);
        . = ALIGN(16); build/src/libaudio/synallocvoice.c.o(.data);
        . = ALIGN(16); build/src/libaudio/synstopvoice.c.o(.data);
        . = ALIGN(16); build/src/libaudio/synstartvoice.c.o(.data);
        . = ALIGN(16); build/src/libaudio/synsetpitch.c.o(.data);
        . = ALIGN(16); build/src/libaudio/synsetvol.c.o(.data);
        . = ALIGN(16); build/src/libaudio/synsetfxmix.c.o(.data);
        . = ALIGN(16); build/src/libaudio/synsetpan.c.o(.data);
        . = ALIGN(16); build/src/libaudio/synallocfx.c.o(.data);
        . = ALIGN(16); build/src/sp/color.c.o(.data);
        . = ALIGN(16); build/src/sp/clearattribute.c.o(.data);
        . = ALIGN(16); build/src/sp/spscale.c.o(.data);
        . = ALIGN(16); build/src/sp/sprite.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/aigetlen.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/aisetfreq.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/aisetnextbuf.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/ai.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/sptask.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/sp.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/spsetstat.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/spsetpc.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/sprawdma.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/sptaskyield.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/sptaskyielded.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/spgetstat.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/vigetcurrframebuf.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/vi.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/vigetnextframebuf.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/vimgr.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/getthreadpri.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/vigetcurrcontext.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/visetevent.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/visetmode.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/visetspecial.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/visetyscale.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/viswapbuf.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/viswapcontext.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/viblack.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/sirawread.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/si.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/sirawwrite.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/contreaddata.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/sirawdma.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/vitbl.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/siacs.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/controller.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/conteepprobe.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/conteepwrite.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/conteepread.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/conteeplongwrite.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/conteeplongread.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/pirawread.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/vimodentsclan1.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/vimodepallan1.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/vimodempallan1.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/pimgr.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/pirawdma.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/epirawdma.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/epidma.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/jammesg.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/pigetcmdq.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/cartrominit.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/leodiskinit.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/leointerrupt.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/driverominit.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/devmgr.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/resetglobalintmask.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/setglobalintmask.c.o(.data);
        . = ALIGN(16); build/src/libultra/os/yieldthread.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/epirawread.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/epirawwrite.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/piacs.c.o(.data);
        . = ALIGN(16); build/src/libultra/io/pidma.c.o(.data);
        . = ALIGN(16); build/asm/libultra/libc/bcopy.s.o(.data);
        . = ALIGN(16); build/asm/libultra/libc/bzero.s.o(.data);
        . = ALIGN(16); build/src/libultra/libc/string.c.o(.data);
        . = ALIGN(16); build/src/libultra/libc/sprintf.c.o(.data);
        . = ALIGN(16); build/src/libultra/libc/xprintf.c.o(.data);
        . = ALIGN(16); build/src/libultra/libc/xlitob.c.o(.data);
        . = ALIGN(16); build/src/libultra/libc/ldiv.c.o(.data);
        . = ALIGN(16); build/src/libultra/libc/xldtob.c.o(.data);
        . = ALIGN(16); build/src/libgcc/divdi3.c.o(.data);
        . = ALIGN(16); build/src/libgcc/udivdi3.c.o(.data);
        . = ALIGN(16); build/src/libgcc/udivmoddi4.c.o(.data);
        . = ALIGN(16); build/src/libgcc/umoddi3.c.o(.data);
        main_DATA_END = .;
        main_DATA_SIZE = ABSOLUTE(main_DATA_END - main_DATA_START);
    }
    /* .bss: not in the ROM. entry zeroes [main_BSS_START, main_BSS_END). */
    main_bss_VRAM = ADDR(.main_bss);
    .main_bss (NOLOAD) : SUBALIGN(1)
    {
        FILL(0x00000000);
        main_BSS_START = .;
        build/src/code_8010C920.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss.bss.s.o(.bss COMMON .scommon);
        build/src/code_8010E0D0.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r2.bss.s.o(.bss COMMON .scommon);
        build/src/code_80110520.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r3.bss.s.o(.bss COMMON .scommon);
        build/src/code_80112830.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r4.bss.s.o(.bss COMMON .scommon);
        build/src/code_80114740.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r5.bss.s.o(.bss COMMON .scommon);
        build/src/code_80117020.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r6.bss.s.o(.bss COMMON .scommon);
        build/src/code_80118B70.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r7.bss.s.o(.bss COMMON .scommon);
        build/src/code_8011AB30.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r8.bss.s.o(.bss COMMON .scommon);
        build/src/code_8011C7F0.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r9.bss.s.o(.bss COMMON .scommon);
        build/src/code_8012ACC0.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r10.bss.s.o(.bss COMMON .scommon);
        build/src/code_8012C2B0.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r11.bss.s.o(.bss COMMON .scommon);
        build/src/code_8012C5E0.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r12.bss.s.o(.bss COMMON .scommon);
        build/src/code_801326F0.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r13.bss.s.o(.bss COMMON .scommon);
        build/src/code_80132940.c.o(.bss COMMON .scommon);
        build/src/code_80133900.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r14.bss.s.o(.bss COMMON .scommon);
        build/src/code_80133E60.c.o(.bss COMMON .scommon);
        build/src/code_80139C40.c.o(.bss COMMON .scommon);
        build/src/code_80139D70.c.o(.bss COMMON .scommon);
        build/src/code_8013FBC0.c.o(.bss COMMON .scommon);
        build/src/code_801425D0.c.o(.bss COMMON .scommon);
        build/src/code_80145680.c.o(.bss COMMON .scommon);
        build/src/code_80147000.c.o(.bss COMMON .scommon);
        build/src/code_8014A5C0.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r18.bss.s.o(.bss COMMON .scommon);
        build/src/code_8014F400.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r24z.bss.s.o(.bss COMMON .scommon);
        build/src/code_80150110.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r25z.bss.s.o(.bss COMMON .scommon);
        build/src/code_80155B90.c.o(.bss COMMON .scommon);
        build/src/code_8015C350.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r26z.bss.s.o(.bss COMMON .scommon);
        build/src/code_80162BE0.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r28z.bss.s.o(.bss COMMON .scommon);
        build/src/code_80165340.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r29z.bss.s.o(.bss COMMON .scommon);
        build/src/code_801779C0.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r30z.bss.s.o(.bss COMMON .scommon);
        build/src/code_80179810.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r31z.bss.s.o(.bss COMMON .scommon);
        build/src/code_8017F25C.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r33z.bss.s.o(.bss COMMON .scommon);
        build/src/code_801802E0.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r34z.bss.s.o(.bss COMMON .scommon);
        build/src/code_80180A80.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r34a.bss.s.o(.bss COMMON .scommon);
        build/src/code_80182090.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r35z.bss.s.o(.bss COMMON .scommon);
        build/src/code_80188F90.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r36z.bss.s.o(.bss COMMON .scommon);
        build/src/code_8018A9D0.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r37z.bss.s.o(.bss COMMON .scommon);
        build/src/code_8018B310.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r38z.bss.s.o(.bss COMMON .scommon);
        build/src/code_8018E380.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r39z.bss.s.o(.bss COMMON .scommon);
        build/src/code_8018E660.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r40z.bss.s.o(.bss COMMON .scommon);
        build/src/code_80191120.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r41z.bss.s.o(.bss COMMON .scommon);
        build/src/code_80197360.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r42z.bss.s.o(.bss COMMON .scommon);
        build/src/code_8019A990.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r43a.bss.s.o(.bss COMMON .scommon);
        build/src/code_801A6820.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r43z.bss.s.o(.bss COMMON .scommon);
        build/src/code_801A8E30.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r44z.bss.s.o(.bss COMMON .scommon);
        build/src/code_801AE510.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r46z.bss.s.o(.bss COMMON .scommon);
        build/src/code_801B4010.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r47z.bss.s.o(.bss COMMON .scommon);
        build/src/code_801B6370.c.o(.bss COMMON .scommon);
        build/src/code_801B7B40.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r49z.bss.s.o(.bss COMMON .scommon);
        build/src/code_801BB710.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_r50z.bss.s.o(.bss COMMON .scommon);
        build/src/code_801BF800.c.o(.bss COMMON .scommon);
        build/src/code_801C2C10.c.o(.bss COMMON .scommon);
        build/src/code_801C3710.c.o(.bss COMMON .scommon);
        build/asm/libultra/gu/sqrtf.s.o(.bss COMMON .scommon);
        build/src/libultra/gu/cosf.c.o(.bss COMMON .scommon);
        build/src/libultra/gu/lookat.c.o(.bss COMMON .scommon);
        build/src/libultra/gu/lookathil.c.o(.bss COMMON .scommon);
        build/src/libultra/gu/mtxutil.c.o(.bss COMMON .scommon);
        build/src/libultra/gu/mtxcatf.c.o(.bss COMMON .scommon);
        build/src/libultra/gu/mtxcatl.c.o(.bss COMMON .scommon);
        build/src/libultra/gu/perspective.c.o(.bss COMMON .scommon);
        build/src/libultra/gu/rotate.c.o(.bss COMMON .scommon);
        build/src/libultra/gu/normalize.c.o(.bss COMMON .scommon);
        build/src/libultra/gu/scale.c.o(.bss COMMON .scommon);
        build/src/libultra/gu/sinf.c.o(.bss COMMON .scommon);
        build/src/libultra/gu/translate.c.o(.bss COMMON .scommon);
        build/src/libultra/gu/usprite.c.o(.bss COMMON .scommon);
        build/asm/libultra/os/getcount.s.o(.bss COMMON .scommon);
        build/asm/libultra/os/invaldcache.s.o(.bss COMMON .scommon);
        build/asm/libultra/os/parameters.s.o(.bss COMMON .scommon);
        build/asm/libultra/os/setintmask.s.o(.bss COMMON .scommon);
        build/asm/libultra/os/writebackdcache.s.o(.bss COMMON .scommon);
        build/asm/libultra/os/writebackdcacheall.s.o(.bss COMMON .scommon);
        build/src/libultra/os/createmesgqueue.c.o(.bss COMMON .scommon);
        build/src/libultra/os/createthread.c.o(.bss COMMON .scommon);
        build/asm/libultra/os/exceptasm.s.o(.bss COMMON .scommon);
        build/asm/libultra/os/interrupt.s.o(.bss COMMON .scommon);
        build/src/libultra/os/destroythread.c.o(.bss COMMON .scommon);
        build/src/libultra/os/gettime.c.o(.bss COMMON .scommon);
        build/src/libultra/os/initialize.c.o(.bss COMMON .scommon);
        build/asm/libultra/os/getsr.s.o(.bss COMMON .scommon);
        build/asm/libultra/os/invalicache.s.o(.bss COMMON .scommon);
        build/asm/libultra/os/setfpccsr.s.o(.bss COMMON .scommon);
        build/asm/libultra/os/setsr.s.o(.bss COMMON .scommon);
        build/asm/libultra/os/maptlbrdb.s.o(.bss COMMON .scommon);
        build/src/libultra/os/recvmesg.c.o(.bss COMMON .scommon);
        build/src/libultra/os/sendmesg.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_sdk1.bss.s.o(.bss COMMON .scommon);
        build/src/libultra/os/kdebugserver.c.o(.bss COMMON .scommon);
        build/src/libultra/os/seteventmesg.c.o(.bss COMMON .scommon);
        build/src/libultra/os/setthreadpri.c.o(.bss COMMON .scommon);
        build/src/libultra/os/settimer.c.o(.bss COMMON .scommon);
        build/src/libultra/os/startthread.c.o(.bss COMMON .scommon);
        build/src/libultra/os/stopthread.c.o(.bss COMMON .scommon);
        build/src/libultra/os/thread.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_sdk2.bss.s.o(.bss COMMON .scommon);
        build/src/libultra/os/timerintr.c.o(.bss COMMON .scommon);
        build/asm/libultra/os/setcompare.s.o(.bss COMMON .scommon);
        build/src/libultra/os/virtualtophysical.c.o(.bss COMMON .scommon);
        build/asm/libultra/os/probetlb.s.o(.bss COMMON .scommon);
        build/src/libaudio/drvrnew.c.o(.bss COMMON .scommon);
        build/src/libaudio/load.c.o(.bss COMMON .scommon);
        build/src/libaudio/auxbus.c.o(.bss COMMON .scommon);
        build/src/libaudio/env.c.o(.bss COMMON .scommon);
        build/src/libultra/debug/assert.c.o(.bss COMMON .scommon);
        build/src/libaudio/filter.c.o(.bss COMMON .scommon);
        build/src/libaudio/mainbus.c.o(.bss COMMON .scommon);
        build/src/libaudio/resample.c.o(.bss COMMON .scommon);
        build/src/libaudio/reverb.c.o(.bss COMMON .scommon);
        build/src/libaudio/save.c.o(.bss COMMON .scommon);
        build/src/libaudio/sl.c.o(.bss COMMON .scommon);
        build/src/libaudio/heapinit.c.o(.bss COMMON .scommon);
        build/src/libaudio/heapalloc.c.o(.bss COMMON .scommon);
        build/src/copy.c.o(.bss COMMON .scommon);
        build/src/libaudio/synthesizer.c.o(.bss COMMON .scommon);
        build/src/libaudio/synaddplayer.c.o(.bss COMMON .scommon);
        build/src/libaudio/synallocvoice.c.o(.bss COMMON .scommon);
        build/src/libaudio/synstopvoice.c.o(.bss COMMON .scommon);
        build/src/libaudio/synstartvoice.c.o(.bss COMMON .scommon);
        build/src/libaudio/synsetpitch.c.o(.bss COMMON .scommon);
        build/src/libaudio/synsetvol.c.o(.bss COMMON .scommon);
        build/src/libaudio/synsetfxmix.c.o(.bss COMMON .scommon);
        build/src/libaudio/synsetpan.c.o(.bss COMMON .scommon);
        build/src/libaudio/synallocfx.c.o(.bss COMMON .scommon);
        build/src/sp/color.c.o(.bss COMMON .scommon);
        build/src/sp/clearattribute.c.o(.bss COMMON .scommon);
        build/src/sp/spscale.c.o(.bss COMMON .scommon);
        build/src/sp/sprite.c.o(.bss COMMON .scommon);
        build/src/libultra/io/aigetlen.c.o(.bss COMMON .scommon);
        build/src/libultra/io/aisetfreq.c.o(.bss COMMON .scommon);
        build/src/libultra/io/aisetnextbuf.c.o(.bss COMMON .scommon);
        build/src/libultra/io/ai.c.o(.bss COMMON .scommon);
        build/src/libultra/io/sptask.c.o(.bss COMMON .scommon);
        build/src/libultra/io/sp.c.o(.bss COMMON .scommon);
        build/src/libultra/io/spsetstat.c.o(.bss COMMON .scommon);
        build/src/libultra/io/spsetpc.c.o(.bss COMMON .scommon);
        build/src/libultra/io/sprawdma.c.o(.bss COMMON .scommon);
        build/src/libultra/io/sptaskyield.c.o(.bss COMMON .scommon);
        build/src/libultra/io/sptaskyielded.c.o(.bss COMMON .scommon);
        build/src/libultra/io/spgetstat.c.o(.bss COMMON .scommon);
        build/src/libultra/io/vigetcurrframebuf.c.o(.bss COMMON .scommon);
        build/src/libultra/io/vi.c.o(.bss COMMON .scommon);
        build/src/libultra/io/vigetnextframebuf.c.o(.bss COMMON .scommon);
        build/src/libultra/io/vimgr.c.o(.bss COMMON .scommon);
        build/src/libultra/os/getthreadpri.c.o(.bss COMMON .scommon);
        build/src/libultra/io/vigetcurrcontext.c.o(.bss COMMON .scommon);
        build/src/libultra/io/visetevent.c.o(.bss COMMON .scommon);
        build/src/libultra/io/visetmode.c.o(.bss COMMON .scommon);
        build/src/libultra/io/visetspecial.c.o(.bss COMMON .scommon);
        build/src/libultra/io/visetyscale.c.o(.bss COMMON .scommon);
        build/src/libultra/io/viswapbuf.c.o(.bss COMMON .scommon);
        build/src/libultra/io/viswapcontext.c.o(.bss COMMON .scommon);
        build/src/libultra/io/viblack.c.o(.bss COMMON .scommon);
        build/src/libultra/io/sirawread.c.o(.bss COMMON .scommon);
        build/src/libultra/io/si.c.o(.bss COMMON .scommon);
        build/src/libultra/io/sirawwrite.c.o(.bss COMMON .scommon);
        build/src/libultra/io/contreaddata.c.o(.bss COMMON .scommon);
        build/src/libultra/io/sirawdma.c.o(.bss COMMON .scommon);
        build/src/libultra/io/siacs.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_hi.bss.s.o(.bss COMMON .scommon);
        build/src/libultra/io/controller.c.o(.bss COMMON .scommon);
        build/src/libultra/io/conteepprobe.c.o(.bss COMMON .scommon);
        build/src/libultra/io/conteepwrite.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_hi_ctl.bss.s.o(.bss COMMON .scommon);
        build/src/libultra/io/conteepread.c.o(.bss COMMON .scommon);
        build/src/libultra/io/conteeplongwrite.c.o(.bss COMMON .scommon);
        build/src/libultra/io/conteeplongread.c.o(.bss COMMON .scommon);
        build/src/libultra/io/pirawread.c.o(.bss COMMON .scommon);
        build/src/libultra/io/pimgr.c.o(.bss COMMON .scommon);
        build/src/libultra/io/pirawdma.c.o(.bss COMMON .scommon);
        build/src/libultra/io/epirawdma.c.o(.bss COMMON .scommon);
        build/src/libultra/io/epidma.c.o(.bss COMMON .scommon);
        build/src/libultra/os/jammesg.c.o(.bss COMMON .scommon);
        build/src/libultra/io/pigetcmdq.c.o(.bss COMMON .scommon);
        build/src/libultra/io/cartrominit.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_hi2.bss.s.o(.bss COMMON .scommon);
        build/src/libultra/io/leodiskinit.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_hi2b.bss.s.o(.bss COMMON .scommon);
        build/src/libultra/io/leointerrupt.c.o(.bss COMMON .scommon);
        build/src/libultra/io/driverominit.c.o(.bss COMMON .scommon);
        build/src/libultra/io/devmgr.c.o(.bss COMMON .scommon);
        build/src/libultra/os/resetglobalintmask.c.o(.bss COMMON .scommon);
        build/src/libultra/os/setglobalintmask.c.o(.bss COMMON .scommon);
        build/src/libultra/os/yieldthread.c.o(.bss COMMON .scommon);
        build/src/libultra/io/epirawread.c.o(.bss COMMON .scommon);
        build/src/libultra/io/epirawwrite.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_hi3.bss.s.o(.bss COMMON .scommon);
        build/src/libultra/io/piacs.c.o(.bss COMMON .scommon);
        build/src/libultra/io/pidma.c.o(.bss COMMON .scommon);
        build/asm/libultra/libc/bcopy.s.o(.bss COMMON .scommon);
        build/asm/libultra/libc/bzero.s.o(.bss COMMON .scommon);
        build/src/libultra/libc/string.c.o(.bss COMMON .scommon);
        build/src/libultra/libc/sprintf.c.o(.bss COMMON .scommon);
        build/src/libultra/libc/xprintf.c.o(.bss COMMON .scommon);
        build/src/libultra/libc/xlitob.c.o(.bss COMMON .scommon);
        build/src/libultra/libc/ldiv.c.o(.bss COMMON .scommon);
        build/src/libultra/libc/xldtob.c.o(.bss COMMON .scommon);
        build/src/libgcc/divdi3.c.o(.bss COMMON .scommon);
        build/src/libgcc/udivdi3.c.o(.bss COMMON .scommon);
        build/src/libgcc/udivmoddi4.c.o(.bss COMMON .scommon);
        build/src/libgcc/umoddi3.c.o(.bss COMMON .scommon);
        build/asm/data/main_bss_hi4.bss.s.o(.bss COMMON .scommon);
        main_BSS_END = .;
        main_BSS_SIZE = ABSOLUTE(main_BSS_END - main_BSS_START);
    }
    __romPos += SIZEOF(.main);
    __romPos = ALIGN(__romPos, 16);
    main_ROM_END = __romPos;
    main_VRAM_END = .;

    /* ---- assets: ROM 0xF6680 to the end ----------------------------- */
    /* One object, build/assets.o, packed from the extracted asset files
     * (Makefile, "the asset region"). The code reaches it through PI DMA by
     * ROM address, through the names build/assets_syms.ld assigns, so its
     * vram (it simply follows .bss) means nothing. */
    assets_ROM_START = __romPos;
    assets_VRAM = ADDR(.assets);
    .assets : AT(assets_ROM_START) SUBALIGN(16)
    {
        FILL(0x00000000);
        assets_DATA_START = .;
        build/assets.o(.data);
        assets_DATA_END = .;
        assets_DATA_SIZE = ABSOLUTE(assets_DATA_END - assets_DATA_START);
    }
    __romPos += SIZEOF(.assets);
    assets_ROM_END = __romPos;
    assets_VRAM_END = .;

    /DISCARD/ :
    {
        *(*);
    }
}
