{
  description = "Development tools for the Govee API skill";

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
            packages = [
              self.formatter.${system}
              pkgs.curl

              # search utilities
              pkgs.fd
              pkgs.fzf
              pkgs.ripgrep
              pkgs.gawk

              # parsing utilities
              pkgs.jq
              pkgs.yq

              # API validation and token counts
              (pkgs.python3.withPackages (ps: [
                ps.openapi-spec-validator
                ps.openapi-schema-validator
                ps.pyyaml
                ps.tiktoken
              ]))
            ];
          };
        }
      );

      checks = forEachSupportedSystem (
        { pkgs, ... }:
        {
          openapi =
            pkgs.runCommand "validate-govee-openapi"
              {
                nativeBuildInputs = [ pkgs.python3Packages.openapi-spec-validator ];
              }
              ''
                openapi-spec-validator ${./references/openapi.json}
                touch "$out"
              '';
          lamps =
            pkgs.runCommand "test-govee-lamps"
              {
                nativeBuildInputs = [
                  pkgs.bash
                  pkgs.jq
                  pkgs.python3
                ];
              }
              ''
                cp -R ${./scripts} scripts
                chmod -R u+w scripts
                patchShebangs scripts
                ln -s ${./tests} tests
                python3 tests/test_lamps.py
                touch "$out"
              '';
        }
      );

      formatter = forEachSupportedSystem ({ pkgs, ... }: pkgs.nixfmt);
    };
}
