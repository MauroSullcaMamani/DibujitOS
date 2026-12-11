{
  description = "Entorno reproducible de DibujitOS";
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/2786a2a72088ecf32aea5b3ec52099e6a7cff78f";

  outputs = { nixpkgs, ... }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
    in {
      devShells.${system}.default = pkgs.mkShellNoCC {
        packages = with pkgs; [
          git gnumake binutils gcc gdb nasm llvmPackages.clang-unwrapped llvmPackages.lld
          (limine.override { buildCDs = true; })
          xorriso qemu graphviz
          (python3.withPackages (ps: [ ps.fastapi ps.uvicorn ps.websockets ]))
          nodejs_24
        ];
      };
    };
}
