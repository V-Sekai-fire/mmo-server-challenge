{
  description = "FDB 8.0.1 from-source (apple tag) + dev shell; hermetic build of the FDB tree with pinned dep tarballs.";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = nixpkgs.legacyPackages.${system};
      v = "8.0.1";
      sha = "19e95068c646dd8cbbdd0afaf410bd58641c280bebb78c3bb8f1fb5757604914";

      boostTar  = pkgs.boost189.src;
      fmtTar    = pkgs.fetchurl { url = "https://github.com/fmtlib/fmt/archive/11.1.4.tar.gz"; hash = "sha256-rDZre0wunw3eY6WbP+te5Ztnl0sU7l3J6orXiqLB7h4="; };
      msgpackTar = pkgs.fetchurl { url = "https://github.com/msgpack/msgpack-c/releases/download/cpp-3.3.0/msgpack-3.3.0.tar.gz"; hash = "sha256-bhFNEqXduMsR9mn4PzIkbkhKit3QzpPydJlvGUHB8Hs="; };
      toml11Tar = pkgs.fetchurl { url = "https://github.com/ToruNiina/toml11/archive/v3.8.1.tar.gz"; sha256 = "6a3d20080ecca5ea42102c078d3415bef80920f6c4ea2258e87572876af77849"; };

      fdbCmakeFlags = [
        "-DCMAKE_BUILD_TYPE=Release"
        "-DWITH_ROCKSDB=OFF"
        "-DWITH_SWIFT=OFF"
        "-DBUILD_TESTING=OFF"
        "-DWITH_PYTHON_BINDING=OFF"
        "-DWITH_JAVA_BINDING=OFF"
        "-DWITH_GO_BINDING=OFF"
        "-DWITH_RUBY_BINDING=OFF"
        "-DWITH_TLS=ON"
        "-DOPENSSL_ROOT_DIR=${pkgs.openssl.dev}"
        "-DOPENSSL_INCLUDE_DIR=${pkgs.openssl.dev}/include"
        "-DOPENSSL_CRYPTO_LIBRARY=${pkgs.lib.getLib pkgs.openssl}/lib/libcrypto.so"
        "-DOPENSSL_SSL_LIBRARY=${pkgs.lib.getLib pkgs.openssl}/lib/libssl.so"
        "-Ddotnet_EXECUTABLE=${pkgs.dotnet-sdk_9}/bin/dotnet"
        "-Dbenchmark_ROOT=${pkgs.gbenchmark}"
      ];

      fdbTree = pkgs.stdenv.mkDerivation {
        pname = "foundationdb-apple";
        version = v;
        src = pkgs.fetchurl {
          url = "https://github.com/apple/foundationdb/archive/${v}.tar.gz";
          sha256 = "${sha}";
        };
        nativeBuildInputs = with pkgs; [
          cmake ninja pkg-config git which dotnet-sdk_9 doctest
          (python3.withPackages (ps: [ ps.jinja2 ps.markupsafe ps.build ps.wheel ps.setuptools ]))
        ];
        buildInputs = with pkgs; [ openssl lz4 zlib jemalloc ];
        DOTNET_CLI_TELEMETRY_OPTOUT = "1";
        DOTNET_NOLOGO = "1";
        DOTNET_SKIP_FIRST_TIME_EXPERIENCE = "1";
        preConfigure = ''
          export HOME="$TMPDIR/home"; mkdir -p "$HOME"
          export DOTNET_CLI_HOME="$HOME"
        '';
        postPatch = ''
          substituteInPlace cmake/CompileBoost.cmake \
            --replace-fail 'https://archives.boost.io/release/1.89.0/source/boost_1_89_0.tar.bz2' 'file://${boostTar}'
          substituteInPlace cmake/GetFmt.cmake \
            --replace-fail 'https://github.com/fmtlib/fmt/archive/11.1.4.tar.gz' 'file://${fmtTar}'
          substituteInPlace cmake/GetMsgpack.cmake \
            --replace-fail 'https://github.com/msgpack/msgpack-c/releases/download/cpp-3.3.0/msgpack-3.3.0.tar.gz' 'file://${msgpackTar}'
          substituteInPlace cmake/FDBComponents.cmake \
            --replace-fail 'https://github.com/ToruNiina/toml11/archive/v3.8.1.tar.gz' 'file://${toml11Tar}'
          substituteInPlace CMakeLists.txt \
            --replace-fail 'if(WITH_DOCUMENTATION)' 'if(FALSE)'
          substituteInPlace cmake/CompileBoost.cmake \
            --replace-fail 'URL_HASH           ''${BOOST_SRC_SHA}' 'URL_HASH           ''${BOOST_SRC_SHA}
      PATCH_COMMAND      find . -name "*.sh" -exec sed -i "1s|/usr/bin/env sh|/bin/sh|" {} +'
        '';
        cmakeFlags = fdbCmakeFlags;
        installPhase = ''
          runHook preInstall
          mkdir -p "$out/lib" "$out/bin" "$out/include"
          cp lib/libfdb_c.so "$out/lib/"
          cp fdbserver "$out/bin/"
          chmod +x "$out/bin/fdbserver"
          cp "$src/bindings/c/foundationdb/fdb_c.h" "$out/include/" 2>/dev/null || true
          cp fdbclient/include/fdbclient/fdb_c_options.g.h "$out/include/" 2>/dev/null || true
          cp fdbclient/include/fdbclient/fdb_c_apiversion.g.h "$out/include/" 2>/dev/null || true
          mkdir -p "$out/include/foundationdb"
          cp "$out/include/fdb_c.h" "$out/include/foundationdb/" 2>/dev/null || true
          cp "$out/include/fdb_c_options.g.h" "$out/include/foundationdb/" 2>/dev/null || true
          cp "$out/include/fdb_c_apiversion.g.h" "$out/include/foundationdb/" 2>/dev/null || true
          runHook postInstall
        '';
      };
    in
    {
      packages.${system} = { fdb801 = fdbTree; default = fdbTree; };
      devShells.${system}.default = pkgs.mkShell {
        name = "garrison-fdb-dev";
        packages = [
          pkgs.cmake pkgs.ninja pkgs.patchelf pkgs.git pkgs.which
          pkgs.dotnet-sdk_9
          pkgs.openssl.dev pkgs.lz4.dev pkgs.zlib.dev pkgs.jemalloc pkgs.gbenchmark
          pkgs.doctest
          pkgs.python3
          (pkgs.python3.withPackages (ps: [ ps.jinja2 ps.markupsafe ps.build ps.wheel ps.setuptools ]))
        ];
        shellHook = ''
          echo "FDB 8.0.1 dev shell (apple tag ${sha})"
          echo "FDB_CMAKE_FLAGS=Release. Dev loop: cmake -G Ninja -B build -S . then ninja -C build fdbserver (or lib/libfdb_c.so)"
        '';
      };
    };
}
