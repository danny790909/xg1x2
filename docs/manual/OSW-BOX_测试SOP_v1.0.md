# OSW-BOX 1×2 光开关设备 测试SOP

**文件编号**: OSW-BOX-SOP-001
**版本**: V1.0
**日期**: 2026-04-09
**设备型号**: OSW-BOX 1×2 光开关（XG1X2-RM-1x2）

---

## 目录

1. [测试目的与范围](#1-测试目的与范围)
2. [测试环境准备](#2-测试环境准备)
3. [设备初始状态确认](#3-设备初始状态确认)
4. [测试前准备：记录设备标签信息](#4-测试前准备记录设备标签信息)
5. [测试项目](#5-测试项目)
   - 5.1 [设备信息验证（型号/序列号/MAC地址）](#51-设备信息验证)
   - 5.2 [串口登录](#52-串口登录)
   - 5.3 [Telnet 登录](#53-telnet-登录)
   - 5.4 [特权模式切换](#54-特权模式切换)
   - 5.5 [设备版本查看](#55-设备版本查看)
   - 5.6 [系统资源查看](#56-系统资源查看)
   - 5.7 [网络连通性测试（Ping）](#57-网络连通性测试ping)
   - 5.8 [光路切换测试](#58-光路切换测试)
   - 5.9 [光路切换后重启保持测试](#59-光路切换后重启保持测试)
   - 5.10 [NTP 时间同步](#510-ntp-时间同步)
   - 5.11 [SNMP 查询测试](#511-snmp-查询测试)
   - 5.12 [SNMP SET 切换光路](#512-snmp-set-切换光路)
   - 5.13 [SNMP Trap 告警测试](#513-snmp-trap-告警测试)
   - 5.14 [用户管理与密码修改](#514-用户管理与密码修改)
   - 5.15 [网络初始化配置](#515-网络初始化配置)
   - 5.16 [恢复出厂设置](#516-恢复出厂设置)
6. [测试完成后回归初始值](#6-测试完成后回归初始值)
7. [测试记录总表](#7-测试记录总表)

---

## 1. 测试目的与范围

### 1.1 目的

验证 OSW-BOX 1×2 光开关设备在出厂默认状态下的各项功能是否正常工作，确认设备可正常交付使用。

### 1.2 适用范围

- 设备型号：XG1X2-RM-1x2
- 固件版本：V1.0.8 及以上
- 测试阶段：出厂检验 / 中间商验收 / 最终用户收货

---

## 2. 测试环境准备

### 2.1 测试设备与工具

| 序号 | 项目 | 说明 |
|------|------|------|
| 1 | 测试电脑 | Windows/Linux，带网络和串口 |
| 2 | 串口线 | USB转TTL串口线（115200, 8N1） |
| 3 | 网线 | Cat5e 及以上 |
| 4 | 直流电源 | 12V DC，功率 ≥ 10W |
| 5 | SNMP 测试工具 | Linux: `snmpwalk`/`snmpset`（net-snmp套件） |
| 6 | Telnet 客户端 | Windows: MobaXterm / PuTTY；Linux: `telnet` |
| 7 | 串口软件 | Windows: MobaXterm；Linux: `minicom` 或 `screen` |
| 8 | NTP 服务器（可选） | 用于 NTP 同步测试 |

### 2.2 设备默认参数

| 参数 | 默认值 |
|------|--------|
| 管理 IP | 192.168.1.90 |
| 子网掩码 | 255.255.255.0 |
| 默认网关 | 192.168.5.1 |
| Telnet 端口 | 8023 |
| SNMP 端口 | 8116 |
| SNMP Community | public |
| 用户名（特权） | root |
| 密码（特权） | root |
| 用户名（操作） | operator |
| 密码（操作） | operator |
| 初始光路 | Port 1 |
| 时区 | Asia/Tokyo |

### 2.3 测试电脑网络配置

将测试电脑的 IP 设置为与设备同一网段（默认 192.168.1.x），例如：

```
IP 地址:   192.168.1.100
子网掩码:  255.255.255.0
网关:      192.168.1.1
```

---

## 3. 设备初始状态确认

在开始测试前，请先确认设备处于出厂状态：

1. 设备上电，观察前面板指示灯：
   - **Power LED**（绿色）：上电后亮起
   - **Run LED**（绿色）：1Hz 闪烁（正常运行）
   - **Port1 LED**（绿色）：光路在 Port1 时亮
   - **Port2 LED**（绿色）：光路在 Port2 时亮
2. 等待 30 秒，让系统完全启动
3. 用串口或 Telnet 连接设备，确认可正常登录

---

## 4. 测试前准备：记录设备标签信息

**目的**：验证设备实物标签与软件读取信息是否一致。

### 4.1 读取设备标签（实物）

观察设备前面板或侧面标签，记录以下信息：

| 项目 | 标签值（实物） |
|------|---------------|
| 设备型号 | |
| 序列号（Serial No.） | |
| MAC 地址 | |
| 生产日期 | |

### 4.2 读取设备信息（软件）

通过串口或 Telnet 登录设备，执行以下命令：

```
Micas# display version
```

记录命令输出：

```
  Device Model:    _______________
  Hardware Ver:   _______________
  Software Ver:   _______________
  Bootloader Ver: ______________
  Serial Number:  _______________
  MAC Address:    _______________
```

### 4.3 比对验证

| 检查项 | 标签值 | 软件值 | 是否一致 |
|--------|--------|--------|----------|
| 设备型号 | | | □ 是 □ 否 |
| 序列号 | | | □ 是 □ 否 |
| MAC 地址 | | | □ 是 □ 否 |

> **注意**：如果软件读取的 Device Model 显示为 "Unknown"，请检查 UBoot 环境变量是否已正确配置产品型号（联系技术支持）。

---

## 5. 测试项目

---

### 5.1 设备信息验证

**测试目的**：确认设备标签信息与系统读取信息一致。

**操作步骤**：

1. 完成第 4 节"测试前准备"的操作，记录并比对标签信息。
2. 执行 `display version` 命令，确认 Device Model / Serial Number / MAC Address 均正确显示。

**预期结果**：
- ✅ Device Model 显示实际设备型号（如 XG1X2-RM-1x2）
- ✅ Serial Number 显示实际序列号
- ✅ MAC Address 显示实际 MAC 地址
- ✅ 无乱码或 "Unknown"

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.2 串口登录

**测试目的**：验证通过串口 CLI 登录设备的功能。

**操作步骤**：

1. 将串口线一端连接设备 console 口，另一端连接测试电脑 USB 口。
2. 打开串口软件（如 MobaXterm），配置参数：
   - 波特率（Baud Rate）：**115200**
   - 数据位（Data Bits）：**8**
   - 停止位（Stop Bits）：**1**
   - 校验位（Parity）：**None**
   - 流控制（Flow Control）：**None**
3. 按 **Enter** 键，出现登录提示：

```
XG1X2 Optical Switch
Username:
```

4. 输入用户名 `operator`，按 Enter：

```
Username: operator
Password:
```

5. 输入密码 `operator`，按 Enter（密码不显示）：

```
User mode. Type 'privilege' to enter privilege mode.
Micas>
```

**预期结果**：
- ✅ 串口连接正常，无乱码
- ✅ 显示登录提示符 `Username:`
- ✅ 输入密码时无回显（不显示字符）
- ✅ 登录后显示 `Micas>` 提示符

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.3 Telnet 登录

**测试目的**：验证通过 Telnet 远程管理设备的功能。

**操作步骤**：

1. 确认测试电脑 IP 与设备 IP（默认 192.168.1.90）在同一网段。
2. 在测试电脑上执行 Telnet 连接：

```bash
# Linux / Windows PowerShell
telnet 192.168.1.90 8023
```

或使用 MobaXterm / PuTTY，连接参数：
- Host: `192.168.1.90`
- Port: `8023`
- Connection type: Telnet

3. 连接成功后，显示：

```
XG1X2 Optical Switch
Username:
```

4. 输入用户名 `root`，按 Enter；输入密码 `root`，按 Enter：

```
User mode. Type 'privilege' to enter privilege mode.
Micas>
```

**预期结果**：
- ✅ Telnet 连接成功（3秒内响应）
- ✅ 显示欢迎信息和登录提示
- ✅ 用户名/密码验证成功

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.4 特权模式切换

**测试目的**：验证从普通用户模式切换到特权（Privilege）模式。

**操作步骤**：

1. 在 User mode 提示符 `Micas>` 下，输入 `privilege`，按 Enter：

```
Micas> privilege
Password:
```

2. 输入特权密码 `root`，按 Enter：

```
Micas#
```

> **注意**：输入密码时字符不显示，属正常现象。

**预期结果**：
- ✅ 输入 `privilege` 后出现 `Password:` 提示
- ✅ 输入正确密码后提示符变为 `Micas#`
- ✅ 提示符中包含 `#`（表示特权模式）

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.5 设备版本查看

**测试目的**：验证设备版本信息显示正常。

**操作步骤**：

在 `Micas#` 提示符下执行：

```
Micas# display version
```

**预期结果示例**：

```
  Device Model:    XG1X2-RM-1x2
  Hardware Ver:    1.0
  Software Ver:    1.0.8
  Bootloader Ver:  1.0.0
  Serial Number:   XG1X2-20260409-001
  MAC Address:     80:BA:16:01:A3:A4
```

- ✅ 显示完整版本信息
- ✅ Device Model / Serial Number / MAC 与标签一致
- ✅ 无乱码或 "Unknown"

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.6 系统资源查看

**测试目的**：验证系统资源（CPU/内存/运行时间）显示正常。

**操作步骤**：

```
Micas# display system resources
```

**预期结果示例**：

```
  CPU Usage:       1.5%
  Memory:          8.2 MB / 64.0 MB (12.8% used)
  Power:           OK
  Uptime:          0 days 0:00:35
  Firmware:        XG1X2 1.0.8
  Device:          XG1X2-RM-1x2
```

- ✅ CPU/内存使用率合理（< 50%）
- ✅ Power 显示 OK
- ✅ Uptime 为自本次启动后的时间
- ✅ Device 字段显示正确型号（非 Unknown）

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.7 网络连通性测试（Ping）

**测试目的**：验证设备网络连通性。

**操作步骤**：

1. 确认测试电脑 IP（如 192.168.1.100），确保与设备 IP（默认 192.168.1.90）同一网段且网络互通。
2. 在设备上 Ping 测试电脑：

```
Micas# ping 192.168.1.100
PING 192.168.1.100: 56 data bytes
64 bytes from 192.168.1.100: seq=0 ttl=64 time=1.234 ms
64 bytes from 192.168.1.100: seq=1 ttl=64 time=0.876 ms
64 bytes from 192.168.1.100: seq=2 ttl=64 time=1.102 ms
64 bytes from 192.168.1.100: seq=3 ttl=64 time=0.989 ms

--- 192.168.1.100 ping statistics ---
4 packets transmitted, 4 received, 0% packet loss
```

**预期结果**：
- ✅ Ping 成功，收到响应
- ✅ 无丢包（0% packet loss）
- ✅ 延迟正常（< 10ms，同一局域网）

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.8 光路切换测试

**测试目的**：验证光路切换功能及 LED 指示灯联动。

#### 5.8.1 查看当前光路状态

```
Micas# display optical-switch status
```

记录当前 Port 值（如 Port: 1）。

#### 5.8.2 切换到 Port 2

```
Micas# switch to port2
Switch to port 2 OK

Micas# display optical-switch status
  Optical Switch Status
  =======================
  Port:          2 (ACTIVE)
  Status:        OK
  Switch Count:  XXXX
  Last Switch:   2026-04-09 HH:MM:SS
```

**观察**：Port2 LED（绿色）亮起，Port1 LED 熄灭。

#### 5.8.3 切换回 Port 1

```
Micas# switch to port1
Switch to port 1 OK
```

**观察**：Port1 LED（绿色）亮起，Port2 LED 熄灭。

**预期结果**：
- ✅ `switch to port2` 执行成功，显示 "Switch to port 2 OK"
- ✅ 切换后 `display optical-switch status` 显示 Port: 2
- ✅ 切换后 Switch Count 递增
- ✅ LED 指示灯与光路同步（Port1 LED ↔ Port2 LED 正确切换）
- ✅ 切换回 Port 1 后状态同样正确

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.9 光路切换后重启保持测试

**测试目的**：验证设备重启后光路位置保持不变（掉电记忆功能）。

#### 测试步骤

1. **记录初始光路**

```
Micas# switch to port2
Micas# display optical-switch status
```

记录：Port = 2，Switch Count = N

2. **重启设备**

```
Micas# reload
```

3. **等待设备重启完成**（约 30 秒），Power LED 和 Run LED 正常亮起闪烁。

4. **重新登录并检查光路状态**

```
Micas> privilege
Password: root

Micas# display optical-switch status
```

5. **观察**：
   - 光路是否仍为 Port 2
   - Switch Count 是否仍为 N（重启后不变）
   - Port2 LED 是否亮起

#### 再次切换后重启（交叉验证）

6. 切换到 Port 1，重启，验证同样保持。

**预期结果**：
- ✅ 重启后光路保持为 Port 2（重启前切换到的端口）
- ✅ Switch Count 在重启后不变
- ✅ Port2 LED 与显示状态一致

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.10 NTP 时间同步

**测试目的**：验证设备可从 NTP 服务器同步时间。

> **注意**：NTP 功能需要设备可访问互联网。若测试环境无外网，可跳过本测试项。

**操作步骤**：

1. **查看 NTP 当前状态**

```
Micas# display ntp
```

记录初始状态（默认未配置）。

2. **配置 NTP 服务器**（进入配置模式）

```
Micas# configure terminal
Micas(config)# ntp server pool.ntp.org
NTP server set to pool.ntp.org
Use 'ntp sync' to synchronize now.

Micas(config)# end
```

3. **触发同步**

```
Micas# ntp sync
NTP sync triggered...
(等待约 5-10 秒)
```

4. **查看同步结果**

```
Micas# display ntp
```

**预期结果**：
- ✅ NTP Server 显示配置的服务器地址
- ✅ Synced 显示 Yes（如果无外网连接则显示 No，属正常）
- ✅ 显示正确的时区（Asia/Tokyo）
- ✅ Last Sync 时间已更新

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.11 SNMP 查询测试

**测试目的**：验证通过 SNMP 协议查询设备状态。

#### 测试准备

在测试电脑（Linux）上安装 SNMP 工具：

```bash
# Debian/Ubuntu
sudo apt-get install snmp snmp-mibs-downloader

# CentOS/RHEL
sudo yum install net-snmp-utils
```

#### 测试步骤

1. **查询当前光路端口**（OID: 1.3.6.1.4.1.60401.1.100.1.1.2）

```bash
snmpget -v 2c -c public 192.168.1.90:8116 1.3.6.1.4.1.60401.1.100.1.1.2
```

预期响应：

```
iso.3.6.1.4.1.60401.1.100.1.1.2 = INTEGER: 1
```
（返回 1 = Port1，2 = Port2）

2. **查询设备型号**（OID: 1.3.6.1.4.1.60401.1.100.1.1.4）

```bash
snmpget -v 2c -c public 192.168.1.90:8116 1.3.6.1.4.1.60401.1.100.1.1.4
```

预期响应：

```
iso.3.6.1.4.1.60401.1.100.1.1.4 = STRING: "XG1X2-RM-1x2"
```

3. **查询序列号**（OID: 1.3.6.1.4.1.60401.1.100.1.1.5）

```bash
snmpget -v 2c -c public 192.168.1.90:8116 1.3.6.1.4.1.60401.1.100.1.1.5
```

4. **WALK 遍历所有对象**

```bash
snmpwalk -v 2c -c public 192.168.1.90:8116 1.3.6.1.4.1.60401.1.100.1.1
```

预期输出包含 7 个对象：

| OID 末尾 | 对象名 | 示例值 |
|----------|--------|--------|
| .1 | DeviceStatus | INTEGER: 1 |
| .2 | SwitchPort | INTEGER: 1 |
| .3 | SwitchCount | Counter32: XX |
| .4 | DeviceModel | STRING: "XG1X2-RM-1x2" |
| .5 | DeviceSerial | STRING: "XG1X2-XXXXXXXX-XXX" |
| .6 | SoftwareVersion | STRING: "1.0.8" |
| .7 | Uptime | Timeticks: XXXX |

**预期结果**：
- ✅ GET 查询成功，返回正确数据类型
- ✅ WALK 返回所有 7 个对象
- ✅ 值与 `display version` 命令输出一致
- ✅ 无 SNMP Error（noSuchName 等）

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.12 SNMP SET 切换光路

**测试目的**：验证通过 SNMP SET 命令远程控制光路切换。

**操作步骤**：

1. **记录切换前状态**

```bash
# 查询当前端口和切换次数
snmpget -v 2c -c public 192.168.1.90:8116 1.3.6.1.4.1.60401.1.100.1.1.2
snmpget -v 2c -c public 192.168.1.90:8116 1.3.6.1.4.1.60401.1.100.1.1.3
```

记录当前 Port 和 Switch Count（N）。

2. **通过 SNMP SET 切换到 Port 2**

```bash
snmpset -v 2c -c public 192.168.1.90:8116 1.3.6.1.4.1.60401.1.100.1.1.2 i 2
```

预期响应：

```
iso.3.6.1.4.1.60401.1.100.1.1.2 = INTEGER: 2
```

3. **验证**

```bash
snmpget -v 2c -c public 192.168.1.90:8116 1.3.6.1.4.1.60401.1.100.1.1.3
```

预期：Switch Count = N+1

4. **通过 SNMP SET 切换回 Port 1**

```bash
snmpset -v 2c -c public 192.168.1.90:8116 1.3.6.1.4.1.60401.1.100.1.1.2 i 1
```

**预期结果**：
- ✅ SET 命令成功执行（返回新值）
- ✅ Switch Count 递增
- ✅ 设备上 LED 指示灯同步变化
- ✅ SET 无效值（如 SET 3）返回错误

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.13 SNMP Trap 告警测试

**测试目的**：验证设备主动发送 SNMP Trap 告警的功能。

#### 测试准备

在测试电脑（Linux）上启动 Trap 监听：

```bash
snmptrapd -f -Lo udp:162 &
```

#### 测试步骤

1. **启动 Trap 监听**，命令执行后进入等待状态（不退出）。

2. **触发 Trap**：通过 CLI 切换光路

```
Micas# switch to port2
```

3. **观察 NMS 端（测试电脑）**，应收到 Trap 通知。

**预期 Trap 通知格式示例**：

```
2026-04-09 HH:MM:SS 192.168.1.90 [udp:162]:
iso.3.6.1.4.1.60401.1.100.200.1  [xg1x2SwitchNotification]
  iso.3.6.1.4.1.60401.1.100.1.1.2 = INTEGER: 2
  iso.3.6.1.4.1.60401.1.100.1.1.3 = Counter32: XX
```

**预期结果**：
- ✅ 光路切换后 NMS 收到 Trap（5 秒内）
- ✅ Trap 包含当前端口号（Port=2）
- ✅ Trap 包含切换计数

> **注意**：Trap 功能需要在配置中设置 Trap 目标主机。若 Trap 未收到，检查 `snmp_trap.cfg` 配置文件。

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.14 用户管理与密码修改

**测试目的**：验证用户管理和密码修改功能。

#### 5.14.1 查看在线用户

```
Micas# show users
```

**预期输出**：

```
User             Privilege  Status
--------------------------------------
root             15         active
operator         5          active
```

#### 5.14.2 修改特权密码

```
Micas# password root
Changing password for root
New password: ********
Confirm: ********
Password changed successfully
```

> **注意**：测试完成后需恢复默认密码，见第 6 节。

#### 5.14.3 验证新密码

退出并重新登录，确认新密码有效。

**预期结果**：
- ✅ `show users` 正确显示用户名和权限级别
- ✅ 密码修改成功，无乱码
- ✅ 新密码可正常登录

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.15 网络初始化配置

**测试目的**：验证设备 IP 地址可通过 CLI 修改并保存。

#### 测试步骤

1. **进入配置模式**

```
Micas# configure terminal
Micas(config)#
```

2. **配置管理接口 IP**

```
Micas(config)# interface mgmt 0
Micas(config-if)# ip address 192.168.5.88 255.255.255.0
IP address set to 192.168.5.88/255.255.255.0
```

3. **配置默认网关**

```
Micas(config-if)# end
Micas(config)# ip default-gateway 192.168.5.1
```

4. **保存配置**

```
Micas# save memory
Configuration saved.
```

5. **验证配置**

```
Micas# display current-configuration
```

确认输出包含：

```
interface mgmt 0
 ip address 192.168.5.88 255.255.255.0
ip default-gateway 192.168.5.1
```

6. **测试新 IP 连通性**

用新 IP 登录 Telnet：

```
telnet 192.168.5.88 8023
```

> **注意**：测试完成后需恢复默认 IP，见第 6 节。

**预期结果**：
- ✅ IP 地址设置成功
- ✅ 网关设置成功
- ✅ 配置保存后重启不丢失
- ✅ 新 IP 可正常 Telnet 登录

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

### 5.16 恢复出厂设置

**测试目的**：验证设备可执行恢复出厂设置（清除所有配置）。

#### 测试步骤

```
Micas# delete startup-configuration
This will delete all configuration and reset to factory defaults.
Continue? [Y/N]: Y
Configuration deleted. Please reboot.
```

#### 重启设备

```
Micas# reload
```

#### 验证

重启后登录，检查：

- IP 是否恢复为默认 192.168.1.90
- 光路是否恢复为 Port 1
- 用户密码是否恢复为 root/root
- NTP 配置是否清除

```
Micas# display current-configuration
Micas# display optical-switch status
```

**预期结果**：
- ✅ 所有配置恢复为出厂默认值
- ✅ IP = 192.168.1.90
- ✅ 光路 = Port 1
- ✅ 密码 = root/root
- ✅ 无残留测试数据

**实际结果**: ___________________  **通过**: □ 是 □ 否

---

## 6. 测试完成后回归初始值

完成所有测试后，执行以下操作将设备恢复到出厂默认状态：

### 6.1 恢复光路

```
Micas# switch to port1
```

### 6.2 恢复网络配置

```
Micas# configure terminal
Micas(config)# interface mgmt 0
Micas(config-if)# ip address 192.168.5.88 255.255.255.0
Micas(config-if)# end
Micas(config)# ip default-gateway 192.168.5.1
Micas(config)# end
```

### 6.3 保存配置

```
Micas# save memory
Configuration saved.
```

### 6.4 恢复默认密码

```
Micas# password root
Changing password for root
New password: root
Confirm: root
Password changed successfully
```

### 6.5 回归值确认清单

| 参数 | 期望值 | 实际值 | 确认 |
|------|--------|--------|------|
| 光路位置 | Port 1 | | □ |
| IP 地址 | 192.168.5.88 | | □ |
| 子网掩码 | 255.255.255.0 | | □ |
| 默认网关 | 192.168.5.1 | | □ |
| Telnet 端口 | 8023 | | □ |
| SNMP 端口 | 8116 | | □ |
| 特权密码 | root | | □ |
| NTP 配置 | 清除 | | □ |

---

## 7. 测试记录总表

### 7.1 设备基本信息

| 项目 | 内容 |
|------|------|
| 设备型号 | |
| 序列号 | |
| MAC 地址 | |
| 硬件版本 | |
| 软件版本 | |
| Bootloader 版本 | |
| 测试日期 | |
| 测试人 | |

### 7.2 测试结果汇总

| 序号 | 测试项 | 预期结果 | 实际结果 | 通过 | 备注 |
|------|--------|---------|---------|------|------|
| T1 | 设备信息验证（标签比对） | 型号/序列号/MAC 与标签一致 | | □ 是 □ 否 | |
| T2 | 串口登录 | 正常显示登录提示，登录成功 | | □ 是 □ 否 | |
| T3 | Telnet 登录 | 3秒内连接成功，登录成功 | | □ 是 □ 否 | |
| T4 | 特权模式切换 | 输入密码后提示符变为 Micas# | | □ 是 □ 否 | |
| T5 | display version | 显示正确型号/序列号/MAC | | □ 是 □ 否 | |
| T6 | display system resources | CPU/内存正常，Device字段正确 | | □ 是 □ 否 | |
| T7 | Ping 连通性测试 | 0% 丢包，延迟 < 10ms | | □ 是 □ 否 | |
| T8 | 光路切换 Port1→Port2 | LED 联动，状态正确显示 | | □ 是 □ 否 | |
| T9 | 光路切换 Port2→Port1 | LED 联动，状态正确显示 | | □ 是 □ 否 | |
| T10 | 重启后光路保持 | 重启后仍为 Port 2 | | □ 是 □ 否 | |
| T11 | NTP 时间同步（可选） | Synced=Yes 或 No（无外网） | | □ 是 □ 否 | |
| T12 | SNMP GET 查询 | 7个对象全部返回正确值 | | □ 是 □ 否 | |
| T13 | SNMP WALK 遍历 | 完整返回所有 OID | | □ 是 □ 否 | |
| T14 | SNMP SET 切换光路 | 切换成功，Count 递增 | | □ 是 □ 否 | |
| T15 | SNMP Trap 告警 | 切换后5秒内收到 Trap | | □ 是 □ 否 | |
| T16 | show users | 显示 root/operator 用户 | | □ 是 □ 否 | |
| T17 | 密码修改 | 密码修改成功，新密码可用 | | □ 是 □ 否 | |
| T18 | IP 配置修改 | 新 IP 可 Telnet 登录 | | □ 是 □ 否 | |
| T19 | 恢复出厂设置 | 所有配置恢复默认值 | | □ 是 □ 否 | |
| T20 | 回归初始值确认 | 6项参数全部恢复 | | □ 是 □ 否 | |

### 7.3 问题记录

| 序号 | 问题描述 | 严重程度 | 发现时间 | 处理方式 | 处理结果 |
|------|---------|---------|---------|---------|---------|
| 1 | | □ 严重 □ 一般 □ 轻微 | | | □ 已解决 □ 待处理 |
| 2 | | □ 严重 □ 一般 □ 轻微 | | | □ 已解决 □ 待处理 |
| 3 | | □ 严重 □ 一般 □ 轻微 | | | □ 已解决 □ 待处理 |

### 7.4 测试结论

□ **通过** — 设备可正常交付
□ **有条件通过** — 以下问题待解决后交付：___________________
□ **不通过** — 以下关键问题需返厂处理：___________________

---

**测试人签名**: ________________  **日期**: ________________
**复核人签名**: ________________  **日期**: ________________

---

## 附录

### 附录 A：SNMP OID 参考表

| OID | 对象名 | 访问权限 | 数据类型 | 说明 |
|-----|--------|---------|---------|------|
| 1.3.6.1.4.1.60401.1.100.1.1.1 | xg1x2DeviceStatus | RO | INTEGER | 设备状态（1=OK） |
| 1.3.6.1.4.1.60401.1.100.1.1.2 | xg1x2SwitchPort | RW | INTEGER | 光路端口（1=Port1, 2=Port2） |
| 1.3.6.1.4.1.60401.1.100.1.1.3 | xg1x2SwitchCount | RO | Counter32 | 切换次数累计 |
| 1.3.6.1.4.1.60401.1.100.1.1.4 | xg1x2DeviceModel | RO | STRING | 设备型号 |
| 1.3.6.1.4.1.60401.1.100.1.1.5 | xg1x2DeviceSerial | RO | STRING | 设备序列号 |
| 1.3.6.1.4.1.60401.1.100.1.1.6 | xg1x2SoftwareVersion | RO | STRING | 软件版本 |
| 1.3.6.1.4.1.60401.1.100.1.1.7 | xg1x2Uptime | RO | Timeticks | 系统运行时间 |

### 附录 B：CLI 命令速查

| 命令 | 模式 | 说明 |
|------|------|------|
| `privilege` | User | 进入特权模式 |
| `display version` | Privilege | 查看版本信息 |
| `display system resources` | Privilege | 查看系统资源 |
| `display optical-switch status` | Privilege | 查看光路状态 |
| `display ntp` | Privilege | 查看 NTP 状态 |
| `display current-configuration` | Privilege | 查看当前配置 |
| `display interface mgmt 0` | Privilege | 查看 MGMT0 接口 |
| `show users` | Privilege | 查看本地用户 |
| `switch to port1` / `switch to port2` | Privilege | 切换光路 |
| `ping <host>` | Privilege | Ping 测试 |
| `configure terminal` | Privilege | 进入配置模式 |
| `interface mgmt 0` | Config | 进入接口配置 |
| `ip address <ip> <mask>` | Config-If | 设置 IP 地址 |
| `ip default-gateway <ip>` | Config | 设置默认网关 |
| `ntp server <addr>` | Config | 配置 NTP 服务器 |
| `snmp-agent community <name>` | Config | 设置 SNMP Community |
| `snmp-agent trap host <ip>` | Config | 设置 Trap 目标 |
| `save memory` | Privilege | 保存配置到 Flash |
| `delete startup-configuration` | Privilege | 恢复出厂设置 |
| `reload` | Privilege | 重启设备 |
| `exit` | All | 退出当前模式/断开连接 |

---

*文档结束*
