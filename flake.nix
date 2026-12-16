{
  description = "PC Power Metrics";

  inputs = {
    nixpkgs.url = "https://channels.nixos.org/nixpkgs-unstable/nixexprs.tar.zst";
  };

  outputs = inputs: {
    packages = builtins.mapAttrs (system: pkgs: rec {
      pc-power-metrics = pkgs.stdenv.mkDerivation {
        pname = "pc-power-metrics";
        version = "0.0.1";

        src = ./.;

        nativeBuildInputs = with pkgs; [ meson ninja ];
      };

      default = pc-power-metrics;
    }) inputs.nixpkgs.legacyPackages;

    devShells = builtins.mapAttrs (system: pkgs: {
      default = pkgs.mkShell {
        packages = with pkgs; [
          meson
          gcc
          ninja
          just
          gdb
        ];

        NIX_HARDENING_ENABLE = "";
      };
    }) inputs.nixpkgs.legacyPackages;
  };
}
