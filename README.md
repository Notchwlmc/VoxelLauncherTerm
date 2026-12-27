# VoxelTerm

**VoxelTerm**（仓库名：`VoxelLauncherTerm`）是一个使用 C 语言编写、运行在终端（TUI）中的 **Minecraft: Java Edition** 启动器。

> **Disclaimer / 免责声明**  
> VoxelTerm is an independent third-party project. It is not affiliated with, endorsed by, or approved by Mojang Studios, Microsoft, or Minecraft.  
> VoxelTerm 是独立第三方项目，与 Mojang Studios、Microsoft 及 Minecraft 官方无任何关联、认可或背书关系。“Minecraft” 是 Mojang Synergies AB 的商标。

---

## Features / 功能特性

- **Microsoft 正版登录**：通过 OAuth 2.0 设备码流程（Device Code Flow）完成个人 Microsoft 账户登录，公共客户端，无客户端密钥
- **正版所有权验证**：经 Xbox Live / XSTS 认证链与 Minecraft Services API 核验游戏所有权
- **官方档案获取与启动**：获取官方 Minecraft 档案（UUID、用户名）与会话令牌，启动本地已安装的 Minecraft: Java Edition 客户端
- **多镜像源回退**：BMCLAPI 等多个镜像源自动回退下载官方游戏文件
- **完整性校验**：对下载文件进行 SHA1 完整性校验
- **双语界面**：中文 / English 双语 TUI
- **配置持久化**：配置保存至 `~/.mclot.conf`（Windows 下为 `%USERPROFILE%\.mclot.conf`）
- **多平台支持**：Windows（MinGW-w64 / MSYS2 UCRT64）与 Linux / POSIX
- **不分发游戏本体**：不重新分发 Minecraft 游戏文件或原版资源文件

---

## Authentication & API Usage / 认证与 API 使用

VoxelTerm 使用自己注册的 Microsoft Entra ID 公共客户端应用：

- OAuth 2.0 Device Code Flow（`consumers` 租户，仅个人 Microsoft 账户）
- Xbox Live / XSTS 认证链
- Minecraft Services API：所有权验证、档案查询、会话令牌获取
- 无遥测、无商业化、不收集或分发用户令牌

### Official Verification Requirement / 正版验证要求

Launching Minecraft: Java Edition through VoxelTerm requires signing in with a legitimate Microsoft account that owns Minecraft: Java Edition. The launcher verifies entitlement through official Mojang / Minecraft Services APIs before obtaining a launch session.

通过 VoxelTerm 启动 Minecraft: Java Edition 需要登录拥有该游戏的合法 Microsoft 账户。启动器在获取启动会话之前，会通过官方 Mojang / Minecraft Services API 验证游戏所有权。

VoxelTerm does not include, redistribute, or bypass official game files or official ownership verification.

VoxelTerm 不包含、不重新分发、也不绕过官方游戏文件或官方所有权验证。

### Offline / Local Testing Note / 离线与本地测试说明

Offline account and custom UUID options exist strictly for local testing and offline environments. They do **not** bypass official Minecraft ownership verification and are not intended to access official online-mode servers without a legitimate Microsoft / Minecraft account.

离线账号与自定义 UUID 选项仅用于本地测试与离线环境，**不会**绕过官方 Minecraft 所有权验证，也不用于在没有合法 Microsoft / Minecraft 账户的情况下访问官方在线模式服务器。

---

## Requirements / 依赖

- C 编译器（GCC / MinGW-w64）
- `libcurl`
- `cJSON`
- `pkg-config`
- `make`
- Java（启动 Minecraft 所需）

### Windows (MSYS2 UCRT64)

```bash
pacman -S --needed \
  mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-curl \
  mingw-w64-ucrt-x86_64-cjson \
  mingw-w64-ucrt-x86_64-pkgconf \
  make
