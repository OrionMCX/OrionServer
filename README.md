**English** | [Русский](README-ru.md)

# OrionServer

**OrionServer** is a lightweight C++23 backend for Minecraft modpack synchronization, developed as part of the **Orion MCX (Orion Minecraft Extensions)** ecosystem.

It runs alongside a Minecraft server and provides an HTTP API for clients to retrieve server information, inspect modpack manifests, and synchronize files.

OrionServer follows a decentralized architecture: each Minecraft server runs its own instance, and clients connect directly to the server's IP address. No central synchronization infrastructure is required.

## Why Decentralized?

- **No central hosting costs** — No need for a dedicated central synchronization server.
- **No single point of failure** — Each Minecraft server operates independently.
- **Privacy** — No central entity needs to track all player synchronization activity.
- **Direct connections** — Clients communicate directly with the Minecraft server.
- **Simple deployment** — Run OrionServer alongside your existing Minecraft server.

## Orion MCX Ecosystem

OrionServer is one of the core components of the Orion MCX ecosystem.

| Component | Description |
|-----------|-------------|
| **OrionServer** | Server-side implementation responsible for providing modpack information and file synchronization. |
| **OrionProtocol** | Protocol specification defining communication formats, message structures, and compatibility rules. |
| **Orion Launcher** | Client application for managing Minecraft installations, servers, and modpack synchronization. |
| **Orion SDK** | Libraries providing a higher-level interface for client-side integration with OrionProtocol. |

The ecosystem is designed to separate protocol specification, server implementation, client implementation, and developer-facing interfaces.

## Architecture

OrionServer is organized into several logical layers:

```text
┌──────────────────────────────────────────┐
│                 HTTP API                 │
│                                          │
│       Router · Server · Handlers         │
└────────────────────┬─────────────────────┘
                     │
┌────────────────────▼─────────────────────┐
│           Application Layer              │
│                                          │
│    TransferService · TransferManager      │
│              ChunkManager                │
└────────────────────┬─────────────────────┘
                     │
          ┌──────────┴──────────┐
          │                     │
┌─────────▼────────┐  ┌────────▼─────────┐
│  OrionProtocol   │  │     Storage      │
│                  │  │                  │
│ Serialization    │  │ File Access      │
│ Message Handling │  │ File Metadata    │
│ Data Structures  │  │ File Reading     │
└──────────────────┘  └──────────────────┘
```

The architecture separates HTTP request handling from file transfer logic and protocol-related operations.

**OrionProtocol** defines the communication rules, while OrionServer implements the server-side functionality required to support them.

## How It Works

The intended synchronization workflow consists of the following steps:

1. **Server administrator** installs and configures OrionServer alongside the Minecraft server.
2. **OrionServer** starts and exposes its HTTP API.
3. **Client** connects to the Minecraft server using its IP address and port.
4. **Client** requests server information through `/api/info`.
5. **Client** checks protocol compatibility and supported capabilities.
6. **Client** retrieves the modpack manifest through `/api/manifest`.
7. **Client** compares remote file metadata with local files.
8. **Client** requests missing or outdated files through the download API.
9. **OrionServer** processes the transfer request and provides the requested data.

The planned transfer mechanism uses chunk-based file transmission to support efficient downloads and file integrity verification.

## API Reference

All API endpoints use the `/api` prefix.

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/healthz` | GET | Checks server availability and health. |
| `/api/info` | GET | Returns server information, protocol version, compatibility, and supported capabilities. |
| `/api/manifest` | GET | Returns the current modpack manifest and file metadata. |
| `/api/download` | POST | Handles file download requests. |

### Health Check

`GET /api/healthz`

Used to check whether the server is available and responding to requests.

### Server Information

`GET /api/info`

Provides information required by clients before synchronization.

The response is designed to include:

- Server name and version.
- Protocol name and version.
- Supported client version range.
- Transfer configuration, including chunk size.
- Synchronization availability.

Example response structure (illustrative):

```json
{
  "name": "orion-mcx",
  "version": "1.0.0",
  "protocol": {
    "name": "OrionProtocol",
    "version": "1.0.0"
  },
  "compatibility": {
    "min_client_version": "1.0.0",
    "max_client_version": "1.0.0"
  },
  "transfer": {
    "chunk_size": 1048576
  },
  "synchronization": {
    "enabled": true
  }
}
```

The example illustrates the intended response structure. Actual fields and values depend on the server configuration and implementation.

### Manifest

`GET /api/manifest`

Provides information about files available for synchronization.

The manifest is intended to contain:

- File names and relative paths.
- File sizes.
- SHA-256 file hashes.
- Chunk hashes where applicable.
- Modpack metadata.

The manifest allows clients to identify missing or outdated files without downloading their entire contents.

### Download

`POST /api/download`

The endpoint responsible for handling file download requests.

The planned transfer implementation uses OrionProtocol and chunk-based transmission.

This approach is intended to support:

- Dividing files into smaller chunks.
- Individual chunk integrity verification.
- Efficient transfer of large files.
- Future transfer recovery and resumption.

## File Integrity

OrionServer uses SHA-256 for file integrity identification.

The file hashing model distinguishes between:

- **File hash** — SHA-256 hash of the complete file.
- **Chunk hashes** — Individual SHA-256 hashes of file chunks.

The chunk size is configurable. The current default is 1 MiB.

This allows clients to verify downloaded data and provides the foundation for reliable chunk-based synchronization.

## Configuration

OrionServer uses YAML configuration files.

Example configuration:

```yaml
server:
  host: "0.0.0.0"
  port: 8080

synchronization:
  enabled: true

mods:
  directory: "./test_server/mods"
```

### Configuration Options

| Option | Description |
|--------|-------------|
| `server.host` | IP address on which the HTTP server listens. |
| `server.port` | HTTP server port (1–65535). |
| `synchronization.enabled` | Enables or disables file synchronization. |
| `mods.directory` | Directory containing files available for synchronization. |

Configuration values are validated during initialization.

The server validates network addresses, port ranges, and the configured mod directory.

## Security and Validation

OrionServer is designed to operate as a directly accessible service alongside a Minecraft server.

Current development focuses on:

- **Configuration validation** — Prevents invalid server settings.
- **Request validation** — Validates incoming request parameters.
- **Path validation** — Helps prevent unauthorized file access.
- **SHA-256 integrity checks** — Provides file and chunk integrity verification.
- **Chunk size limits** — Restricts the maximum configured transfer chunk size.

The maximum supported chunk size is currently 16 MiB.

Additional protections, such as rate limiting and connection-level restrictions, may be introduced in future versions.

## Tech Stack

| Component | Technology |
|-----------|------------|
| Language | C++23 |
| HTTP Server | Boost.Beast |
| Networking | Boost.Asio |
| JSON | nlohmann/json |
| Configuration | yaml-cpp |
| Cryptography | OpenSSL |
| Build System | CMake |

## Requirements

- C++23 compatible compiler.
- CMake 3.31 or newer.
- Boost (Asio and Beast).
- OpenSSL.
- yaml-cpp.
- nlohmann/json.

## Build

### Linux

```bash
git clone https://github.com/Barkosss/OrionServer.git
cd OrionServer

cmake -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release

cmake --build build
```

### Windows

```cmd
git clone https://github.com/Barkosss/OrionServer.git
cd OrionServer

cmake -B build -G "Visual Studio 17 2022" -A x64

cmake --build build --config Release
```

Make sure all required dependencies are installed and available to CMake before building.

# Usage

OrionServer uses a YAML configuration file to define server settings and synchronization options.

By default, the server looks for `config.yaml` in the current working directory.

### Starting the server

**Linux:**
```bash
./build/OrionServer
```

**Windows:**
```powershell
build\Release\OrionServer.exe
```

### Specifying a configuration file

Use the `-c` or `--config` option to specify a custom configuration file:

```bash
./build/OrionServer --config ./config/server.yml
```

Short form:

```bash
./build/OrionServer -c ./config/server.yml
```

### Overriding the server port

Use the `-p` or `--port` option to override the port specified in the configuration file:

```bash
./build/OrionServer --port 9000
```

Short form:

```bash
./build/OrionServer -p 9000
```

You can combine command-line options:

```bash
./build/OrionServer --config ./config/server.yml --port 9000
```

**Port precedence:**
- If `--port` is specified, its value overrides `server.port` from the configuration file.
- Otherwise, the server uses `server.port` from the configuration file.

### Command-line options

| Option | Description |
|---|---|
| `-c`, `--config <path>` | Specify the configuration file path. |
| `-p`, `--port <port>` | Override the server port. Must be between `1` and `65535`. |
| `-h`, `--help` | Display available command-line options. |

To display help:

```bash
./build/OrionServer --help
```

### Configuration

Example `config.yaml`:

```yaml
server:
  host: "0.0.0.0"
  port: 8080

synchronization:
  enabled: true

mods:
  directory: "./mods"
```

The configuration file is validated during startup. If the file cannot be loaded or contains invalid settings, the server will terminate with an error message.

## Roadmap

- [x] HTTP server and routing.
- [x] YAML configuration loading.
- [x] Configuration validation.
- [x] Health check endpoint.
- [x] Server information endpoint.
- [x] Manifest endpoint registration.
- [x] Download endpoint registration.
- [ ] OrionProtocol specification.
- [ ] OrionProtocol server-side implementation.
- [ ] Binary message serialization and deserialization.
- [ ] Chunk-based file transfer.
- [ ] File integrity verification during transfer.
- [ ] Transfer recovery and resumption.
- [ ] Client-side protocol implementation.
- [ ] Orion SDK integration.
- [ ] Orion Launcher integration.

## License

MIT License.