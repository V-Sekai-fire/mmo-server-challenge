{
  description = "Garrison's server: Tidepool as a FoundationDB layer on the challenge's UDP ports";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    # vsrel (RFD66606-6005): the relational logic language, its compiler and
    # runtime. It has no flake of its own; flake.lock pins the commit.
    hidama-logic-language = {
      url = "github:V-Sekai-fire/hidama-logic-language/19fc7671af2e82eb3b94bbc180c9af42b4175bd8";
      flake = false;
    };
    # FlowRV: the deterministic RV64GC interpreter that runs vsrel's guest
    # (vkr_flowrv), for the offline jobs; nothing in the tick runs on it.
    hidama-flowrv = {
      url = "github:V-Sekai-fire/hidama-flowrv/4cceee2c4a7a20e95455684830fbeaebd408cca0";
      flake = false;
    };
  };

  outputs = { self, nixpkgs, hidama-logic-language, hidama-flowrv, ... }:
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
      # vsrel (RFD66606-6005, 6002): hidama-logic-language's compiler and runtime.
      # The runtime's KanrenSlang kernel includes Slang's C++ prelude, so the
      # release hidama-logic-language's CI pins provides its headers.
      slangInclude = pkgs.runCommand "slang-2026.21-include" {
        src = pkgs.fetchurl {
          url = "https://github.com/shader-slang/slang/releases/download/v2026.21/slang-2026.21-linux-x86_64.tar.gz";
          hash = "sha256-aR+TQeW+wJnuyX7jCoO8vvVBzuf+O03mioIdQvlQbC8=";
        };
      } ''
        mkdir -p $out
        tar xzf $src -C $out include
      '';
      relations = "${hidama-logic-language}/relations";
      rtFlags = "-std=c++17 -O2 -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable -fno-exceptions -fno-rtti -I${slangInclude}/include";
      # The native tools, as relations/tests/build.sh builds them: vsrel_to_json
      # (.vsrel to graph JSON), vkrc (graph JSON to goal bytecode, or into a copy
      # of the guest ELF) and vkr_native, the same runtime as the guest with the
      # same fixed heap: a search that needs more is cut into pieces by its
      # driver (tools/braid/pieces.py), never given more.
      vsrel = pkgs.stdenv.mkDerivation {
        pname = "vsrel";
        version = "19fc767";
        dontUnpack = true;
        buildPhase = ''
          g++ -std=c++17 -O2 -Wall -fno-exceptions -fno-rtti -DVSREL_MAIN ${relations}/compiler/vsrel.cpp -o vsrel_to_json
          g++ -std=c++17 -O2 -Wall ${relations}/compiler/vkrc.cpp -o vkrc
          g++ ${rtFlags} -DVKR_NATIVE ${relations}/runtime/vkr_runtime.cpp -o vkr_native
        '';
        installPhase = ''
          install -Dm755 -t $out/bin vsrel_to_json vkrc vkr_native
        '';
      };
      # vsrel-guest: the runtime as an RV64gc static ELF with no libc, for FlowRV
      # and godot-sandbox; vkrc writes a program's bytecode into a copy of it.
      rv = pkgs.pkgsCross.riscv64.buildPackages.gcc;
      vsrelGuest = pkgs.runCommand "vsrel-guest-19fc767" { nativeBuildInputs = [ rv pkgs.file ]; } ''
        riscv64-unknown-linux-gnu-g++ ${rtFlags} -fno-threadsafe-statics -march=rv64gc -mabi=lp64d \
          -fno-builtin -fno-pie -no-pie -static -nostdlib -ffp-contract=off -fno-stack-protector \
          -o vkr_guest.elf ${relations}/runtime/vkr_runtime.cpp -lgcc
        file vkr_guest.elf | grep -q 'ELF 64-bit LSB executable, UCB RISC-V, RVC, double-float ABI.*statically linked'
        install -Dm755 vkr_guest.elf $out/lib/vkr_guest.elf
      '';
      # vkr_flowrv: runs a vsrel guest ELF (vkrc's output) on FlowRV, as
      # relations/tests/build.sh builds it beside hidama-flowrv's include directory.
      flowrv = pkgs.stdenv.mkDerivation {
        pname = "vkr-flowrv";
        version = "4cceee2";
        dontUnpack = true;
        buildPhase = ''
          g++ -std=c++20 -O2 -Wall -I${hidama-flowrv}/include ${hidama-flowrv}/tools/vkr_flowrv.cpp -o vkr_flowrv
        '';
        installPhase = ''
          install -Dm755 -t $out/bin vkr_flowrv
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
      packages.${system} = { inherit foundationdb godot godotWebTemplate godotVrm godetteVrm vsrel flowrv; vsrel-guest = vsrelGuest; };
      # install.sh realises this shell once as root and writes its environment
      # for build.sh and run.sh: g++ (the stdenv's), FoundationDB 8.0.1's client
      # library and headers, fdbserver/fdbcli for run.sh's own cluster, and vsrel
      # (vsrel_to_json, vkrc, vkr_native; VSREL_GUEST names the RV64gc guest ELF,
      # which vkr_flowrv runs on FlowRV).
      devShells.${system}.default = pkgs.mkShell {
        name = "garrison-devshell";
        packages = [ foundationdb godot vsrel flowrv ];
        VSREL_GUEST = "${vsrelGuest}/lib/vkr_guest.elf";
        SLANG_INCLUDE = "${slangInclude}/include";
        GODOT_WEB_TEMPLATE = godotWebTemplate;
        GODOT_VRM = godotVrm;
        GODETTE_VRM = godetteVrm;
        shellHook = ''
          echo "g++ $(g++ -dumpfullversion) | $(fdbserver --version | head -1)"
        '';
      };
    };
}
