{ pkgs ? import <nixpkgs> { } }:
let
  cross = pkgs.pkgsCross.mips-linux-gnu;
in
pkgs.mkShell {
  name = "glover-decomp";
  nativeBuildInputs = [
    cross.buildPackages.binutils   # mips-unknown-linux-gnu-{as,ld,objcopy,objdump,nm}
    pkgs.gnumake
    pkgs.python3
    pkgs.gcc                        # host cc for build tools
    pkgs.pkg-config
    pkgs.armips                     # RSP microcode, src/rsp/*.s
  ];
  shellHook = ''
    export CROSS=mips-unknown-linux-gnu-
  '';
}
