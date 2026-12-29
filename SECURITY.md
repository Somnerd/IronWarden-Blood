# Security Policy

## Pre-Alpha Status & Unaudited Cryptography Warning

**`IronWarden-Blood` is an experimental port written in Blood `v0.0.26`.**

Do **not** deploy this edition for production regulatory compliance (GDPR, HIPAA, PCI-DSS) or high-assurance cryptographic protection. Specifically:

1. **Unaudited `std.crypto` & `tls`**: Blood `v0.0.26` ships pre-alpha cryptographic and TLS packages that have **not** undergone independent cryptographic audit or formal constant-time verification.
2. **Pre-Alpha Compiler & Ownership Checker**: Upstream Blood (`anomalyco/blood`) documents known pre-alpha gaps in its ownership checker and runtime in its own `.github/SECURITY.md`.
3. **Production Alternative**: For production deployments, use the Rust edition at [Somnerd/IronWarden](https://github.com/Somnerd/IronWarden).

## Security Design in This Port

- **Typed Effect Boundaries**: Capabilities (`Random`, `Fs`, `Clock`, `Net`, `Process`, `Scheduler`, `Stdio`) are explicitly scoped per package in `package.blood` and granted in `workspace.blood`.
- **Fail-Closed Policy Lock**: When an enterprise `ManagedPolicy` locks a preset, `WardenEngine.set_preset` rejects switches with `ShieldError.PolicyLocked`. This invariant is exhaustively model-checked via `pkg/verify` in `packages/iw_app/formal_proofs_tests.blood`.
- **Tamper-Evident Audit Chain**: `iw.gateway.audit_sqlite` maintains an HMAC-SHA256 hash chain over `audit_reports` and encrypts ephemeral raw logs with AEAD + AAD binding (`iw.core.crypto`). GDPR crypto-shredding replaces ciphertext with `[GDPR_PURGED]` while keeping the report chain verifiable.
- **No Unauthenticated Admin Endpoints**: Gateway API routes (`/api/v1/*`) require a bearer token checked via constant-time comparison (`iw.core.verify_bearer_constant_time`).
- **C-ABI Memory Safety**: Every string returned by `libironwarden_blood_ffi.so` is allocated via `malloc` and must be released by the caller with `iw_free_string`. Shared shield state lives behind an opaque `std.hot` shared box handle stored atomically in `packages/iw_app/ffi_state.c`.

## Reporting Vulnerabilities

Please do **not** open public issues for security vulnerabilities. Report privately via GitHub Security Advisories on `Somnerd/IronWarden-Blood`.
