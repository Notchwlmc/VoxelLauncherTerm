# VoxelTerm

**VoxelTerm** (repository: `VoxelLauncherTerm`) is an independent, open-source, terminal-based (TUI) launcher for **Minecraft: Java Edition**, written in C.

> **Disclaimer:** VoxelTerm is an independent third-party project. It is not affiliated with, endorsed by, or approved by Mojang Studios, Microsoft, or Minecraft. "Minecraft" is a trademark of Mojang Synergies AB.

## Features

- Official Microsoft account login via OAuth 2.0 Device Code Flow (public client, no client secret)
- Minecraft ownership verification through Xbox Live / XSTS and Minecraft Services API
- Retrieves verified Minecraft profile (UUID and username) and launches the locally installed official Minecraft: Java Edition client
- BMCLAPI and multiple mirror fallback for official game files
- SHA1 integrity verification for downloaded files
- Chinese / English bilingual interface
- Local configuration persistence
- Does not redistribute Minecraft game files or original assets

## Authentication & API Usage

VoxelTerm uses its own Microsoft Entra ID public client application:

- OAuth 2.0 Device Code Flow (`consumers` tenant, personal Microsoft accounts only)
- Xbox Live / XSTS authentication chain
- Minecraft Services API: entitlement verification, profile lookup, and session token retrieval
- No telemetry, no monetization, no collection or redistribution of user tokens

## Offline / Local Testing Note

An offline or development mode exists strictly for local testing and offline environments. It does **not** bypass official Minecraft ownership verification and is not intended to access official online-mode servers without a legitimate Microsoft/Minecraft account.

## Requirements

- C compiler (GCC / MinGW-w64)
- libcurl, cJSON
- Java (for launching Minecraft)

## Build

Linux / POSIX:

```bash
make
