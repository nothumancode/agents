{
  description = "A minimal flake template that you can adapt to your own project";

  inputs.nixpkgs.url = "https://flakehub.com/f/NixOS/nixpkgs/0";

  outputs =
    { self, ... }@inputs:
    let
      inherit (inputs.nixpkgs) lib;

      supportedSystems = [
        "x86_64-linux"
        "aarch64-linux"
        "aarch64-darwin"
      ];

      forEachSupportedSystem =
        f:
        lib.genAttrs supportedSystems (
          system:
          f {
            inherit system;
            pkgs = import inputs.nixpkgs {
              inherit system;
              config.allowUnfree = true;
            };
          }
        );
    in
    {
      devShells = forEachSupportedSystem (
        { pkgs, system }:
        {
          default = pkgs.mkShellNoCC {
            packages = with pkgs; [
              self.formatter.${system}
              bun
              cf
              doppler
              nodejs
            ];
            # MCP server Workers resolve their npm packages from Nix-built node_modules.
            shellHook = ''
              root=$(git rev-parse --show-toplevel)
              ln -sfn ${self.packages.${system}.govee-mcp-node-modules}/node_modules "$root/mcp/govee/node_modules"
            '';
          };
        }
      );

      packages = forEachSupportedSystem (
        { pkgs, ... }:
        {
          govee-mcp-node-modules = pkgs.importNpmLock.buildNodeModules {
            npmRoot = ./mcp/govee;
            inherit (pkgs) nodejs;
          };
        }
      );

      formatter = forEachSupportedSystem ({ pkgs, ... }: pkgs.nixfmt);
    };
}
