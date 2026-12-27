{
  description = "PC Power Metrics";

  inputs = {
    nixpkgs.url = "https://channels.nixos.org/nixpkgs-unstable/nixexprs.tar.zst";
    flake-compat = {
      url = "github:NixOS/flake-compat";
      flake = false;
    };
  };

  outputs =
    { self, nixpkgs, ... }:
    let
      legacyPackages = nixpkgs.lib.filterAttrs (name: _: name == "x86_64-linux") nixpkgs.legacyPackages;
    in
    {
      packages = builtins.mapAttrs (
        system: pkgs:
        let
          mkPkg =
            enable-mmio:
            pkgs.stdenv.mkDerivation {
              pname = "pc-power-metrics";
              version = "0.0.1";

              src = ./.;

              nativeBuildInputs = with pkgs; [
                meson
                ninja
              ];

              mesonFlags = if enable-mmio then [ "-Denable_mmio=true" ] else [ "-Denable_mmio=false" ];

              meta = {
                description = "Display power metrics for a PC using Intel RAPL";
                homepage = "https://github.com/b0x207/pc-power-metrics";
                license = pkgs.lib.licenses.gpl3Only;
                platforms = [ "x86_64-linux" ];
                mainProgram = "pc-power-metrics";
              };
            };
        in
        rec {
          pc-power-metrics = mkPkg false;
          pc-power-metrics-mmio = mkPkg true;

          default = pc-power-metrics;
        }
      ) legacyPackages;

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

      nixosModules.default =
        { config, lib, pkgs, ... }:
        let
          system = pkgs.stdenv.hostPlatform.system;
          cfg = config.programs.pc-power-metrics;
        in
        {
          options.programs.pc-power-metrics = {
            enable = lib.mkEnableOption "pc-power-metrics";
            package = lib.options.mkPackageOption self.packages.${system} "pc-power-metrics" {};
          };

          config = lib.mkIf cfg.enable {
            assertions = [
              {
                assertion = system == "x86_64-linux";
                message = "pc-power-metrics is only supported on x86_64-linux (Intel RAPL)";
              }
            ];

            security.wrappers.pc-power-metrics = lib.mkIf (system == "x86_64-linux") {
              source = lib.getExe self.packages.${system}.pc-power-metrics-mmio;
              owner = "root";
              group = "root";
              setuid = true;
            };
          };
        };

      checks = builtins.mapAttrs (
        system: pkgs:
        let
          nixos = pkgs.testers.runNixOSTest {
            name = "ensure-wrapper";
            nodes.machine = { ... }: {
              imports = [ self.nixosModules.default ];

              programs.pc-power-metrics.enable = true;

              system.stateVersion = "26.11";
            };
          };
          wrapper = nixos.nodes.machine.security.wrappers.pc-power-metrics;
          assertSetuid = pkgs.lib.assertMsg (wrapper.setuid == true) "wrapper must be setuid";
        in
        {
          nixosModule = pkgs.lib.seq assertSetuid (
            pkgs.runCommand "module-check" { } ''
              test -x ${pkgs.lib.getExe wrapper.source}
              touch $out
            ''
          );
        }
      ) legacyPackages;
    };
}
