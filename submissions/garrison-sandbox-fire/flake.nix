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
      # Godot 4.8 (official 4.8-stable, 2026-12-10) for the web client; nixpkgs
      # carries 4.7. The Linux editor, pinned by Godot's published SHA-512; it
      # links only libc and libm and loads fontconfig at run time.
      godotRelease = "https://github.com/godotengine/godot/releases/download/4.8-stable";
      godot = pkgs.stdenv.mkDerivation {
        pname = "godot";
        version = "4.8";
        src = pkgs.fetchurl {
          url = "${godotRelease}/Godot_v4.8-stable_linux.x86_64.zip";
          hash = "sha512-O1b5/o8Ookya+e2CDW94l2ZK70qg+6X6jPwu1gIngruhp6HKablA5oCw6UKz4VTGUdsWCcnrnJbzHy+tg1IZOw==";
        };
        # It links only libc and libm, which the store's loader brings, so setting
        # the interpreter is enough (autoPatchelf trips on its optional D-Bus and
        # udev entries, unused by a headless export).
        nativeBuildInputs = [ pkgs.unzip pkgs.patchelf pkgs.makeWrapper ];
        unpackPhase = "unzip $src";
        installPhase = ''
          install -Dm755 Godot_v4.8-stable_linux.x86_64 $out/libexec/godot
          patchelf --set-interpreter ${pkgs.stdenv.cc.bintools.dynamicLinker} $out/libexec/godot
          makeWrapper $out/libexec/godot $out/bin/godot \
            --prefix LD_LIBRARY_PATH : ${pkgs.lib.makeLibraryPath [ pkgs.fontconfig ]}
        '';
      };
      # The single-threaded web template (the bridge sends no COOP/COEP headers),
      # read out of the 1.3 GB template bundle by HTTP range requests
      # (tools/web/rangezip.py): a fixed-output derivation, so Nix checks the
      # template's own SHA-256 (pinned from a bundle that matched Godot's
      # official SHA-512) and the bundle is never downloaded.
      godotWebTemplate = pkgs.runCommand "godot-4.8-web_nothreads_release.zip" {
        nativeBuildInputs = [ pkgs.python3 ];
        SSL_CERT_FILE = "${pkgs.cacert}/etc/ssl/certs/ca-bundle.crt";
        NIX_SSL_CERT_FILE = "${pkgs.cacert}/etc/ssl/certs/ca-bundle.crt";
        outputHashMode = "flat";
        outputHashAlgo = "sha256";
        outputHash = "sha256-209LG2Y1P34z4PGQ3C5gjlCXChmV6K2WKOjShS5XEFo=";
      } ''
        python3 ${./tools/web/rangezip.py} \
          ${godotRelease}/Godot_v4.8-stable_export_templates.tpz \
          get templates/web_nothreads_release.zip $out
      '';
      # godot-vrm (V-Sekai-fire's fork, release 2.1.1, MIT): VRM import and the
      # MToon shader for Godot. tools/web/export.sh copies its addons into a scratch
      # copy of client/, so no addon or sample model is committed here.
      godotVrm = pkgs.fetchFromGitHub {
        owner = "V-Sekai-fire";
        repo = "godot-vrm";
        rev = "dfadba0dfb11ea39d53f667d7613bc8c7aa9bcd2";
        hash = "sha256-J7om+xIXRbtQqzL2dl356CBBcvJV1Fr02PAQra46gP0=";
      };
      # The spike's test figure: godot-vrm's sample "Low-Poly Godette" by
      # SirRichard94 (CC BY), outside the fork's tarball (export-ignore), so
      # fetched on its own at the same commit. A stand-in for Garrison's own art.
      godetteVrm = pkgs.fetchurl {
        url = "https://raw.githubusercontent.com/V-Sekai-fire/godot-vrm/dfadba0dfb11ea39d53f667d7613bc8c7aa9bcd2/vrm_samples/Godette_vrm_v4.vrm";
        hash = "sha256-CwCPYMgI6xyDeBxlDmVKcNUSV0ky44Z/gGCcYtcFLGw=";
      };
    in
    {
      packages.${system} = { inherit foundationdb godot godotWebTemplate godotVrm godetteVrm; };
      # install.sh realises this shell once as root and writes its environment
      # for build.sh and run.sh: g++ (the stdenv's), FoundationDB 8.0.1's client
      # library and headers, and fdbserver/fdbcli for run.sh's own cluster.
      devShells.${system}.default = pkgs.mkShell {
        name = "garrison-devshell";
        packages = [ foundationdb godot ];
        GODOT_WEB_TEMPLATE = godotWebTemplate;
        GODOT_VRM = godotVrm;
        GODETTE_VRM = godetteVrm;
        shellHook = ''
          echo "g++ $(g++ -dumpfullversion) | $(fdbserver --version | head -1)"
        '';
      };
    };
}
