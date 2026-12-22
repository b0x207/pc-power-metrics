{
  description = "PC Power Metrics";

  inputs = {
    nixpkgs.url = "https://channels.nixos.org/nixpkgs-unstable/nixexprs.tar.zst";
  };

  outputs =
    { self, nixpkgs }:
    let
      legacyPackages = nixpkgs.lib.filterAttrs (name: _: name == "x86_64-linux") nixpkgs.legacyPackages;
    in
    {
      packages = builtins.mapAttrs (system: pkgs: rec {
        pc-power-metrics = pkgs.stdenv.mkDerivation {
          pname = "pc-power-metrics";
          version = "0.0.1";

          src = ./.;

          nativeBuildInputs = with pkgs; [
            meson
            ninja
          ];

          meta = {
            description = "Display power metrics for a PC using Intel RAPL";
            homepage = "https://github.com/b0x207/pc-power-metrics";
            license = pkgs.lib.licenses.gpl3Only;
            platforms = [ "x86_64-linux" ];
          };
        };

        default = pc-power-metrics;
      }) legacyPackages;

      devShells = builtins.mapAttrs (system: pkgs: {
        default = pkgs.mkShell {
          inputsFrom = [ self.packages.${system}.default ];
          packages = with pkgs; [
            just
            gdb
          ];

          NIX_HARDENING_ENABLE = "";
        };
      }) legacyPackages;
    };
}
