# XG1X2 CLI 命令表

> 适用：xg1x2_cli_net（Telnet）、xg1x2_cli_serial（串口）  
> 固件版本：v1.0（commit df84ace）  
> 更新：2026-03-24

---

## 一、CLI 模式概述

| 模式 | 提示符 | 说明 |
|------|--------|------|
| 用户模式（User） | `hostname>` | 登录后默认进入，只能查看和进入特权 |
| 特权模式（Privilege） | `hostname#` | 可查看、可操作光开关、可升级 |
| 配置模式（Config） | `hostname(config)#` | 可修改系统配置 |
| 接口配置子模式（Config-If） | `hostname(config-if)#` | 配置 MGMT0 接口 |

### 模式切换

```
用户模式 ──privilege [密码]──> 特权模式 ──configure terminal──> 配置模式
  │                                │                              │
  │<───────── exit ───────────────┘<───────── exit ──────────────┘
  │
  └── exit ──> 断开连接
```

- **串口（Serial）**：物理接触启动后直接以 `root`（privilege 15）身份进入**特权模式**，无需登录。
- **Telnet/SSH（Net）**：登录时需要输入用户名+密码，通过 core 的 UDS 验证。

---

## 二、用户模式命令

> 提示符：`hostname>`

| 命令 | 说明 |
|------|------|
| `privilege [password]` | 进入特权模式（密码默认 `admin`） |
| `help` / `?` | 显示帮助 |
| `exit` / `quit` | 断开连接 |

### 隐藏命令

| 命令 | 说明 |
|------|------|
| `reset password` | 重置特权密码为默认值（`admin`），写入 `/mnt/UDISK/param/cli_passwd` |
| `reset user <用户名>` | 重置指定账户的登录密码为用户名本身（串口特权模式） |
| `reset factory` | 恢复出厂设置，删除所有配置文件并重启（串口特权模式） |

---

## 三、特权模式命令

> 提示符：`hostname#`

### 3.1 显示命令（display / show）

| 命令 | 说明 |
|------|------|
| `display version` | 显示设备版本信息 |
| `display current-configuration` | 显示当前运行配置 |
| `display startup-configuration` | 显示启动配置（持久化 JSON） |
| `display ip interface brief` | 显示 IP 接口摘要 |
| `display interface mgmt 0` | 显示 MGMT0 接口详细信息（IP、MAC、MTU） |
| `display system resources` | 显示 CPU / 内存使用情况 |
| `display optical-switch status` | 显示光开关状态（当前端口、切换次数、最近切换时间） |
| `display logging [page]` | 显示日志（page=1 为最新，最大 120 条） |
| `display ntp` | 显示 NTP 同步状态 |
| `display users` | 显示本地用户账户列表 |

### 3.2 光路控制

| 命令 | 说明 |
|------|------|
| `switch to port1` | 切换光路到 Port1 |
| `switch to port2` | 切换光路到 Port2 |

### 3.3 网络测试

| 命令 | 说明 |
|------|------|
| `ping <host> [count]` | Ping 测试（默认 4 个包） |
| `traceroute <host>` | 路由追踪（最多 30 跳） |
| `ssh <user@host> [command]` | SSH 远程连接（BatchMode，自动 known_hosts） |
| `telnet <host> [port]` | Telnet 远程连接（默认端口 23） |

### 3.4 配置管理

| 命令 | 说明 |
|------|------|
| `save memory` | 保存当前配置到 Flash（`/mnt/UDISK/param/config.json`） |
| `reload` / `reboot` | 重启系统 |
| `delete startup-configuration` | 恢复出厂设置 |

### 3.5 NTP / 时钟

| 命令 | 说明 |
|------|------|
| `ntp sync` | 立即触发一次 NTP 同步 |

### 3.6 固件升级

| 命令 | 说明 |
|------|------|
| `copy scp://[user@]host:/path/file [localname]` | 通过 SCP 下载固件包 |
| `copy tftp://host/path/file [localname]` | 通过 TFTP 下载固件包 |
| `verify [/sha256|/md5] <filename>` | 验证固件包（默认 SHA256） |
| `firmware apply <filename>` | 执行固件升级 |

### 3.7 模式切换

| 命令 | 说明 |
|------|------|
| `configure terminal` | 进入配置模式 |
| `end` | 返回特权模式 |
| `exit` | 退出登录（需重新连接） |

---

## 四、配置模式命令

> 提示符：`hostname(config)#`

### 4.1 系统全局配置

| 命令 | 说明 |
|------|------|
| `hostname <name>` | 设置主机名 |
| `privilege password [<pwd>]` | 设置特权密码（不填则保持不变） |

### 4.2 用户管理

| 命令 | 说明 |
|------|------|
| `username <name> privilege <0-15> secret <password>` | 创建/修改本地用户 |
| `no username <name>` | 删除本地用户 |
| `show users` | 显示本地用户列表 |

### 4.3 网络配置

| 命令 | 说明 |
|------|------|
| `interface mgmt 0` | 进入 MGMT0 接口配置子模式 |
| `ip default-gateway <ip>` | 设置默认网关 |

### 4.4 服务开关

| 命令 | 说明 |
|------|------|
| `service ssh` | 启用 SSH 服务 |
| `no service ssh` | 禁用 SSH 服务 |
| `service telnet` | 启用 Telnet 服务 |
| `no service telnet` | 禁用 Telnet 服务 |

### 4.5 NTP / 时钟

| 命令 | 说明 |
|------|------|
| `ntp server <address>` | 设置 NTP 服务器地址 |
| `ntp enable` | 启用 NTP 同步 |
| `no ntp enable` | 禁用 NTP 同步 |
| `clock timezone <tz>` | 设置时区（如 `Asia/Tokyo`、`UTC`） |

### 4.6 SNMP

| 命令 | 说明 |
|------|------|
| `snmp-agent community <community>` | 设置 SNMP Community |
| `snmp-agent trap host <ip> [port]` | 设置 SNMP Trap 接收地址（默认端口 162） |
| `no snmp-agent` | 禁用 SNMP Trap |

### 4.7 VLAN

| 命令 | 说明 |
|------|------|
| `vlan <vid>` | 创建 VLAN（VID 范围 1-4094） |
| `no vlan <vid>` | 删除 VLAN（不能删除默认 VLAN 1） |
| `switchport mode access` | 设置端口模式为 Access |
| `switchport mode trunk` | 设置端口模式为 Trunk |
| `switchport mode hybrid` | 设置端口模式为 Hybrid |
| `switchport access vlan <vid>` | 设置 Access VLAN |
| `switchport trunk allowed vlan <vid>` | 设置 Trunk 允许 VLAN |
| `switchport trunk native vlan <vid>` | 设置 Trunk Native VLAN |
| `display vlan` | 显示 VLAN 配置信息 |

### 4.8 配置显示

| 命令 | 说明 |
|------|------|
| `display version` | 显示版本 |
| `display system resources` | 显示系统资源 |
| `display ip interface brief` | 显示 IP 接口 |
| `display interface mgmt 0` | 显示 MGMT0 详情 |
| `display optical-switch status` | 显示光开关状态 |
| `display logging [page]` | 显示日志 |
| `display ntp` | 显示 NTP 状态 |

### 4.9 模式切换

| 命令 | 说明 |
|------|------|
| `end` | 返回特权模式 |
| `exit` | 退到特权模式 |

---

## 五、接口配置子模式命令

> 提示符：`hostname(config-if)#`

> 入口：`interface mgmt 0`

| 命令 | 说明 |
|------|------|
| `ip address <A.B.C.D> <M.M.M.M>` | 设置 IP 地址和子网掩码 |
| `no ip address` | 清除 IP 地址 |
| `no shutdown` | 启用接口（默认启用） |
| `shutdown` | 禁用接口 |
| `description <text>` | 设置接口描述 |
| `display ip interface brief` | 显示接口摘要 |
| `exit` | 退到配置模式 |
| `end` | 返回特权模式 |

---

## 六、隐藏命令汇总

| 命令 | 生效模式 | 触发条件 | 说明 |
|------|---------|---------|------|
| `reset password` | 用户模式 | Telnet/SSH 连接后未登录状态 | 将特权密码重置为默认 `admin` |
| `reset password` | 特权模式（Serial） | 串口连接时特权模式 | 将特权密码重置为 `admin` |
| `reset user <用户名>` | 特权模式（Serial） | 串口连接时特权模式 | 将指定账户登录密码重置为用户名 |
| `reset factory` | 特权模式（Serial） | 串口连接时特权模式 | 删除所有配置，重启 |
| `?` | 所有模式 | 任意位置 | 等同于 `help` |

---

## 七、默认账户与密码

### 登录账户（users 文件）

| 用户名 | 登录密码 | privilege | 登录后模式 | 进入特权 |
|--------|---------|-----------|-----------|---------|
| root | root | 15（≥10） | **直接进入特权** | 无需密码 |
| operator | operator | 5（<10） | 进入普通模式 | 需输入特权密码 |

### 特权切换密码

| 类型 | 默认值 | 配置文件 |
|------|--------|---------|
| 特权密码 | `admin` | `/mnt/UDISK/param/cli_passwd` |

---

## 八、升级流程（完整步骤）

```
# 1. 下载固件（异步，命令立即返回）
copy tftp://192.168.1.100/xg1x2_firmware.bin fw.bin

# 2. 验证固件（可选，不带 hash 参数默认 SHA256）
verify /sha256 fw.bin

# 3. 应用升级
firmware apply fw.bin

# 4. 确认后重启
reload
```

---

## 九、常见错误信息

| 错误信息 | 含义 |
|----------|------|
| `% Bad password` | 特权密码错误 |
| `% Unknown command: xxx` | 命令不存在 |
| `% Unknown display: xxx` | display 子命令不存在 |
| `% Access denied` | 登录失败（用户名或密码错误） |
| `% Download failed` | SCP/TFTP 下载失败 |
| `% Verify failed` | 固件校验失败 |
| `% Apply failed` | 固件应用失败 |

---

## 十、注意事项

1. **串口（Serial）** 连接后直接以 `root` privilege 15 进入特权模式，无需登录密码。
2. **Telnet** 连接后需要输入用户名+密码登录（由 core 的 UDS 验证）。
3. **保存配置**：`save memory` 将配置写入 `/mnt/UDISK/param/config.json`，重启后生效。
4. **恢复出厂**：`delete startup-configuration` 会清空配置并重启。
5. **光路切换**：`switch to port1/port2` 成功后 LED 会联动亮灭。
6. **ARM 板限制**：ping/traceroute 需要 Buildroot 配置 `iputils`（ping）或 `iputils`/`busybox`（traceroute）。
