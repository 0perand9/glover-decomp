/*
 * Glover (USA): the whole cartridge, in ROM order.
 *
 * This is the link. `make` hands it to ld as it stands: nothing generates it
 * and nothing rewrites it. Every object file named in it is an input (ld
 * opens a file an input statement names; the Makefile builds the same list),
 * and a section it does not name is discarded.
 *
 * The libraries are archives (notes/LIBRARIES.md), given to ld after this
 * script, and their objects are named here as archive members:
 * `build/lib/libgcc.a:udivdi3.o(.text)`. Such a statement opens nothing; it
 * places the sections of a member the link loaded, and ld loads a member
 * because something references it, as in any link against a library.
 *
 *   ROM       VRAM        size      segment
 *   000000    -              0x40   header     the cartridge header (src/header.s)
 *   000040    -             0xFC0   boot       IPL3, the CIC-6102 boot code (extracted)
 *   001000    80100000       0x40   entry      crt0 (src/entry.s)
 *   001040    80100040     0xC8E0   main       .rodata
 *   00D920    8010C920    0xC78B0              .text
 *   0D51D0    801D41D0    0x214B0              .data
 *   -         801F5680    0xBB690              .bss (not in the ROM)
 *   0F6680    -          0x709980   assets     packed from the extracted files
 *   800000                          end        (objcopy --pad-to; 8 MiB)
 *
 * Inside main each list runs in the original link's object order, which is
 * not quite the same in every section: data-only objects (the tables of
 * acostab.c, atantab.c, libsn's memmap.c, sfxdata.c, messages.c)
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
 *                     zeros (src/linker_debris.s), one section per piece,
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
 *   bss_unowned       the .bss ranges whose variables the C does not define
 *                     yet (still `extern` there), reserved by name in
 *                     src/bss_unowned.s, one section per range, placed
 *                     behind the object each follows and checked like the
 *                     debris. .bss is not in the ROM; these keep every
 *                     variable at its address.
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
        build/src/entry.s.o(.text);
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
        . = ALIGN(16); build/lib/libsn.a:libsn.o(.rodata);
        . = ALIGN(16); build/lib/libsn.a:memmap.o(.rodata);
        . = ALIGN(16); build/src/game/menu.c.o(.rodata);
        . = ALIGN(16); build/src/game/slotsel.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.801003FC);
        . = ALIGN(16); build/src/game/title.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.801005F8);
        . = ALIGN(16); build/src/game/records.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80100838);
        . = ALIGN(16); build/src/game/options.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80100A6C);
        . = ALIGN(16); build/src/game/namescr.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80100C24);
        . = ALIGN(16); build/src/game/levplat.c.o(.rodata);
        . = ALIGN(16); build/src/game/game.c.o(.rodata);
        . = ALIGN(16); build/src/game/cameo.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80101998);
        . = ALIGN(16); build/src/game/lzss.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.801019C4);
        . = ALIGN(16); build/src/game/levelcode.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80101F63);
        . = ALIGN(16); build/src/game/audioinit.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80101F94);
        . = ALIGN(16); build/src/game/savegame.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80101FC9);
        . = ALIGN(16); build/src/game/messages.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80105902);
        . = ALIGN(16); build/src/game/anim.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80105938);
        . = ALIGN(16); build/src/game/input.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80105B9C);
        . = ALIGN(16); build/src/game/crc.c.o(.rodata);
        . = ALIGN(16); build/src/game/main.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80105D54);
        . = ALIGN(16); build/src/game/jalloc.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80105F44);
        . = ALIGN(16); build/src/game/draw.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.801060E4);
        . = ALIGN(16); build/src/game/text.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80106151);
        . = ALIGN(16); build/src/game/maths.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80106434);
        . = ALIGN(16); build/src/game/screen.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.801065F4);
        . = ALIGN(16); build/src/game/texbank.c.o(.rodata);
        . = ALIGN(16); build/src/game/objbank.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80106E9B);
        . = ALIGN(16); build/src/game/collide.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.801071B4);
        . = ALIGN(16); build/src/game/actor.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.80107498);
        . = ALIGN(16); build/src/game/camera.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010770C);
        . = ALIGN(16); build/src/game/player.c.o(.rodata);
        . = ALIGN(16); build/src/game/sound.c.o(.rodata);
        . = ALIGN(16); build/src/game/platform.c.o(.rodata);
        . = ALIGN(16); build/src/game/sched.c.o(.rodata);
        . = ALIGN(16); build/src/game/prof.c.o(.rodata);
        . = ALIGN(16); build/src/game/debug.c.o(.rodata);
        . = ALIGN(16); build/src/game/landload.c.o(.rodata);
        . = ALIGN(16); build/src/game/light.c.o(.rodata);
        . = ALIGN(16); build/src/game/wind.c.o(.rodata);
        . = ALIGN(16); build/src/game/collect.c.o(.rodata);
        . = ALIGN(16); build/src/game/spike.c.o(.rodata);
        . = ALIGN(16); build/src/game/puzzle.c.o(.rodata);
        . = ALIGN(16); build/src/game/nme.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010A47C);
        . = ALIGN(16); build/src/game/nmeai.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010A82C);
        . = ALIGN(16); build/src/game/nmetype.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010B0DC);
        . = ALIGN(16); build/src/game/shadow.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010B1F4);
        . = ALIGN(16); build/src/game/bullet.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010B568);
        . = ALIGN(16); build/src/game/ball.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010BAB4);
        . = ALIGN(16); build/src/game/water.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010BCBC);
        . = ALIGN(16); build/src/game/particle.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010BDA8);
        . = ALIGN(16); build/src/game/worldobj.c.o(.rodata);
        . = ALIGN(16); build/src/game/cheat.c.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010C064);
        . = ALIGN(16); build/lib/libgcc.a:udivmoddi4.o(.rodata);
        . = ALIGN(16); build/lib/libgcc.a:umoddi3.o(.rodata);
        . = ALIGN(16); build/lib/libaudiodrv.a:sequencer.o(.rodata);
        . = ALIGN(16); build/lib/libaudiodrv.a:audiomgr.o(.rodata);
        . = ALIGN(16); build/lib/libaudiodrv.a:synth.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sqrtf.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:cosf.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:libm_vals.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:lookat.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:lookathil.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:mtxutil.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:mtxcatf.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:mtxcatl.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:perspective.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:rotate.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:normalize.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:scale.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sinf.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:translate.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:usprite.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:getcount.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:invaldcache.o(.rodata);
        . = ALIGN(16); build/lib/libultra/src/os/parameters.s.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:setintmask.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:writebackdcache.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:writebackdcacheall.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:createmesgqueue.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:createthread.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:exceptasm.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:interrupt.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:destroythread.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:gettime.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:initialize.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:getsr.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:invalicache.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:setfpccsr.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:setsr.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:maptlbrdb.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:recvmesg.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sendmesg.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:seteventmesg.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:setthreadpri.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:settimer.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:startthread.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:stopthread.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:thread.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:timerintr.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:setcompare.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:virtualtophysical.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:probetlb.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:drvrnew.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:load.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:auxbus.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:env.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:assert.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:filter.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:mainbus.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:resample.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:reverb.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:save.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010C61B);
        . = ALIGN(16); build/lib/libultra_d.a:sl.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:heapinit.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:heapalloc.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:copy.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:synthesizer.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:synaddplayer.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:synallocvoice.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:synstopvoice.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:synstartvoice.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:synsetpitch.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:synsetvol.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:synsetfxmix.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:synsetpan.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:synallocfx.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:color.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:clearattribute.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:spscale.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sprite.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:aigetlen.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:aisetfreq.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:aisetnextbuf.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:ai.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sptask.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sp.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:spsetstat.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:spsetpc.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sprawdma.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sptaskyield.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sptaskyielded.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:spgetstat.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:vigetcurrframebuf.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:vi.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:vigetnextframebuf.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:vimgr.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:getthreadpri.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:vigetcurrcontext.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:visetevent.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:visetmode.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:visetspecial.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:visetyscale.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:viswapbuf.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:viswapcontext.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:viblack.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sirawread.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:si.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sirawwrite.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010C6C1);
        . = ALIGN(16); build/lib/libultra_d.a:contreaddata.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sirawdma.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:siacs.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:controller.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:conteepprobe.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:conteepwrite.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:conteepread.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:conteeplongwrite.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:conteeplongread.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:pirawread.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:pimgr.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:pirawdma.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:epirawdma.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:epidma.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:jammesg.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:pigetcmdq.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:cartrominit.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:leodiskinit.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:leointerrupt.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:driverominit.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:devmgr.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:resetglobalintmask.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:setglobalintmask.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:yieldthread.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:epirawread.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010C721);
        . = ALIGN(16); build/lib/libultra_d.a:epirawwrite.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:piacs.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:pidma.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:bcopy.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:bzero.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:string.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:sprintf.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:xprintf.o(.rodata);
                       build/src/linker_debris.s.o(.debris.8010C8A8);
        . = ALIGN(16); build/lib/libultra_d.a:xlitob.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:ldiv.o(.rodata);
        . = ALIGN(16); build/lib/libultra_d.a:xldtob.o(.rodata);
        . = ALIGN(16); build/lib/libgcc.a:divdi3.o(.rodata);
        . = ALIGN(16); build/lib/libgcc.a:udivdi3.o(.rodata);
        main_RODATA_END = .;
        main_RODATA_SIZE = ABSOLUTE(main_RODATA_END - main_RODATA_START);

        /* .text */
        main_TEXT_START = .;

        /* SN's PC file-server client, then SN's hand-written exception code */
        . = ALIGN(16); build/lib/libsn.a:libsn.o(.text);
        . = ALIGN(16); build/lib/libsn.a:exception.o(.text);

        /* the game's code (rspboot is linked in among it) */
        . = ALIGN(16); build/src/game/menu.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80110518);
        . = ALIGN(16); build/src/game/slotsel.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8011282C);
        . = ALIGN(16); build/src/game/title.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80114738);
        . = ALIGN(16); build/src/game/records.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80117018);
        . = ALIGN(16); build/src/game/options.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80118B68);
        . = ALIGN(16); build/src/game/namescr.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8011AB24);
        . = ALIGN(16); build/src/game/levplat.c.o(.text);
        . = ALIGN(16); build/lib/ucode/rspboot.o(.text);
        . = ALIGN(16); build/src/game/game.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8012ACB8);
        . = ALIGN(16); build/src/game/cameo.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8012C2A8);
        . = ALIGN(16); build/src/game/lzss.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8012C5D8);
        . = ALIGN(16); build/src/game/levelcode.c.o(.text);
                       build/src/linker_debris.s.o(.debris.801326E4);
        . = ALIGN(16); build/src/game/audioinit.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80132934);
        . = ALIGN(16); build/src/game/savegame.c.o(.text);
                       build/src/linker_debris.s.o(.debris.801338F8);
        . = ALIGN(16); build/src/game/anim.c.o(.text);
        . = ALIGN(16); build/src/game/input.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80139C34);
        . = ALIGN(16); build/src/game/crc.c.o(.text);
        . = ALIGN(16); build/src/game/main.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8013FBB8);
        . = ALIGN(16); build/src/game/jalloc.c.o(.text);
                       build/src/linker_debris.s.o(.debris.801425C8);
        . = ALIGN(16); build/src/game/draw.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80145674);
        . = ALIGN(16); build/src/game/text.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80146FF4);
        . = ALIGN(16); build/src/game/maths.c.o(.text);
        . = ALIGN(16); build/src/game/screen.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8014F3F4);
        . = ALIGN(16); build/src/game/texbank.c.o(.text);
        . = ALIGN(16); build/src/game/objbank.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80155B84);
        . = ALIGN(16); build/src/game/collide.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8015C34C);
        . = ALIGN(16); build/src/game/actor.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80162BD4);
        . = ALIGN(16); build/src/game/camera.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80165338);
        . = ALIGN(16); build/src/game/player.c.o(.text);
                       build/src/linker_debris.s.o(.debris.801779BC);
        . = ALIGN(16); build/src/game/sound.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80179808);
        . = ALIGN(16); build/src/game/platform.c.o(.text);
        . = ALIGN(16); build/src/game/sched.c.o(.text);
                       build/src/linker_debris.s.o(.debris.801802D8);
        . = ALIGN(16); build/src/game/prof.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80180A7C);
        . = ALIGN(16); build/src/game/debug.c.o(.text);
        . = ALIGN(16); build/src/game/landload.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80188F88);
        . = ALIGN(16); build/src/game/light.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8018A9C8);
        . = ALIGN(16); build/src/game/wind.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8018B30C);
        . = ALIGN(16); build/src/game/collect.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8018E37C);
        . = ALIGN(16); build/src/game/spike.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8018E658);
        . = ALIGN(16); build/src/game/puzzle.c.o(.text);
                       build/src/linker_debris.s.o(.debris.80191114);
        . = ALIGN(16); build/src/game/nme.c.o(.text);
        . = ALIGN(16); build/src/game/nmeai.c.o(.text);
                       build/src/linker_debris.s.o(.debris.8019A988);
        . = ALIGN(16); build/src/game/nmetype.c.o(.text);
                       build/src/linker_debris.s.o(.debris.801A6814);
        . = ALIGN(16); build/src/game/shadow.c.o(.text);
                       build/src/linker_debris.s.o(.debris.801A8E28);
        . = ALIGN(16); build/src/game/bullet.c.o(.text);
                       build/src/linker_debris.s.o(.debris.801AE508);
        . = ALIGN(16); build/src/game/ball.c.o(.text);
        . = ALIGN(16); build/src/game/water.c.o(.text);
                       build/src/linker_debris.s.o(.debris.801B6364);
        . = ALIGN(16); build/src/game/particle.c.o(.text);
                       build/src/linker_debris.s.o(.debris.801B7B34);
        . = ALIGN(16); build/src/game/worldobj.c.o(.text);
                       build/src/linker_debris.s.o(.debris.801BB704);
        . = ALIGN(16); build/src/game/cheat.c.o(.text);

        /* RSP microcode: graphics, sprite, audio (armips, lib/ucode/) */
        . = ALIGN(16); build/lib/ucode/gspF3DEX_fifo.o(.text);
        . = ALIGN(16); build/lib/ucode/gspSprite2D.o(.text);
        . = ALIGN(16); build/lib/ucode/aspMain.o(.text);

        /* the audio sequencer, manager and synth setup (IDO 7.1) */
        . = ALIGN(16); build/lib/libaudiodrv.a:sequencer.o(.text);
        . = ALIGN(16); build/lib/libaudiodrv.a:audiomgr.o(.text);
        . = ALIGN(16); build/lib/libaudiodrv.a:synth.o(.text);

        /* libultra: gu */
        . = ALIGN(16); build/lib/libultra_d.a:sqrtf.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:cosf.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:lookat.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:lookathil.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:mtxutil.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:mtxcatf.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:mtxcatl.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:perspective.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:rotate.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:normalize.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:scale.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sinf.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:translate.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:usprite.o(.text);

        /* libultra: os */
        . = ALIGN(16); build/lib/libultra_d.a:getcount.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:invaldcache.o(.text);
        /* parameters.o is named as a file, not as a libultra_d.a member:
         * here it holds only its 0x60 bytes of padding and defines no symbol
         * (the boot-area globals the SDK's parameters.s defines are
         * assignments in hardcoded_syms.txt), so nothing references it and
         * ld would not load it from the archive (notes/LIBRARIES.md). */
        . = ALIGN(16); build/lib/libultra/src/os/parameters.s.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:setintmask.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:writebackdcache.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:writebackdcacheall.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:createmesgqueue.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:createthread.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:exceptasm.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:interrupt.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:destroythread.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:gettime.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:initialize.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:getsr.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:invalicache.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:setfpccsr.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:setsr.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:maptlbrdb.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:recvmesg.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sendmesg.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:seteventmesg.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:setthreadpri.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:settimer.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:startthread.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:stopthread.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:thread.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:timerintr.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:setcompare.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:virtualtophysical.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:probetlb.o(.text);

        /* libaudio (with the assert handler among it) */
        . = ALIGN(16); build/lib/libultra_d.a:drvrnew.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:load.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:auxbus.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:env.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:assert.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:filter.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:mainbus.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:resample.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:reverb.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:save.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sl.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:heapinit.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:heapalloc.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:copy.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:synthesizer.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:synaddplayer.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:synallocvoice.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:synstopvoice.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:synstartvoice.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:synsetpitch.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:synsetvol.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:synsetfxmix.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:synsetpan.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:synallocfx.o(.text);

        /* the sprite library */
        . = ALIGN(16); build/lib/libultra_d.a:color.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:clearattribute.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:spscale.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sprite.o(.text);

        /* libultra: io */
        . = ALIGN(16); build/lib/libultra_d.a:aigetlen.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:aisetfreq.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:aisetnextbuf.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:ai.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sptask.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sp.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:spsetstat.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:spsetpc.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sprawdma.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sptaskyield.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sptaskyielded.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:spgetstat.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:vigetcurrframebuf.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:vi.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:vigetnextframebuf.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:vimgr.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:getthreadpri.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:vigetcurrcontext.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:visetevent.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:visetmode.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:visetspecial.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:visetyscale.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:viswapbuf.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:viswapcontext.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:viblack.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sirawread.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:si.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sirawwrite.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:contreaddata.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sirawdma.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:siacs.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:controller.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:conteepprobe.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:conteepwrite.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:conteepread.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:conteeplongwrite.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:conteeplongread.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:pirawread.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:pimgr.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:pirawdma.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:epirawdma.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:epidma.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:jammesg.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:pigetcmdq.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:cartrominit.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:leodiskinit.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:leointerrupt.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:driverominit.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:devmgr.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:resetglobalintmask.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:setglobalintmask.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:yieldthread.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:epirawread.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:epirawwrite.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:piacs.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:pidma.o(.text);

        /* libultra: libc */
        . = ALIGN(16); build/lib/libultra_d.a:bcopy.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:bzero.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:string.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:sprintf.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:xprintf.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:xlitob.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:ldiv.o(.text);
        . = ALIGN(16); build/lib/libultra_d.a:xldtob.o(.text);

        /* libgcc: 64-bit division */
        . = ALIGN(16); build/lib/libgcc.a:divdi3.o(.text);
                       build/src/linker_debris.s.o(.debris.801D3B38);
        . = ALIGN(16); build/lib/libgcc.a:udivdi3.o(.text);
        . = ALIGN(16); build/lib/libgcc.a:udivmoddi4.o(.text);
                       build/src/linker_debris.s.o(.debris.801D419C);
        . = ALIGN(16); build/lib/libgcc.a:umoddi3.o(.text);
                       build/src/linker_debris.s.o(.debris.801D41CC);
        main_TEXT_END = .;
        main_TEXT_SIZE = ABSOLUTE(main_TEXT_END - main_TEXT_START);

        /* .data, in the order of .text again, with the data-only objects'
         * tables where their bytes are. */
        main_DATA_START = .;
        . = ALIGN(16); build/lib/libsn.a:libsn.o(.data);
        . = ALIGN(16); build/src/game/acostab.c.o(.data);
        . = ALIGN(16); build/src/game/atantab.c.o(.data);
        . = ALIGN(16); build/lib/libsn.a:memmap.o(.data);
        . = ALIGN(16); build/src/game/menu.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801E659C);
        . = ALIGN(16); build/src/game/slotsel.c.o(.data);
                       build/src/linker_debris.s.o(.unowned.801E65BC);
        . = ALIGN(16); build/src/game/title.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801E662D);
        . = ALIGN(16); build/src/game/records.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801E66A4);
        . = ALIGN(16); build/src/game/options.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801E66BC);
        . = ALIGN(16); build/src/game/namescr.c.o(.data);
        . = ALIGN(16); build/src/game/levplat.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801E6784);
        . = ALIGN(16); build/src/game/game.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801E76A6);
        . = ALIGN(16); build/src/game/cameo.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801E76B4);
        . = ALIGN(16); build/src/game/lzss.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801E76C8);
        . = ALIGN(16); build/src/game/levelcode.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801E774C);
        . = ALIGN(16); build/src/game/audioinit.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801E7754);
        . = ALIGN(16); build/src/game/sfxdata.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EA9D4);
        . = ALIGN(16); build/src/game/savegame.c.o(.data);
        . = ALIGN(16); build/src/game/anim.c.o(.data);
        . = ALIGN(16); build/src/game/messages.c.o(.data);
        . = ALIGN(16); build/src/game/input.c.o(.data);
        . = ALIGN(16); build/src/game/crc.c.o(.data);
        . = ALIGN(16); build/src/game/main.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EC7FC);
        . = ALIGN(16); build/src/game/jalloc.c.o(.data);
        . = ALIGN(16); build/src/game/draw.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EC8F4);
        . = ALIGN(16); build/src/game/text.c.o(.data);
        . = ALIGN(16); build/src/game/maths.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801ED3F4);
        . = ALIGN(16); build/src/game/screen.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801ED66C);
        . = ALIGN(16); build/src/game/texbank.c.o(.data);
        . = ALIGN(16); build/src/game/objbank.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801ED674);
        . = ALIGN(16); build/src/game/collide.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801ED8E4);
        . = ALIGN(16); build/src/game/actor.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EEB6C);
        . = ALIGN(16); build/src/game/camera.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EEBCA);
        . = ALIGN(16); build/src/game/player.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EF47C);
        . = ALIGN(16); build/src/game/sound.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EFC74);
        . = ALIGN(16); build/src/game/platform.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EFC88);
        . = ALIGN(16); build/src/game/sched.c.o(.data);
        . = ALIGN(16); build/src/game/prof.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EFCA1);
        . = ALIGN(16); build/src/game/debug.c.o(.data);
        . = ALIGN(16); build/src/game/landload.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EFD46);
        . = ALIGN(16); build/src/game/light.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EFD54);
        . = ALIGN(16); build/src/game/wind.c.o(.data);
        . = ALIGN(16); build/src/game/collect.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EFDBA);
        . = ALIGN(16); build/src/game/spike.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801EFDC4);
        . = ALIGN(16); build/src/game/puzzle.c.o(.data);
        . = ALIGN(16); build/src/game/nme.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801F01A4);
        . = ALIGN(16); build/src/game/nmeai.c.o(.data);
        . = ALIGN(16); build/src/game/nmetype.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801F022E);
        . = ALIGN(16); build/src/game/shadow.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801F027A);
        . = ALIGN(16); build/src/game/bullet.c.o(.data);
                       build/src/linker_debris.s.o(.unowned.801F1A88);
                       build/src/linker_debris.s.o(.debris.801F1A8C);
        . = ALIGN(16); build/src/game/ball.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801F1AF8);
        . = ALIGN(16); build/src/game/water.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801F1B18);
        . = ALIGN(16); build/src/game/particle.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801F20E4);
        . = ALIGN(16); build/src/game/worldobj.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801F2181);
        . = ALIGN(16); build/src/game/cheat.c.o(.data);
                       build/src/linker_debris.s.o(.debris.801F263C);
        . = ALIGN(16); build/lib/ucode/gspF3DEX_fifo.o(.data);
        . = ALIGN(16); build/lib/ucode/gspSprite2D.o(.data);
                       build/src/linker_debris.s.o(.unowned.801F3640);
        . = ALIGN(16); build/lib/ucode/aspMain.o(.data);
        . = ALIGN(16); build/lib/libaudiodrv.a:sequencer.o(.data);
        . = ALIGN(16); build/lib/libaudiodrv.a:audiomgr.o(.data);
        . = ALIGN(16); build/lib/libaudiodrv.a:synth.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sqrtf.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:cosf.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:lookat.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:lookathil.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:mtxutil.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:mtxcatf.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:mtxcatl.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:perspective.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:rotate.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:normalize.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:scale.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sinf.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:translate.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:usprite.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:getcount.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:invaldcache.o(.data);
        . = ALIGN(16); build/lib/libultra/src/os/parameters.s.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:setintmask.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:writebackdcache.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:writebackdcacheall.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:createmesgqueue.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:createthread.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:exceptasm.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:interrupt.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:destroythread.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:gettime.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:initialize.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:getsr.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:invalicache.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:setfpccsr.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:setsr.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:maptlbrdb.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:recvmesg.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sendmesg.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:seteventmesg.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:setthreadpri.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:settimer.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:startthread.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:stopthread.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:thread.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:timerintr.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:setcompare.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:virtualtophysical.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:probetlb.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:drvrnew.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:load.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:auxbus.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:env.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:assert.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:filter.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:mainbus.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:resample.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:reverb.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:save.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sl.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:heapinit.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:heapalloc.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:copy.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:synthesizer.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:synaddplayer.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:synallocvoice.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:synstopvoice.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:synstartvoice.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:synsetpitch.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:synsetvol.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:synsetfxmix.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:synsetpan.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:synallocfx.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:color.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:clearattribute.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:spscale.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sprite.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:aigetlen.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:aisetfreq.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:aisetnextbuf.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:ai.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sptask.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sp.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:spsetstat.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:spsetpc.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sprawdma.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sptaskyield.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sptaskyielded.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:spgetstat.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:vigetcurrframebuf.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:vi.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:vigetnextframebuf.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:vimgr.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:getthreadpri.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:vigetcurrcontext.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:visetevent.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:visetmode.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:visetspecial.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:visetyscale.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:viswapbuf.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:viswapcontext.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:viblack.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sirawread.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:si.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sirawwrite.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:contreaddata.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sirawdma.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:vitbl.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:siacs.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:controller.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:conteepprobe.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:conteepwrite.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:conteepread.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:conteeplongwrite.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:conteeplongread.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:pirawread.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:vimodentsclan1.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:vimodepallan1.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:vimodempallan1.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:pimgr.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:pirawdma.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:epirawdma.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:epidma.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:jammesg.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:pigetcmdq.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:cartrominit.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:leodiskinit.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:leointerrupt.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:driverominit.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:devmgr.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:resetglobalintmask.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:setglobalintmask.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:yieldthread.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:epirawread.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:epirawwrite.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:piacs.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:pidma.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:bcopy.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:bzero.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:string.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:sprintf.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:xprintf.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:xlitob.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:ldiv.o(.data);
        . = ALIGN(16); build/lib/libultra_d.a:xldtob.o(.data);
        . = ALIGN(16); build/lib/libgcc.a:divdi3.o(.data);
        . = ALIGN(16); build/lib/libgcc.a:udivdi3.o(.data);
        . = ALIGN(16); build/lib/libgcc.a:udivmoddi4.o(.data);
        . = ALIGN(16); build/lib/libgcc.a:umoddi3.o(.data);
        main_DATA_END = .;
        main_DATA_SIZE = ABSOLUTE(main_DATA_END - main_DATA_START);
    }
    /* .bss: not in the ROM. entry zeroes [main_BSS_START, main_BSS_END). */
    main_bss_VRAM = ADDR(.main_bss);
    .main_bss (NOLOAD) : SUBALIGN(1)
    {
        FILL(0x00000000);
        main_BSS_START = .;
        build/lib/libsn.a:libsn.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801F5680);
        build/src/game/menu.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801F652C);
        build/src/game/slotsel.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801F6866);
        build/src/game/title.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801F6C8C);
        build/src/game/records.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801F6DB4);
        build/src/game/options.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801F7D2C);
        build/src/game/namescr.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801F7D38);
        build/src/game/levplat.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801F7D8C);
        build/src/game/game.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801F95BC);
        build/src/game/cameo.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801F968C);
        build/src/game/lzss.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801FA692);
        build/src/game/levelcode.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801FA93C);
        build/src/game/audioinit.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801FA988);
        build/src/game/savegame.c.o(.bss COMMON .scommon);
        build/src/game/anim.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801FA9D8);
        build/src/game/input.c.o(.bss COMMON .scommon);
        build/src/game/crc.c.o(.bss COMMON .scommon);
        build/src/game/main.c.o(.bss COMMON .scommon);
        build/src/game/jalloc.c.o(.bss COMMON .scommon);
        build/src/game/draw.c.o(.bss COMMON .scommon);
        build/src/game/text.c.o(.bss COMMON .scommon);
        build/src/game/maths.c.o(.bss COMMON .scommon);
        build/src/game/screen.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.801FB298);
        build/src/game/texbank.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8028F818);
        build/src/game/objbank.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8028F878);
        build/src/game/collide.c.o(.bss COMMON .scommon);
        build/src/game/actor.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8028F8D4);
        build/src/game/camera.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8028FB9C);
        build/src/game/player.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.802903BC);
        build/src/game/sound.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8029042C);
        build/src/game/platform.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.80290654);
        build/src/game/sched.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.80296C30);
        build/src/game/prof.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.802978E0);
        build/src/game/debug.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.80297BF4);
        build/src/game/landload.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.80297C24);
        build/src/game/light.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.80299208);
        build/src/game/wind.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.80299250);
        build/src/game/collect.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8029947C);
        build/src/game/spike.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.80299498);
        build/src/game/puzzle.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.80299698);
        build/src/game/nme.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8029F0E8);
        build/src/game/nmeai.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8029F104);
        build/src/game/nmetype.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8029F164);
        build/src/game/shadow.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8029F204);
        build/src/game/bullet.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8029F398);
        build/src/game/ball.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8029FA64);
        build/src/game/water.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.8029FA74);
        build/src/game/particle.c.o(.bss COMMON .scommon);
        build/src/game/worldobj.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.802AAFEC);
        build/src/game/cheat.c.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.802AB009);
        build/lib/libaudiodrv.a:sequencer.o(.bss COMMON .scommon);
        build/lib/libaudiodrv.a:audiomgr.o(.bss COMMON .scommon);
        build/lib/libaudiodrv.a:synth.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sqrtf.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:cosf.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:lookat.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:lookathil.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:mtxutil.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:mtxcatf.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:mtxcatl.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:perspective.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:rotate.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:normalize.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:scale.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sinf.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:translate.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:usprite.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:getcount.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:invaldcache.o(.bss COMMON .scommon);
        build/lib/libultra/src/os/parameters.s.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:setintmask.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:writebackdcache.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:writebackdcacheall.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:createmesgqueue.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:createthread.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:exceptasm.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:interrupt.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:destroythread.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:gettime.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:initialize.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:getsr.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:invalicache.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:setfpccsr.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:setsr.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:maptlbrdb.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:recvmesg.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sendmesg.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.802AD3A4);
        build/lib/libultra_d.a:kdebugserver.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:seteventmesg.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:setthreadpri.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:settimer.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:startthread.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:stopthread.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:thread.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.802AD5D8);
        build/lib/libultra_d.a:timerintr.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:setcompare.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:virtualtophysical.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:probetlb.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:drvrnew.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:load.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:auxbus.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:env.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:assert.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:filter.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:mainbus.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:resample.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:reverb.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:save.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sl.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:heapinit.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:heapalloc.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:copy.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:synthesizer.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:synaddplayer.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:synallocvoice.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:synstopvoice.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:synstartvoice.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:synsetpitch.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:synsetvol.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:synsetfxmix.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:synsetpan.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:synallocfx.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:color.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:clearattribute.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:spscale.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sprite.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:aigetlen.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:aisetfreq.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:aisetnextbuf.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:ai.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sptask.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sp.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:spsetstat.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:spsetpc.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sprawdma.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sptaskyield.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sptaskyielded.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:spgetstat.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:vigetcurrframebuf.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:vi.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:vigetnextframebuf.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:vimgr.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:getthreadpri.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:vigetcurrcontext.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:visetevent.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:visetmode.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:visetspecial.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:visetyscale.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:viswapbuf.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:viswapcontext.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:viblack.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sirawread.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:si.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sirawwrite.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:contreaddata.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sirawdma.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:siacs.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.802AE8B8);
        build/lib/libultra_d.a:controller.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:conteepprobe.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:conteepwrite.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.802AE941);
        build/lib/libultra_d.a:conteepread.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:conteeplongwrite.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:conteeplongread.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:pirawread.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:pimgr.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:pirawdma.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:epirawdma.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:epidma.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:jammesg.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:pigetcmdq.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:cartrominit.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.802AFBD4);
        build/lib/libultra_d.a:leodiskinit.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.802AFC58);
        build/lib/libultra_d.a:leointerrupt.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:driverominit.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:devmgr.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:resetglobalintmask.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:setglobalintmask.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:yieldthread.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:epirawread.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:epirawwrite.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.802B0CD4);
        build/lib/libultra_d.a:piacs.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:pidma.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:bcopy.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:bzero.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:string.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:sprintf.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:xprintf.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:xlitob.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:ldiv.o(.bss COMMON .scommon);
        build/lib/libultra_d.a:xldtob.o(.bss COMMON .scommon);
        build/lib/libgcc.a:divdi3.o(.bss COMMON .scommon);
        build/lib/libgcc.a:udivdi3.o(.bss COMMON .scommon);
        build/lib/libgcc.a:udivmoddi4.o(.bss COMMON .scommon);
        build/lib/libgcc.a:umoddi3.o(.bss COMMON .scommon);
        build/src/bss_unowned.s.o(.bss.802B0D08);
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
