# Issue #5: [flake] Stock FDB 8.0.1 + netphys carve + solidcraft + openusd + Godot web double + asmjit (ON)


## Flake (V-Sekai-fire style): stock FDB 8.0.1 + netphys carve + solidcraft + openusd + Godot web double + asmjit

### Inputs (FlakeHub / nixpkgs / github)
- **fdb_stock** = `github:apple/foundationdb:8.0.1` (stock, as-is; no fork of
  FDB). Exposes libfdb_c.so + headers + fdbserver (simulation).
- **netphys** = our V-Sekai-fire/datasource-foundationdb flake, repointed to
  fdb_stock (the FlowRV carve + fz_quic + netphys netphysd host, built against
  stock FDB). Gate: the sealNetphysd check (netphysd + libnetphys closures exclude
  fdbserver internals; the sidecar links ONLY libfdb_c + fz_quic + netphys).
- **solidcraft** = V-Sekai-fire/interactor-solidcraft-guest (RV64gc static guest,
  the CAD tessellator; builds the character/prop bodies).
- **openusd** = V-Sekai-fire/repository-openusd (USD guest; folds bodies into
  USDZ for the OpenUSD internal subd/quad stage).
- **godot_web** = godotengine/godot:4.8.3-stable web template
  (**precision=double**, WebGL2, nothreads).
- **asmjit** = nixpkgs.asmjit (**ON by default**, x86_64-only perf gate).

### Outputs (per system x86_64-linux)
- libfdb_c (stock 8.0.1)
- fdbserver (stock, local simulation)
- netphysd (the referee: FlowRV guest + FDB + UDP/WebTransport)
- solidcraft-guest (RV64gc static ELF)
- openusd-guest (RV64gc static ELF)
- godot-web (HTML5 static client, double precision)
- **asmjit-native (ON by default)**: bit-identical digest to the compiled build;
  proves the instruction budget on the x86_64 reference. The RV64 guest is never
  JIT'd (FlowRV interprets it).

### Gate
- nix build .#netphysd works against stock FDB 8.0.1 (no forked FDB internals).
- nix build .#solidcraft-guest produces a valid RV64gc static ELF.
- nix build .#godot-web produces a valid HTML5 build (double precision).
- sealNetphysd check passes: netphysd closure excludes fdbserver internals.
- asmjit-native (ON): bit-identical digest to the compiled build, and no slower
  (the gate: asmjit must not regress; if it does, the compiled build wins — the
  gate is "bit-identical and not slower", not "asmjit always wins").
- The RV64 guest is never JIT'd (FlowRV interprets it).
