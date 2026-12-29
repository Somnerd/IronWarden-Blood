# IronWarden-Blood

Experimental Sovereign AI Firewall rewritten in **Blood `v0.0.26`** — featuring typed effects, zero-lifetime ownership, exhaustive `pkg/verify` model-checking proofs, an MCP stdio server, an HTTP gateway, and a C-ABI shared library.

> **PRE-ALPHA WARNING:** Blood `v0.0.26`, its ownership checker, and its bundled `std.crypto` / `tls` packages are **pre-alpha and unaudited**. Do **not** rely on this edition for production cryptographic guarantees or regulatory compliance. Use the Rust edition at [Somnerd/IronWarden](https://github.com/Somnerd/IronWarden) for production workloads.

## Architecture (4 Blood Packages + Typed Effects)

```mermaid
flowchart TD
    APP["packages/iw_app (iw.app)<br/>CLI, HTTP server, MCP stdio, C-ABI FFI, pkg/verify proofs"]
    GW["packages/iw_gateway (iw.gateway)<br/>HTTP API, PAC, SSE StreamRestorer, Protobuf scrub, SQLite HMAC Audit"]
    WD["packages/iw_warden (iw.warden)<br/>Unicode normalization, Greek/EU/US validators, presets, prompt injection"]
    CORE["packages/iw_core (iw.core)<br/>Types, TokenVault, services (PiiShield/AuditLedger/UpstreamLlm), crypto"]

    APP --> GW
    APP --> WD
    APP --> CORE
    GW --> CORE
    WD --> CORE
```

| Package | Capabilities (`package.blood`) | Key Responsibilities |
| --- | --- | --- |
| `packages/iw_core` | `.Random` | Shared DTOs, `PresetId`, `TokenVault`, `PiiShield`/`AuditLedger`/`UpstreamLlm` services, HKDF/HMAC/AEAD helpers (unaudited `std.crypto`) |
| `packages/iw_warden` | `.Random` | Homoglyph/invisible-char normalization, Greek AFM (mod-11), AMKA, IBAN, Luhn PAN, SSN, NPI, DEA validators, YAML custom rules, `WardenEngine`, `WardenShield` |
| `packages/iw_gateway` | `.Clock, .Fs, .Net, .Process, .Random, .Scheduler, .Stdio` | Selective AI PAC generator, 42 AI hosts + wildcards, Gemini WebChannel Protobuf scrubber, SSE `StreamRestorer`, SQLite HMAC audit ledger (`sql.sqlite`), MCP JSON-RPC handler, HTTP gateway router |
| `packages/iw_app` | local `ffi` (`ffi_state.c`) | Native binary (`ironwarden-blood`), C-ABI shared library (`libironwarden_blood_ffi.so` + `ironwarden_blood.h`), `pkg/verify` property tests & exhaustive model check |

## Rust v1.4 vs Blood v0.0.26

| Dimension | Rust `Somnerd/IronWarden` v1.4 | Blood `Somnerd/IronWarden-Blood` v0.0.26 |
| --- | --- | --- |
| Compiler / Crypto Maturity | Production-grade Rust + audited ecosystem crates | **Pre-alpha** Blood `v0.0.26`, **unaudited** `std.crypto` & `tls` |
| Side-Effect Isolation | Runtime conventions & traits | Explicit typed capability grants in `package.blood` & `workspace.blood` |
| Service Injection | Traits / Arc / dependency structs | Algebraic layers (`PiiShield`, `AuditLedger`, `UpstreamLlm`) |
| Formal Verification | External tools / unit tests | Built-in `pkg/verify` property tests + finite-state model checker |
| C ABI | `cdylib` + `cbindgen` | Native `--emit cdylib --emit-header ironwarden_blood.h` |
| Standalone Audit DB | SQLite (`rusqlite`) | Pure-Blood `sql.sqlite` (`bsqlite`) |

## Install, Build, Test & Prove

Prerequisites: Linux x86_64, Clang >= 16 (tested with LLVM 19.1.7), Blood `v0.0.26`.

```bash
export BLOOD_CC="$(command -v clang-19 || command -v clang-18 || command -v clang)"
export BLOOD_TOOLCHAIN_AUTO=1

# Typecheck, ownership check, lint
blood --db /tmp/blood_db check
blood --db /tmp/blood_db lint

# Run all unit tests + pkg/verify property tests & exhaustive model checks
blood --db /tmp/blood_db test --all-reaching

# Build native executable
blood --db /tmp/blood_db build packages/iw_app --release -o dist/ironwarden-blood

# Build C-ABI shared library + generated C11 header
blood --db /tmp/blood_db build packages/iw_app --release --emit cdylib \
  --emit-header dist/ironwarden_blood.h -o dist/libironwarden_blood_ffi.so
```

## CLI Usage

```bash
# End-to-end self-test (English/Greek PII, Protobuf, SSE, SQLite HMAC chain, GDPR shred, tamper detection)
./dist/ironwarden-blood self-test

# Scrub text (note: Greek AFM 110380408 is valid under mod-11; 110380405 is invalid)
./dist/ironwarden-blood scrub --preset full_sovereign "Name: Donald J Trump, AFM 110380408, SSN 123-45-6789"

# Generate selective AI PAC script
./dist/ironwarden-blood pac --port 8081 --blocked deepseek.com

# Start HTTP gateway (prints ephemeral bearer token and pepper hex if unset)
./dist/ironwarden-blood serve --bind 127.0.0.1:8080 --preset full_sovereign --db audit.db --pac-port 8081

# Run line-delimited JSON-RPC 2.0 MCP server on stdin/stdout
./dist/ironwarden-blood mcp --preset full_sovereign --db audit.db

# Verify SQLite HMAC audit chain
./dist/ironwarden-blood verify-audit --db audit.db --pepper-hex <HEX>

# Run reproducible microbenchmarks
./dist/ironwarden-blood bench --iterations 5000
```

## C-ABI FFI Example (Python `ctypes`)

All heap-allocated `char *` pointers returned by `libironwarden_blood_ffi.so` are allocated with `malloc` and **must** be freed via `iw_free_string(ptr)`.

```python
import ctypes

lib = ctypes.CDLL("./dist/libironwarden_blood_ffi.so")
lib.iw_version.restype = ctypes.c_void_p
lib.iw_scrub_text.argtypes = [ctypes.c_char_p]
lib.iw_scrub_text.restype = ctypes.c_void_p
lib.iw_restore_text.argtypes = [ctypes.c_char_p]
lib.iw_restore_text.restype = ctypes.c_void_p
lib.iw_start_shield.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
lib.iw_start_shield.restype = ctypes.c_int
lib.iw_stop_shield.restype = ctypes.c_int
lib.iw_free_string.argtypes = [ctypes.c_void_p]

def take(ptr):
    try:
        return ctypes.string_at(ptr).decode("utf-8")
    finally:
        lib.iw_free_string(ptr)

assert lib.iw_start_shield(b"full_sovereign", b"") == 0
print("version:", take(lib.iw_version()))
print("scrubbed:", take(lib.iw_scrub_text(b"AFM 110380408 SSN 123-45-6789")))
lib.iw_stop_shield()
```

## License

MIT — see [LICENSE](LICENSE).
