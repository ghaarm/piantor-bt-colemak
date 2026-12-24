{
  description = "Piantor Pro BT / ZMK v0.3 local build environment";
  # Same Nixpkgs revision as the tested Darwin configuration, usable on Linux too.
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/46e47a6f836f08efdcdf43976d6344797d294d8a";

  outputs = { nixpkgs, ... }:
    let
      systems = [ "x86_64-linux" "aarch64-darwin" ];
      common = pkgs: with pkgs; [
        bash python311 git curl wget cacert coreutils findutils
        gnugrep gnused gawk gnutar gzip bzip2 xz unzip which file
        ninja dtc gperf gnumake pkg-config
      ];
    in {
      devShells = nixpkgs.lib.genAttrs systems (system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
          # The upstream SDK is a prebuilt toolchain. On NixOS its ordinary
          # Linux ELF interpreter and shared libraries are provided by this FHS
          # environment, without enabling system-wide nix-ld or using Docker.
          runner = if pkgs.stdenv.hostPlatform.isLinux then pkgs.buildFHSEnv {
            name = "zmk-env";
            targetPkgs = p: common p ++ (with p; [
              gcc glibc stdenv.cc.cc.lib zlib ncurses libusb1 libxcrypt
              expat libffi openssl
            ]);
            runScript = "bash";
            profile = ''
              export SSL_CERT_FILE=${pkgs.cacert}/etc/ssl/certs/ca-bundle.crt
              export GIT_SSL_CAINFO="$SSL_CERT_FILE"
            '';
          } else pkgs.writeShellScriptBin "zmk-env" ''
            exec ${pkgs.bash}/bin/bash "$@"
          '';
        in {
          default = pkgs.mkShell {
            packages = common pkgs ++ [ runner ];
            SSL_CERT_FILE = "${pkgs.cacert}/etc/ssl/certs/ca-bundle.crt";
            GIT_SSL_CAINFO = "${pkgs.cacert}/etc/ssl/certs/ca-bundle.crt";
            shellHook = ''
              echo 'ZMK v0.3: zmk-env scripts/build-zmk-nix [setup|left|right|all]'
            '';
          };
        });
    };
}
