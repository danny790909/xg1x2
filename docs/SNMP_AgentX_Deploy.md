# XG1X2 SNMP 部署指南

## 方案一：Python 独立 Agent（当前验证通过）

### 原理

```
NMS(snmpget/snmpset) --> UDP:8116 --> xg1x2_snmp_agent.py --> UDS --> xg1x2_core
NMS(snmptrap listen)   <-- UDP:162  <-- snmptrapd <-- snmptrap 命令 <-- xg1x2_snmp_agent.py
```

### 文件清单

| 文件 | 用途 | 位置 |
|------|------|------|
| `snmp/tools/xg1x2_snmp_agent.py` | SNMP Agent 主程序 | `/mnt/UDISK/xg1x2/` |
| `core/bin/arm/xg1x2_core` | 核心服务 | `/mnt/UDISK/xg1x2/` |

### 依赖

- Python 3（标准库，无需 pip）
- `snmptrap` 命令（Buildroot net-snmp 包）
- UDS socket `/var/run/xg1x2/xg1x2_core.sock`

**零第三方依赖**，纯 Python 标准库。

### ARM Buildroot 配置

```
Target packages → Interpreter languages → Python → python3
Target packages → Networking → net-snmp → [✓] snmpd, snmpd-utils
```

### 部署步骤

**1. 复制文件到 ARM 板**

```bash
scp xg1x2_snmp_agent.py root@<board-ip>:/mnt/UDISK/xg1x2/
scp xg1x2_core root@<board-ip>:/mnt/UDISK/xg1x2/
```

**2. 启动顺序**

```bash
# 启动核心服务
/mnt/UDISK/xg1x2/xg1x2_core &

# 启动 SNMP Agent
python3 /mnt/UDISK/xg1x2/xg1x2_snmp_agent.py &
```

**3. 测试**

```bash
# 查询当前光路
snmpget -v 2c -c public <board-ip>:8116 1.3.6.1.4.1.99999.1.1.2

# 切换光路到 port 2
snmpset -v 2c -c public <board-ip>:8116 1.3.6.1.4.1.99999.1.1.2 i 2

# snmpwalk 所有 OID
snmpwalk -v 2c -c public <board-ip>:8116 1.3.6.1.4.1.99999.1.1

# 监控 Trap
snmptrapd -f -Lo udp:162
```

### MIB OID 列表

| OID | 名称 | 类型 | 权限 | 说明 |
|-----|------|------|------|------|
| 1.3.6.1.4.1.99999.1.1.1 | xg1x2DeviceStatus | Integer | RO | 1=OK, 3=ERROR |
| 1.3.6.1.4.1.99999.1.1.2 | xg1x2SwitchPort | Integer | **RW** | 1 或 2 |
| 1.3.6.1.4.1.99999.1.1.3 | xg1x2SwitchCount | Counter | RO | 切换次数 |
| 1.3.6.1.4.1.99999.1.1.4 | xg1x2DeviceModel | String | RO | 设备型号 |
| 1.3.6.1.4.1.99999.1.1.5 | xg1x2DeviceSerial | String | RO | 序列号 |
| 1.3.6.1.4.1.99999.1.1.6 | xg1x2SoftwareVersion | String | RO | 软件版本 |
| 1.3.6.1.4.1.99999.1.1.7 | xg1x2Uptime | Timeticks | RO | 运行时间(1/100秒) |

### Trap 配置

Trap 配置文件: `/mnt/UDISK/param/snmp_trap.cfg`

```
host=192.168.1.100      # NMS 服务器 IP
port=162                # Trap 端口
community=public        # 社区名
version=2c              # SNMPv2c
enabled=1               # 1=启用, 0=禁用
```

Trap 触发条件：光路切换成功后自动发送。

### 端口说明

- **SNMP Agent**: UDP 8116（NMS 查询）
- **Trap 接收**: UDP 162（snmptrapd）
- **UDS**: `/var/run/xg1x2/xg1x2_core.sock`

---

## 方案二：C AgentX 子代理（备选，代码已写好）

详见 `snmp/src/xg1x2_snmp.c`，基于 net-snmp 5.8 源码。

**编译**（ARM 交叉编译）:
```bash
NETSNMP_PREFIX=<sysroot>/usr/local/xg1x2-snmp \
    make ARCH=arm -C snmp
```

**部署**: 交叉编译后在 ARM 板上验证。

---

## 维护

### 查看 Agent 日志
```bash
# Agent 运行日志（stderr）
cat /tmp/agent.log
```

### 重启
```bash
killall xg1x2_snmp_agent
python3 /mnt/UDISK/xg1x2/xg1x2_snmp_agent.py &
```
