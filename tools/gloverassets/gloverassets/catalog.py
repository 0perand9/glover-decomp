"""Where every file in the asset region is, and what it is.

The ROM has no file table. Every asset is reached through a hard-coded PI
address in the code (D_B0xxxxxx = 0xB0000000 + ROM offset), so this table IS
the index, transcribed from the loaders:

  texture banks  func_8014F510's switch   src/code_8014F400.c   "TexBank"
  object banks   func_80150EA4's switch   src/code_80150110.c   "ObjBank"
  landscapes     func_80152498            src/code_80150110.c   "LandData"
  input demos    func_801526C4            src/code_80150110.c   "RecKey"
  audio banks    func_801326F0            src/code_801326F0.c
  songs          func_80177A14's switch   src/code_801779C0.c

The id in each row is the case label the game selects the file by, and the
name is the string the loader prints (song switches print none).
"""

REGION_START = 0x0F6680   # the "assets" bin segment in glover.yaml
REGION_END = 0x800000     # end of the cartridge image

# The region opens with 0x100 bytes no code references: linker debris (two
# "$Revision:" pairs per record, SN seam records) left behind the last .data.
DEBRIS = (0x0F6680, 0x0F6780)

# (rom start, rom end, kind, id, name). Each end is the next file's start,
# which is what the loaders pass as the end of the DMA.
BANKS = [
    (0x0F6780, 0x115240, 'texbank' ,  0, '00_TITLE_TEX_BANK'),
    (0x115240, 0x1266C0, 'texbank' ,  2, '02_GENERIC_TEX_BANK'),
    (0x1266C0, 0x1373C0, 'texbank' ,  3, '03_ATLANTIS_TEX_BANK'),
    (0x1373C0, 0x143B00, 'texbank' ,  4, '04_CARNIVAL_TEX_BANK'),
    (0x143B00, 0x157A80, 'texbank' ,  6, '06_PIRATES_TEX_BANK'),
    (0x157A80, 0x16BEC0, 'texbank' ,  7, '07_PREHISTORIC_TEX_BANK'),
    (0x16BEC0, 0x180F00, 'texbank' ,  8, '08_FORTRESS_TEX_BANK'),
    (0x180F00, 0x18F800, 'texbank' ,  5, '05_OOTW_TEX_BANK'),
    (0x18F800, 0x1B0AC0, 'texbank' ,  9, '09_HUB_TEX_BANK'),
    (0x1B0AC0, 0x1E5F40, 'texbank' ,  1, '01_LEVELEND_TEX_BANK'),
    (0x1E5F40, 0x1EA940, 'texbank' , 10, '10_FONT_TEX_BANK'),
    (0x1EA940, 0x206500, 'texbank' , 11, '11_CAMEO_TEX_BANK'),
    (0x206500, 0x23AB40, 'texbank' , 14, '14_LEVELEND_TEX_BANK'),
    (0x23AB40, 0x24DEC0, 'texbank' , 12, '12_PRESENT_TEX_BANK'),
    (0x24DEC0, 0x250880, 'texbank' , 13, '13_FLYTHRU_TEX_BANK'),
    (0x250880, 0x251FC0, 'texbank' , 15, '15_CKBONUS_TEX_BANK'),
    (0x251FC0, 0x253C00, 'texbank' , 16, '16_CKCHEAT1_TEX_BANK'),
    (0x253C00, 0x255740, 'texbank' , 17, '17_CKCHEAT2_TEX_BANK'),
    # One FLA2 texture bank (a single large image) that no case loads; its
    # start is only ever used as CKCHEAT2's end bound.
    (0x255740, 0x25EFC0, 'texbank' , -1, 'xx_UNUSED_TEX_BANK'),
    (0x25EFC0, 0x2607C0, 'texbank' , 18, '18_RCDEMO_TEX_BANK'),
    (0x2607C0, 0x282600, 'objbank' ,  1, '01_GENERIC'),
    (0x282600, 0x287700, 'objbank' , 12, '12_ATLANTIS_SHARED'),
    (0x287700, 0x28C700, 'objbank' , 13, '13_ATLANTIS_L1'),
    (0x28C700, 0x293680, 'objbank' , 14, '14_ATLANTIS_L2'),
    (0x293680, 0x2A0200, 'objbank' , 15, '15_ATLANTIS_L3A'),
    (0x2A0200, 0x2B0440, 'objbank' , 17, '17_ATLANTIS_BOSS'),
    (0x2B0440, 0x2B1B40, 'objbank' , 18, '18_ATLANTIS_BONUS'),
    (0x2B1B40, 0x2B92C0, 'objbank' , 19, '19_CARNIVAL_SHARED'),
    (0x2B92C0, 0x2C5980, 'objbank' , 20, '20_CARNIVAL_L1'),
    (0x2C5980, 0x2CCA00, 'objbank' , 21, '21_CARNIVAL_L2A'),
    (0x2CCA00, 0x2D6980, 'objbank' , 23, '23_CARNIVAL_L3A'),
    (0x2D6980, 0x2E6540, 'objbank' , 25, '25_CARNIVAL_BOSS'),
    (0x2E6540, 0x2E8BC0, 'objbank' , 26, '26_CARNIVAL_BONUS'),
    (0x2E8BC0, 0x2EE880, 'objbank' , 38, '38_PIRATES_SHARED'),
    (0x2EE880, 0x2F8580, 'objbank' , 39, '39_PIRATES_L1'),
    (0x2F8580, 0x304800, 'objbank' , 40, '40_PIRATES_L2A'),
    (0x304800, 0x314A40, 'objbank' , 44, '44_PIRATES_BOSS'),
    (0x314A40, 0x316400, 'objbank' , 45, '45_PIRATES_BONUS'),
    (0x316400, 0x320C80, 'objbank' , 46, '46_PREHISTORIC_SHARED'),
    (0x320C80, 0x327DC0, 'objbank' , 47, '47_PREHISTORIC_L1A'),
    (0x327DC0, 0x330840, 'objbank' , 49, '49_PREHISTORIC_L2A'),
    (0x330840, 0x337D80, 'objbank' , 53, '53_PREHISTORIC_BOSS'),
    (0x337D80, 0x33C5C0, 'objbank' , 54, '54_PREHISTORIC_BONUS'),
    (0x33C5C0, 0x3458C0, 'objbank' , 55, '55_FORTRESS_SHARED'),
    (0x3458C0, 0x351400, 'objbank' , 56, '56_FORTRESS_L1A'),
    (0x351400, 0x35DDC0, 'objbank' , 58, '58_FORTRESS_L2A'),
    (0x35DDC0, 0x369000, 'objbank' , 61, '61_FORTRESS_L3B'),
    (0x369000, 0x36CBC0, 'objbank' , 63, '63_FORTRESS_BONUS'),
    (0x36CBC0, 0x37A100, 'objbank' , 62, '62_FORTRESS_BOSS'),
    (0x37A100, 0x37EF00, 'objbank' , 64, '64_HUB_SHARED'),
    (0x37EF00, 0x38BC40, 'objbank' ,  2, '02_HUB_PART1'),
    (0x38BC40, 0x396D80, 'objbank' , 43, '43_PIRATES_L3B'),
    (0x396D80, 0x39E280, 'objbank' , 52, '52_PREHISTORIC_L3B'),
    (0x39E280, 0x3AB800, 'objbank' , 29, '29_OOTW_L2A'),
    (0x3AB800, 0x3B4540, 'objbank' , 30, '30_OOTW_L2B'),
    (0x3B4540, 0x3BF440, 'objbank' , 31, '31_OOTW_L3'),
    (0x3BF440, 0x3CB680, 'objbank' , 33, '33_OOTW_BOSS1'),
    (0x3CB680, 0x3CFB40, 'objbank' , 71, '71_TWEEN'),
    (0x3CFB40, 0x3D3D80, 'objbank' , 35, '35_OOTW_BONUS'),
    (0x3D3D80, 0x3DB380, 'objbank' , 27, '27_OOTW_SHARED'),
    (0x3DB380, 0x3E15C0, 'objbank' , 10, '10_CAVE'),
    (0x3E15C0, 0x402540, 'objbank' , 65, '65_INTRO'),
    (0x402540, 0x40A540, 'objbank' , 67, '67_WAYROOM'),
    (0x40A540, 0x417340, 'objbank' ,  3, '03_HUB_PART2'),
    (0x417340, 0x4239C0, 'objbank' ,  4, '04_HUB_PART3'),
    (0x4239C0, 0x430040, 'objbank' ,  5, '05_HUB_PART4'),
    (0x430040, 0x43C6C0, 'objbank' ,  6, '06_HUB_PART5'),
    (0x43C6C0, 0x448D00, 'objbank' ,  7, '07_HUB_PART6'),
    (0x448D00, 0x455640, 'objbank' ,  8, '08_HUB_PART7'),
    (0x455640, 0x462040, 'objbank' ,  9, '09_HUB_PART8'),
    (0x462040, 0x465DC0, 'objbank' , 11, '11_ASSAULT_COURSE'),
    (0x465DC0, 0x46B180, 'objbank' , 70, '70_TITLE_BANK'),
    (0x46B180, 0x47D680, 'objbank' , 66, '66_OUTRO'),
    (0x47D680, 0x47DA80, 'objbank' ,  0, '00_SYSTEM'),
    (0x47DA80, 0x485880, 'objbank' , 68, '68_PRESENTATION'),
    (0x485880, 0x492500, 'objbank' , 69, '69_FLYTHRU'),
]

LANDSCAPES = (0x492500, 0x4D5890)   # 48 size-prefixed .lnd records
AUDIO = [
    # (rom start, rom end, kind, name)
    (0x4D58A0, 0x4DA9A0, 'ptr', 'music'),   # "N64 PtrTablesV2", wbk "nosfx.wbk"
    (0x4DA9A0, 0x4E3EE0, 'ptr', 'sfx'),     # "N64 PtrTablesV2", wbk "SFX.WBK"
    (0x4E3EE0, 0x607280, 'wbk', 'music'),   # "N64 WaveTables", music samples
    (0x607280, 0x6F8720, 'wbk', 'sfx'),     # "N64 WaveTables", effect samples
]

SONGS = [
    (0x6F8720, 0x6FB420, 'song'    ,  1, 'song_01'),
    (0x6FB420, 0x6FE820, 'song'    ,  2, 'song_02'),
    (0x6FE820, 0x701460, 'song'    ,  3, 'song_03'),
    (0x701460, 0x706220, 'song'    ,  4, 'song_04'),
    (0x706220, 0x70C5E0, 'song'    ,  5, 'song_05'),
    (0x70C5E0, 0x7126C0, 'song'    ,  6, 'song_06'),
    (0x7126C0, 0x7187E0, 'song'    ,  7, 'song_07'),
    (0x7187E0, 0x71D800, 'song'    ,  9, 'song_09'),
    (0x71D800, 0x7245A0, 'song'    , 10, 'song_10'),
    (0x7245A0, 0x7282E0, 'song'    , 12, 'song_12'),
    (0x7282E0, 0x72DDC0, 'song'    , 13, 'song_13'),
    (0x72DDC0, 0x7318E0, 'song'    , 14, 'song_14'),
    (0x7318E0, 0x7356A0, 'song'    , 15, 'song_15'),
    (0x7356A0, 0x7371E0, 'song'    , 16, 'song_16'),
    (0x7371E0, 0x73B320, 'song'    , 17, 'song_17'),
    (0x73B320, 0x73E7A0, 'song'    , 18, 'song_18'),
    (0x73E7A0, 0x7437C0, 'song'    , 19, 'song_19'),
    (0x7437C0, 0x747080, 'song'    , 20, 'song_20'),
    (0x747080, 0x74C440, 'song'    , 21, 'song_21'),
    (0x74C440, 0x74F5C0, 'song'    , 22, 'song_22'),
    (0x74F5C0, 0x752EC0, 'song'    , 23, 'song_23'),
    (0x752EC0, 0x756920, 'song'    , 24, 'song_24'),
    (0x756920, 0x758340, 'song'    , 26, 'song_26'),
    (0x758340, 0x758CE0, 'song'    , 27, 'song_27'),
    (0x758CE0, 0x75C440, 'song'    , 11, 'song_11'),
    (0x75C440, 0x7630A0, 'song'    ,  8, 'song_08'),
    (0x7630A0, 0x763DA0, 'song'    , 28, 'song_28'),
    (0x763DA0, 0x765980, 'song'    , 29, 'song_29'),
    (0x765980, 0x7669C0, 'song'    , 30, 'song_30'),
    (0x7669C0, 0x7683A0, 'song'    , 31, 'song_31'),
    (0x7683A0, 0x768D40, 'song'    , 32, 'song_32'),
    (0x768D40, 0x76A8A0, 'song'    , 33, 'song_33'),
    (0x76A8A0, 0x76D5A0, 'song'    , 25, 'song_25'),
    (0x76D5A0, 0x76D820, 'song'    , 46, 'song_46'),
    (0x76D820, 0x76DB00, 'song'    , 47, 'song_47'),
    (0x76DB00, 0x76DF20, 'song'    , 48, 'song_48'),
    (0x76DF20, 0x76E440, 'song'    , 49, 'song_49'),
    (0x76E440, 0x76E700, 'song'    , 54, 'song_54'),
    (0x76E700, 0x76EA80, 'song'    , 55, 'song_55'),
    (0x76EA80, 0x76EDC0, 'song'    , 56, 'song_56'),
    (0x76EDC0, 0x76F0E0, 'song'    , 57, 'song_57'),
    (0x76F0E0, 0x76F340, 'song'    , 50, 'song_50'),
    (0x76F340, 0x76F540, 'song'    , 51, 'song_51'),
    (0x76F540, 0x76F7C0, 'song'    , 52, 'song_52'),
    (0x76F7C0, 0x76FB00, 'song'    , 53, 'song_53'),
    (0x76FB00, 0x76FD80, 'song'    , 42, 'song_42'),
    (0x76FD80, 0x76FF00, 'song'    , 43, 'song_43'),
    (0x76FF00, 0x770200, 'song'    , 44, 'song_44'),
    (0x770200, 0x770540, 'song'    , 45, 'song_45'),
    (0x770540, 0x770900, 'song'    , 34, 'song_34'),
    (0x770900, 0x770CA0, 'song'    , 35, 'song_35'),
    (0x770CA0, 0x771020, 'song'    , 36, 'song_36'),
    (0x771020, 0x771340, 'song'    , 37, 'song_37'),
    (0x771340, 0x7717E0, 'song'    , 38, 'song_38'),
    (0x7717E0, 0x771A60, 'song'    , 39, 'song_39'),
    (0x771A60, 0x771D60, 'song'    , 40, 'song_40'),
    (0x771D60, 0x772040, 'song'    , 41, 'song_41'),
    (0x772040, 0x775580, 'song'    , 58, 'song_58'),
    (0x775580, 0x777420, 'song'    , 59, 'song_59'),
    (0x777420, 0x77BBE0, 'song'    , 60, 'song_60'),
]

RECKEYS = (0x77BBE0, 0x77DE20)      # 44 size-prefixed input recordings
# 0x77DE20..0x800000 is zero fill to the end of the cartridge.

# Second names the decomp gives two of these addresses
# (linker_scripts/hardcoded_syms.txt).
ALIASES = {
    '_B04D58A0SegmentRomEnd': 0x4DA9A0,
    '_B04E3EE0SegmentRomStart': 0x4E3EE0,
}

# Alignment the original layout keeps, used when packing edited files (an
# unedited file always lands on its original offset).
ALIGN = {
    'debris': 1,
    'texbank': 0x40,
    'objbank': 0x40,
    'landscapes': 0x40,
    'ptr': 0x20,
    'wbk': 0x20,
    'song': 0x20,
    'reckeys': 0x20,
}
