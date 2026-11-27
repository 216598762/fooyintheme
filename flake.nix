{
  description = "fooyin with the Base16 Classic Dark theme and layout applied automatically";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs =
    { self, nixpkgs }:
    let
      systems = [
        "x86_64-linux"
        "aarch64-linux"
      ];

      forAllSystems =
        f: nixpkgs.lib.genAttrs systems (system: f system nixpkgs.legacyPackages.${system});
    in
    {
      packages = forAllSystems (
        system: pkgs: {
          theme = pkgs.callPackage ./nix/theme.nix { };

          layout = pkgs.callPackage ./nix/layout.nix { };

          fooyin-classic-dark = pkgs.callPackage ./nix/fooyin.nix {
            theme = self.packages.${system}.theme;
            layout = self.packages.${system}.layout;
          };

          default = self.packages.${system}.fooyin-classic-dark;
        }
      );

      apps = forAllSystems (system: _pkgs: {
        default = {
          type = "app";
          program = "${self.packages.${system}.default}/bin/fooyin";
          meta.description = "fooyin with the Base16 Classic Dark theme and layout";
        };
      });

      overlays.default = _final: prev: {
        fooyin-classic-dark =
          self.packages.${prev.stdenv.hostPlatform.system}.fooyin-classic-dark;
      };

      nixosModules.default =
        { pkgs, ... }:
        {
          environment.systemPackages = [
            self.packages.${pkgs.stdenv.hostPlatform.system}.default
          ];
        };

      homeManagerModules.default =
        { pkgs, ... }:
        {
          home.packages = [
            self.packages.${pkgs.stdenv.hostPlatform.system}.default
          ];
        };
    };
}
