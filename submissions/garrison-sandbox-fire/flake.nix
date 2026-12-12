{
  description = "Garrison's server: Tidepool as a FoundationDB layer on the challenge's UDP ports";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs = { self, nixpkgs, ... }:
    let
      system = "x86_64-linux";
      pkgs = nixpkgs.legacyPackages.${system};
      # FoundationDB 8.0.1: Apple's official release packages (the files round 1
      # L1 installed), unpacked into the store and patched to run from it. nixpkgs
      # carries 7.3; building 8.0.1 from source would not fit the clean box's time.
      release = "https://github.com/apple/foundationdb/releases/download/8.0.1";
      foundationdb = pkgs.stdenv.mkDerivation {
        pname = "foundationdb";
        version = "8.0.1";
        srcs = [
          (pkgs.fetchurl {
            url = "${release}/foundationdb-clients_8.0.1-1_amd64.deb";
            hash = "sha256-i3bRp4b/Jx/9dr7KdTLIqvCgRYdfr2saEvfECMrMC1Q=";
          })
          (pkgs.fetchurl {
            url = "${release}/foundationdb-server_8.0.1-1_amd64.deb";
            hash = "sha256-/KojhvkRbYeA3Adnt3TpF0c5ackqaZgGLwBF60V06Ic=";
          })
        ];
        nativeBuildInputs = [ pkgs.dpkg pkgs.autoPatchelfHook ];
        buildInputs = [ pkgs.stdenv.cc.cc.lib pkgs.zlib ];
        unpackPhase = ''
          for s in $srcs; do dpkg-deb -x "$s" root; done
        '';
        installPhase = ''
          mkdir -p $out/bin $out/lib $out/include
          cp -a root/usr/bin/fdbcli root/usr/sbin/fdbserver $out/bin/
          cp -a root/usr/lib/libfdb_c.so $out/lib/
          cp -a root/usr/include/foundationdb $out/include/
        '';
      };
    in
    {
      packages.${system}.foundationdb = foundationdb;
      # install.sh realises this shell once as root and writes its environment
      # for build.sh and run.sh: g++ (the stdenv's), FoundationDB 8.0.1's client
      # library and headers, and fdbserver/fdbcli for run.sh's own cluster.
      devShells.${system}.default = pkgs.mkShell {
        name = "garrison-devshell";
        packages = [ foundationdb ];
        shellHook = ''
          echo "g++ $(g++ -dumpfullversion) | $(fdbserver --version | head -1)"
        '';
      };
    };
}
