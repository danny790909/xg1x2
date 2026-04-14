# XG1X2 MIB Manual and SNMP Testing Guide

**Version**: 1.0
**Date**: 2026-04-14
**Audience**: NMS Integration Engineers, Network Administrators

---

## 1. MIB File

```mib
-- XG1X2-MIB: XG1X2 Optical Switch MIB
-- OID Root: 1.3.6.1.4.1.60401.1.100 (Micas Private Enterprise)
-- File: XG1X2-MIB.mib
```

The MIB file on the device is located at `/mnt/UDISK/xg1x2/XG1X2-MIB.mib`.

---

## 2. OID Reference

**OID Prefix**: `1.3.6.1.4.1.60401.1.100`

### 2.1 Device Information Group (device)

> Prefix: `1.3.6.1.4.1.60401.1.100.1.1`

| OID | Object Name | Type | Access | Description | Example |
|-----|-------------|------|--------|-------------|---------|
| `.1.1.1` | xg1x2DeviceStatus | Integer32 | RO | Device status: 1=OK, 0=ERROR | `1` |
| `.1.1.2` | xg1x2SwitchPort | Integer32 | **RW** | Current optical path: 1=Port1, 2=Port2, 0=Error | `1` |
| `.1.1.3` | xg1x2DeviceModel | DisplayString | RO | Device model | `"OSW-BOX-1U-A"` |
| `.1.1.4` | xg1x2DeviceSerial | DisplayString | RO | Serial number | `"M105011366"` |
| `.1.1.5` | xg1x2SoftwareVersion | DisplayString | RO | Software version | `"1.0.0"` |
| `.1.1.6` | xg1x2Uptime | Integer32 | RO | Device uptime (seconds) | `3600` |

### 2.2 Trap / Alarm Group (alarm)

> The following OIDs are used **only for Trap notifications** and are not queryable as data objects.
> NMS distinguishes Trap types via the `snmpTrapOID.0` field.

| Trap OID | Name | Trigger Condition |
|----------|------|------------------|
| `.2.1.1` | xg1x2Sw1On | Optical path switched to Port1 |
| `.2.1.2` | xg1x2Sw2On | Optical path switched to Port2 |
| `.2.1.3` | xg1x2Sw1Unintended | Unintended switch to Port1 (not triggered by CLI command) |
| `.2.1.4` | xg1x2Sw2Unintended | Unintended switch to Port2 (not triggered by CLI command) |
| `.2.1.5` | xg1x2PowerOn | Device cold start |

### 2.3 Complete OID Reference

```
1.3.6.1.4.1.60401.1.100.1.1.1   xg1x2DeviceStatus       (Device Status)
1.3.6.1.4.1.60401.1.100.1.1.2   xg1x2SwitchPort         (Current Port, Read/Write)
1.3.6.1.4.1.60401.1.100.1.1.3   xg1x2DeviceModel        (Device Model)
1.3.6.1.4.1.60401.1.100.1.1.4   xg1x2DeviceSerial       (Serial Number)
1.3.6.1.4.1.60401.1.100.1.1.5   xg1x2SoftwareVersion    (Software Version)
1.3.6.1.4.1.60401.1.100.1.1.6   xg1x2Uptime            (Uptime in Seconds)

1.3.6.1.4.1.60401.1.100.2.1.1   xg1x2Sw1On             (Trap: Switched to Port1)
1.3.6.1.4.1.60401.1.100.2.1.2   xg1x2Sw2On             (Trap: Switched to Port2)
1.3.6.1.4.1.60401.1.100.2.1.3   xg1x2Sw1Unintended     (Trap: Unintended Switch to Port1)
1.3.6.1.4.1.60401.1.100.2.1.4   xg1x2Sw2Unintended     (Trap: Unintended Switch to Port2)
1.3.6.1.4.1.60401.1.100.2.1.5   xg1x2PowerOn           (Trap: Device Cold Start)
```

---

## 3. SNMP Test Commands

**Device Address**: `192.168.1.93` (example, replace with actual IP)
**SNMP Port**: `8116`
**Community**: `public`

### 3.1 GET Query

```bash
# Query current optical port (most common)
snmpget -v2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.2

# Query device status
snmpget -v2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.1

# Query device model
snmpget -v2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.3

# Query serial number
snmpget -v2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.4

# Query software version
snmpget -v2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.5

# Query uptime (seconds)
snmpget -v2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.6
```

### 3.2 SET (Switch Optical Port)

```bash
# Switch to Port 1
snmpset -v2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.2 i 1

# Switch to Port 2
snmpset -v2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.2 i 2
```

**Expected output**:
```
# Success
SNMPv2-SMI::enterprises.60401.1.100.1.1.2 = INTEGER: 1

# Failure (invalid value, value not in range 1~2)
Error in packet.
Reason: (badValue) The value given has the wrong type or value range.
```

### 3.3 WALK (Walk All OIDs)

```bash
# Walk all device information OIDs
snmpwalk -v2c -c public -On 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1

# Walk all OIDs (including Trap group)
snmpwalk -v2c -c public -On 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100
```

**Example output**:
```
.1.3.6.1.4.1.60401.1.100.1.1.1 = INTEGER: 1
.1.3.6.1.4.1.60401.1.100.1.1.2 = INTEGER: 1
.1.3.6.1.4.1.60401.1.100.1.1.3 = STRING: "OSW-BOX-1U-A"
.1.3.6.1.4.1.60401.1.100.1.1.4 = STRING: "M105011366"
.1.3.6.1.4.1.60401.1.100.1.1.5 = STRING: "1.0.0"
.1.3.6.1.4.1.60401.1.100.1.1.6 = INTEGER: 3600
```

### 3.4 GETNEXT (Sequential Read)

```bash
# Get next OID from any starting point
snmpgetnext -v2c -c public 192.168.1.93:8116 1.3.6.1.4.1.60401.1.100.1.1.1
# Returns: .1.3.6.1.4.1.60401.1.100.1.1.2 = INTEGER: 1
```

---

## 4. Traps (Active Alerts)

### 4.1 Trap Type Summary

| snmpTrapOID | Name | Trigger Condition |
|-------------|------|------------------|
| `.1` | xg1x2Sw1On | Optical path switched from Port2 to Port1 |
| `.2` | xg1x2Sw2On | Optical path switched from Port1 to Port2 |
| `.3` | xg1x2Sw1Unintended | Unintended switch to Port1 (not triggered by CLI command) |
| `.4` | xg1x2Sw2Unintended | Unintended switch to Port2 (not triggered by CLI command) |
| `.5` | xg1x2PowerOn | Device cold start |

### 4.2 Trap Format (SNMPv2c)

```
# Key fields in a Trap packet:
# snmpTrapOID.0 = <Full OID of the Trap type>
#
# Example: Port1 switch Trap received
snmpTrapOID.0 = OID: 1.3.6.1.4.1.60401.1.100.2.1.1   (xg1x2Sw1On)

# Example: Cold start Trap received
snmpTrapOID.0 = OID: 1.3.6.1.4.1.60401.1.100.2.1.5   (xg1x2PowerOn)
```

### 4.3 Listening for Traps (Linux)

```bash
# Listen on UDP port 162
snmptrapd -f -Lo udp:162

# With detailed output
snmptrapd -f -Lo -Ot -d udp:162

# Specify local address to bind to
snmptrapd -f -Lo udp:162:192.168.1.100

# Using config file (/etc/snmp/snmptrapd.conf):
#   authCommunity log,execute,net public
#   traphandle 1.3.6.1.4.1.60401.1.100.* /usr/local/bin/mytrap handler
```

### 4.4 Manual Trap Test

> The commands below send a Trap from the NMS host to the device, used to verify NMS receive configuration.

```bash
# Test Port1 switch Trap (manual construction)
snmptrap -v2c -c public 192.168.1.93:8116 \
  "" 6 99999 "" \
  1.3.6.1.4.1.60401.1.100.1.1.2 i 1

# Actual Traps are sent automatically by the device; NMS only needs to configure receiving.
```

---

## 5. Trap Destination Configuration

Trap destination server configuration is set via CLI command.
