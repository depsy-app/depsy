# Commerce Site Backend

A C++23 backend for **DEPSY**, a B2B platform for businesses running online stores.

> Current status: early development. The repository currently contains a minimal C++ entry point and the build/dependency configuration; the HTTP server, SQLite data layer, authentication, and deletion pipeline are not implemented yet.

## Planned stack

- C++23
- Clang
- Xmake
- cpp-httplib
- nlohmann_json
- SQLite

## Project structure

```text
src/          C++ source and header files
xmake.lua     Build configuration and dependencies
PRIVACY.md    Data handling and deletion specification
GOVERNANCE.md Project governance
LICENSE       GNU Affero General Public License v3.0
```

## Requirements

- Clang compatible with C++23
- Xmake
- SQLite 3 with pkg-config support
- Internet access for Xmake package installation

## Building

Configure and build the default target:

```sh
xmake
```

Run the resulting binary:

```sh
xmake run static-site-backend
```

For a debug build:

```sh
xmake f -m debug
xmake
```

For a release build:

```sh
xmake f -m release
xmake
```

## Dependencies

The project declares the following dependencies in `xmake.lua`:

- `cpp-httplib 0.63.0`
- `nlohmann_json 3.12.0`
- System SQLite 3 through pkg-config
- POSIX threads

## Development status

The current `main` function prints `hello world!`. Planned functionality includes:

- HTTP API using cpp-httplib
- JSON request and response handling
- SQLite-backed business account and store data
- Authentication and account management
- B2B tenant data isolation
- Store asset handling
- Account deletion and data retention controls
- Privacy, audit, backup, and deletion testing workflows

Implementation and deletion processes should follow [`PRIVACY.md`](PRIVACY.md). Any account deletion, data retention, schema, authentication, or billing changes require both founders' approval under [`GOVERNANCE.md`](GOVERNANCE.md).

## Privacy

DEPSY is designed as a self-hosted B2B platform. Payments are not expected to be stored by DEPSY; payment processing is handled off-site by the merchant's provider.

`PRIVACY.md` is an engineering and transparency specification, not a legally binding privacy policy. Many deletion, retention, security, verification, and legal registration requirements described there are currently planned rather than implemented.

## Contributing

External contributions are not currently accepted. Day-to-day changes require a pull request and approval from the other founder, while significant privacy, security, authentication, schema, billing, or deletion changes require both founders' approval.

## License

This project is licensed under the [GNU Affero General Public License v3.0](LICENSE).
