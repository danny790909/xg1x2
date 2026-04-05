# XG1X2 MIB 手册与 SNMP 测试指南

**版本**: 1.0
**日期**: 2026-03-27
**面向**: NMS 集成工程师、网络管理员

---

## 1. MIB 文件

```mib
-- XG1X2-MIB: XG1X2 Optical Switch MIB
-- OID Root: 1.3.6.1.4.1.60401.1.100 (Micas Private Enterprise)
-- 文件: /mnt/UDISK/xg1x2/XG1X2-MIB.mib
```

MIB 文件位于设备 `/mnt/UDISK/xg1x2/XG1X2-MIB.mib`。

---

## 2. OID 列表

**OID 前缀**: `1.3.6.1.4.1.60401.1.100`

### 2.1 设备信息组 (device)

| OID | 对象名 | 类型 | 权限 | 说明 | 示例 |
|-----|--------|------|------|------|------|
| .1.1.1 | xg1x2DeviceStatus | Integer32 | RO | 设备状态：1=OK, 2=WARNING, 3=ERROR | `1` |
| .1.1.2 | xg1x2SwitchPort | Integer32 | **RW** | 当前光路：1=Port1, 2=Port2 | `1` |
| .1.1.3 | xg1x2SwitchCount | Counter32 | RO | 累计切换次数 | `42` |
| .1.1.4 | xg1x2DeviceModel | DisplayString | RO | 设备型号 | `"XG1X2-RM-1x2"` |
| .1.1.5 | xg1x2DeviceSerial | DisplayString | RO | 序列号 | `"XG1X2-20260327-001"` |
| .1.1.6 | xg1x2SoftwareVersion | DisplayString | RO | 软件版本 | `"1.0.5"` |
| .1.1.7 | xg1x2Uptime | Timeticks | RO | 运行时间（1/100秒） | `123456` |

### 2.2 告警组 (alarm)

| OID | 对象名 | 类型 | 权限 | 说明 |
|-----|--------|------|------|------|
| .2.1.1 | xg1x2AlarmSwitch | Integer32 | RO | 当前告警：0=Clear, 1=Port1, 2=Port2 |
| .2.1.2 | xg1x2AlarmSwitchClear | Integer32 | RO | 清除状态：0=Idle, 1=Cleared |

### 2.3 完整 OID 数值

```
1.3.6.1.4.1.60401.1.100.1.1.1   xg1x2DeviceStatus
1.3.6.1.4.1.60401.1.100.1.1.2   xg1x2SwitchPort
1.3.6.1.4.1.60401.1.100.1.1.3   xg1x2SwitchCount
1.3.6.1.4.1.60401.1.100.1.1.4   xg1x2DeviceModel
1.3.6.1.4.1.60401.1.100.1.1.5   xg1x2DeviceSerial
1.3.6.1.4.1.60401.1.100.1.1.6   xg1x2SoftwareVersion
1.3.6.1.4.1.60401.1.100.1.1.7   xg1x2Uptime
1.3.6.1.4.1.60401.1.100.2.1.1   xg1x2AlarmSwitch
1.3.6.1.4.1.60401.1.100.2.1.2   xg1x2AlarmSwitchClear
```

---

## 3. SNMP 测试命令

**设备地址**: 192.168.1.93（示例，请替换实际 IP）
**SNMP 端口**: 8116
**社区名**: public

### 3.1 GET 查询（读取数据）

```bash
# 查询当前光路（最常用）
snmpget -v 2c -c public -On 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.2

# 查询设备状态
snmpget -v 2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.1

# 查询设备型号
snmpget -v 2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.4

# 查询软件版本
snmpget -v 2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.6

# 查询切换次数
snmpget -v 2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.3

# 查询序列号
snmpget -v 2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.5
```

### 3.2 SET 设置（切换光路）

```bash
# 切换到 Port 1
snmpset -v 2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.2 i 1

# 切换到 Port 2
snmpset -v 2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.2 i 2
```

**预期输出**：
```
# 成功
 SNMPv2-SMI::enterprises.60401.1.100.1.1.2 = INTEGER: 1

# 失败（无效值）
Error in packet.
Reason: (badValue) The value given has the wrong type or value range.
```

### 3.3 WALK 遍历（查看所有 OID）

```bash
# 遍历所有设备信息 OID
snmpwalk -v 2c -c public -On 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1

# 遍历所有 OID（包括告警）
snmpwalk -v 2c -c public -On 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100

# 只遍历告警组
snmpwalk -v 2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.2.1
```

**预期输出示例**：
```
.1.3.6.1.4.1.60401.1.100.1.1.1 = INTEGER: 1
.1.3.6.1.4.1.60401.1.100.1.1.2 = INTEGER: 1
.1.3.6.1.4.1.60401.1.100.1.1.3 = Counter32: 15
.1.3.6.1.4.1.60401.1.100.1.1.4 = STRING: "XG1X2-RM-1x2"
.1.3.6.1.4.1.60401.1.100.1.1.5 = STRING: "XG1X2-20260327-001"
.1.3.6.1.4.1.60401.1.100.1.1.6 = STRING: "1.0.5"
.1.3.6.1.4.1.60401.1.100.1.1.7 = Timeticks: (1234567) 3:25:45.67
```

### 3.4 GETNEXT（顺序读取）

```bash
snmpgetnext -v 2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.1
# 返回: .1.3.6.1.4.1.60401.1.100.1.1.2 = INTEGER: 1
```

---

## 4. Trap（主动告警）

### 4.1 Trap 类型

| Trap OID | 名称 | 触发条件 |
|----------|------|---------|
| .200.1 | xg1x2SwitchNotification | 光路切换成功后 |
| .200.2 | xg1x2ColdStartNotification | 设备冷启动 |
| .200.3 | xg1x2ConfigChangeNotification | 配置变更 |

### 4.2 Trap 格式

```
SNMPv2-MIB::snmpTrapOID.0 = OID: xg1x2SwitchNotification
 enterprises.60401.1.100.200.1

# 绑定变量（光路切换时）：
 enterprises.60401.1.100.1.1.2 = INTEGER: 2  (当前端口)
 enterprises.60401.1.100.1.1.3 = Counter32: 16  (切换次数)
```

### 4.3 监控 Trap（Linux）

```bash
# 监听 UDP 162 端口（需要 root）
snmptrapd -f -Lo udp:162

# 带时间戳和十六进制显示
snmptrapd -f -Lo -Ot -d udp:162

# 指定本地地址监听
snmptrapd -f -Lo udp:162:192.168.1.100
```

### 4.4 Windows 监控（使用 LibreNMS / PRTG）

推荐使用以下免费工具测试 Trap 接收：

```bash
# Linux 测试 Trap 发送（从设备主动触发）
# 在设备上执行切换后，观察 NMS 是否收到 Trap

# 手动触发 Trap 测试（需要在设备上执行）
snmptrap -v 2c -c public 192.168.1.100:162 \
  "" 6 12345 "" \
  1.3.6.1.4.1.60401.1.100.1.1.2 i 1
```

---

## 5. Trap 目标配置

Trap 目标服务器配置在 `/mnt/UDISK/param/snmp_trap.cfg`：

```bash
host=192.168.1.100      # NMS 服务器 IP
port=162                 # Trap 接收端口
community=public         # 社区名
version=2c              # SNMPv2c
enabled=1               # 1=启用, 0=禁用
```

**修改后重启 SNMP Agent 生效**：

```bash
killall xg1x2_snmp_agent
python3 /mnt/UDISK/xg1x2/xg1x2_snmp_agent.py &
```

---

## 6. 常见问题

### Q1: snmpget 超时无响应
```bash
# 检查 SNMP Agent 是否运行
ps | grep xg1x2_snmp

# 检查端口是否监听
netstat -ulnp | grep 8116

# 检查防火墙
iptables -L -n | grep 8116
```

### Q2: snmpset 返回 noSuchName
- 确认 OID 正确：`xg1x2SwitchPort` 只有 `.1.1.2` 可写
- 确认社区名正确（需要读写权限通常用 private 或自定义 community）

### Q3: Trap 未收到
```bash
# 确认 snmptrapd 在监听
netstat -ulnp | grep 162

# 检查 Trap 配置文件 host 是否指向正确的 NMS IP
cat /mnt/UDISK/param/snmp_trap.cfg
```

---

## 7. 快速测试脚本

```bash
#!/bin/bash
# snmp_test.sh - SNMP 快速测试
HOST=192.168.1.93
PORT=8116
COMMUNITY=public
OID_PORT=1.3.6.1.4.1.60401.1.100.1.1.2

echo "=== 查询当前光路 ==="
snmpget -v 2c -c $COMMUNITY -On $HOST:$PORT $OID_PORT

echo "=== 切换到 Port 2 ==="
snmpset -v 2c -c $COMMUNITY $HOST:$PORT $OID_PORT i 2

echo "=== 验证切换结果 ==="
snmpget -v 2c -c $COMMUNITY -On $HOST:$PORT $OID_PORT

echo "=== 切换回 Port 1 ==="
snmpset -v 2c -c $COMMUNITY $HOST:$PORT $OID_PORT i 1

echo "=== WALK 所有 OID ==="
snmpwalk -v 2c -c $COMMUNITY -On $HOST:$PORT 1.3.6.1.4.1.60401.1.100.1.1
```
