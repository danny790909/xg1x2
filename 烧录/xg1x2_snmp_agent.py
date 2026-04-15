#!/usr/bin/env python3
"""
XG1X2 SNMP Agent
================
Standalone SNMP GET/SET agent using SO_REUSEPORT.
与 snmpd 共用端口 161，各处理不同 OID 范围：
  - snmpd:     标准 OID (1.3.6.1.2.1.x 等)
  - 本程序:    XG1X2 OID (1.3.6.1.4.1.60401.1.100)

原理:
  内核根据 (src_ip, src_port, dst_ip, dst_port) 的哈希
  在所有 SO_REUSEPORT 绑定的 socket 之间分配数据包。
  snmpd 和本程序各自只处理自己注册过的 OID，
  不认识对方 OID 的包就丢弃（内核会自动分配给另一个）。

部署:
  1. 确保 snmpd 配置不含 master agentx 和 pass_persist（独占 OID）
  2. 本程序用 SO_REUSEPORT 绑定 0.0.0.0:161
  3. snmpd 和本程序各自处理自己的 OID，互不干扰

SNMP 协议:
  ASN.1 BER 编码，详见 RFC 1157 / RFC 3416
"""

import socket
import struct
import os
import sys
import signal
import time
import subprocess
import threading
import errno
import json

# ============ 常量 ============
def load_snmp_port():
    for cfg_path in ["/mnt/UDISK/xg1x2/param/config.json", "/usr/share/xg1x2/config.json"]:
        if os.path.exists(cfg_path):
            try:
                with open(cfg_path, 'r') as f:
                    cfg = json.load(f)
                    port = cfg.get("snmp_port", 161)
                    if isinstance(port, int) and 1 <= port <= 65535:
                        return port
            except Exception:
                pass
    return 161

SNMP_PORT = load_snmp_port()
BASE_OID = (1, 3, 6, 1, 4, 1, 60401, 1, 100)

# OID 定义
OID_DEVICE_STATUS   = (1, 3, 6, 1, 4, 1, 60401, 1, 100, 100, 1, 1)   # INTEGER
OID_SWITCH_PORT    = (1, 3, 6, 1, 4, 1, 60401, 1, 100, 100, 1, 2)    # INTEGER (RW)
OID_SWITCH_COUNT   = (1, 3, 6, 1, 4, 1, 60401, 1, 100, 100, 1, 3)    # Counter32
OID_DEVICE_MODEL   = (1, 3, 6, 1, 4, 1, 60401, 1, 100, 100, 1, 4)    # String
OID_DEVICE_SERIAL  = (1, 3, 6, 1, 4, 1, 60401, 1, 100, 100, 1, 5)    # String
OID_SW_VERSION     = (1, 3, 6, 1, 4, 1, 60401, 1, 100, 100, 1, 6)    # String
OID_UPTIME         = (1, 3, 6, 1, 4, 1, 60401, 1, 100, 100, 1, 7)     # Timeticks

# 告警组 OID（2.x）
OID_ALARM_GROUP         = (1, 3, 6, 1, 4, 1, 60401, 1, 100, 100, 2)
OID_ALARM_SWITCH       = OID_ALARM_GROUP + (1,)   # xg1x2AlarmSwitch
OID_ALARM_SWITCH_CLEAR = OID_ALARM_GROUP + (2,)  # xg1x2AlarmSwitchClear
OID_ALARM_CONFIG_REASON = OID_ALARM_GROUP + (3,)  # xg1x2ConfigChangeReason

# Trap类型常量
TRAP_TYPE_SWITCH       = "switch"      # 光路切换Trap
TRAP_TYPE_COLDSTART   = "coldstart"  # 设备冷启动Trap（标准SNMP coldStart）
TRAP_TYPE_CONFIGCHANGE = "configchange" # 配置变更Trap

# Trap OID（通知对象）
OID_TRAP_NOTIFICATION = (1, 3, 6, 1, 4, 1, 60401, 1, 100, 200, 1)   # xg1x2Notification
# Trap notification OIDs (MIB: xg1x2Notifications)
OID_TRAP_SWITCH       = (1, 3, 6, 1, 4, 1, 60401, 1, 100, 200, 1)   # xg1x2SwitchNotification
OID_TRAP_COLDSTART   = (1, 3, 6, 1, 4, 1, 60401, 1, 100, 200, 2)   # xg1x2ColdStartNotification
OID_TRAP_CONFIGCHANGE = (1, 3, 6, 1, 4, 1, 60401, 1, 100, 200, 3)   # xg1x2ConfigChangeNotification  # xg1x2SwitchPortValue

CORE_SOCK = "/var/run/xg1x2/xg1x2_core.sock"
TRAP_FIFO = "/tmp/xg1x2_trap_event.fifo"
SNMPTRAP_BIN = "/usr/bin/snmptrap"

# ============ ASN.1 BER 类型 ============
ASN1_EOC          = 0x00
ASN1_BOOLEAN      = 0x01
ASN1_INTEGER      = 0x02
ASN1_BITSTR       = 0x03
ASN1_OCTET_STR    = 0x04
ASN1_NULL         = 0x05
ASN1_OID          = 0x06
ASN1_SEQUENCE     = 0x30
ASN1_SET          = 0x31
ASN1_IPADDRESS    = 0x40
ASN1_COUNTER      = 0x41
ASN1_GAUGE        = 0x42
ASN1_TIMETICKS    = 0x43
ASN1_OPAQUE       = 0x44
ASN1_NO_SUCH_OBJ  = 0x80
ASN1_NO_SUCH_INST = 0x81
ASN1_END_OF_MIB   = 0x82

# SNMP 错误码
SNMP_ERR_NO_ERROR       = 0
SNMP_ERR_TOO_BIG        = 1
SNMP_ERR_NO_SUCH_NAME   = 2
SNMP_ERR_BAD_VALUE      = 3
SNMP_ERR_READ_ONLY      = 4
SNMP_ERR_GEN_ERR        = 5

# SNMP 版本
SNMP_VERSION_1  = 0
SNMP_VERSION_2C  = 1
SNMP_VERSION_3  = 3

# snmpget/snmpset 默认发 SNMPv1 格式(version=0)，我们用相同版本响应
SNMP_VERSION = SNMP_VERSION_1

# Community
COMMUNITY = b"public"

# Trap 配置
trap_cfg = {
    "host": "127.0.0.1",
    "port": 162,
    "community": b"public",
    "enabled": True,
}

# ============ 设备状态缓存 ============

dev_state = {
    "current_port": 1,
    "switch_count": 0,
    "uptime": 0,
    "cpu_usage": 0.0,
    "mem_total": 0.0,
    "mem_free": 0.0,
    "power_status": 1,
    "model": "XG1X2-RM-1x2",
    "serial": "XG1X2-DEFAULT-001",
    "sw_version": "1.0.0",
    "alarm_switch": 0,      # 告警值：0=无告警,1=Port1,2=Port2
    "alarm_switch_clear": 0, # 清除标志：1=已清除
    "alarm_cfg_reason": "",  # 配置变更原因
}

last_refresh = 0

def load_trap_cfg():
    for path in ["/mnt/UDISK/xg1x2/param/snmp_trap.cfg",
                 "/tmp/xg1x2/snmp_trap.cfg",
                 "/tmp/snmp_trap.cfg"]:
        try:
            with open(path) as f:
                for line in f:
                    line = line.strip()
                    if not line or line.startswith('#'):
                        continue
                    if '=' in line:
                        k, _, v = line.partition('=')
                        if k == 'host':     trap_cfg['host'] = v
                        elif k == 'port':   trap_cfg['port'] = int(v)
                        elif k == 'community': trap_cfg['community'] = v.encode()
                        elif k == 'enabled':   trap_cfg['enabled'] = v in ('1', 'true', 'yes')
        except FileNotFoundError:
            pass
        except Exception:
            pass

load_trap_cfg()

# ============ ASN.1 编码/解码 ============

def decode_integer(data, pos):
    """解码 BER INTEGER 类型，返回 (value, new_pos)
    支持任意字节长度的 INTEGER（net-snmp 用最小长度编码）
    """
    tag = data[pos]
    assert tag == ASN1_INTEGER, f"Expected INTEGER tag, got 0x{tag:02x}"
    length, pos = decode_length(data, pos + 1)
    end = pos + length
    # 提取字节，最小长度编码
    raw = data[pos:end]
    # 去掉前导 0x00（用于确保正数最高位不为1）
    if len(raw) > 1 and raw[0] == 0x00:
        raw = raw[1:]
    # 解析为有符号整数
    val = int.from_bytes(raw, 'big', signed=True)
    return val, end


def encode_length(length):
    """编码 BER length（短格式或长格式）"""
    if length < 0x80:
        return bytes([length])
    else:
        # 长格式：首字节 = 0x80 | 字节数，然后是长度值（大端）
        octets = []
        n = length
        while n > 0:
            octets.insert(0, n & 0xFF)
            n >>= 8
        return bytes([0x80 | len(octets)] + octets)

def decode_length(data, pos):
    """解码 BER length，返回 (length, new_pos)"""
    b = data[pos]
    if (b & 0x80) == 0:
        return b, pos + 1
    else:
        num_octets = b & 0x7F
        length = 0
        for i in range(num_octets):
            length = (length << 8) | data[pos + 1 + i]
        return length, pos + 1 + num_octets

def encode_oid(oid):
    """编码 OID"""
    if not oid:
        return b""
    encoded = bytearray()
    # 第一个两个节点用简化编码
    if len(oid) >= 2:
        encoded.append(40 * oid[0] + oid[1])
        for i in oid[2:]:
            if i < 128:
                encoded.append(i)
            else:
                # 变长编码：将整数 n 分解为 7-bit 一组的字节
                # BER 规则：
                #   1. 将 n 转为二进制，分成 7 位一组（从高到低）
                #   2. 除最后一组（最低7bits）外，其余各组最高位=1（continuation bit）
                #   3. 各组按从高到低顺序输出
                #
                # 示例 60401 = 0b111011000101001 (17 bits)
                #   补零到21 bits: 0000001 1000011 0100111
                #   三组: 0x01, 0x43, 0x27
                #   加 continuation: 0x81, 0xc3, 0x27
                #   输出: 0x27 0xc3 0x81
                octets = []
                t = i
                while t > 0:
                    octets.append(t & 0x7F)
                    t >>= 7
                # octets 现在是 [LSB, ..., MSB]，即 [低7bits, ...]
                # 反转后为 [MSB, ..., LSB]
                octets.reverse()
                # 设 continuation bit：除最后一个（LSB）外其余字节高位=1
                for j in range(len(octets) - 1):
                    octets[j] |= 0x80
                encoded.extend(octets)
    return bytes(encoded)

def decode_oid(data, pos):
    """解码 OID（pos 指向 OID tag）"""
    length, pos = decode_length(data, pos + 1)  # 跳过 OID tag，读 length 字段
    end = pos + length
    if pos >= end:
        return (), pos

    encoded = data[pos:end]
    pos = end

    if not encoded:
        return (), pos

    oid = []
    # 第一个节点
    first = encoded[0]
    if first < 40:
        oid.append(0)
        oid.append(first)
    elif first < 80:
        oid.append(1)
        oid.append(first - 40)
    else:
        oid.append(2)
        oid.append(first - 80)

    # 解码其余节点
    i = 1
    value = 0
    pending = False  # 标记是否有待追加的 arc
    while i < len(encoded):
        b = encoded[i]
        value = (value << 7) | (b & 0x7F)
        if (b & 0x80) == 0:
            oid.append(value)
            value = 0
            pending = False
        else:
            pending = True
        i += 1
    # 循环正常结束时（i >= len(encoded)），检查是否有待追加的最后 arc
    if pending or (i > 1 and (encoded[-1] & 0x80) != 0):
        # 最后 byte 是 continuation byte（需后续字节但已无数据），
        # 或者最后 arc 刚被 append（pending=False 但 value 应已追加）
        pass
    # 实际上：只要最后 byte 没有 continuation bit，且 value>0，就已 append
    # 唯一遗漏情况：最后 byte 是 continuation 且循环因 i>=len 而退出
    if (encoded[-1] & 0x80) != 0 and value > 0:
        oid.append(value)

    return tuple(oid), pos

def encode_integer(value):
    """编码 INTEGER（使用最小 BER 编码）"""
    if value == 0:
        return b"\x02\x01\x00"

    if value < 0:
        # 负数：取绝对值编码，加 sign bit
        n = -value
        encoded = bytearray()
        while n > 0:
            encoded.insert(0, (n & 0xFF) | 0x80)
            n >>= 7
        encoded[0] &= 0x7F  # 最后一个字节不用 continuation bit
        # 确保最高字节有 sign bit
        if encoded[0] == 0:
            encoded[0] = 0x80
        else:
            encoded[0] |= 0x80
        result = bytes(encoded)
    else:
        # 正数：最小编码
        n = value
        encoded = bytearray()
        while n > 0:
            encoded.insert(0, n & 0xFF)
            n >>= 8
        # 如果最高字节有 high bit set，需要加 0x00 padding
        if encoded[0] & 0x80:
            encoded.insert(0, 0x00)
        result = bytes(encoded)

    return bytes([ASN1_INTEGER]) + encode_length(len(result)) + result

def encode_string(s):
    """编码 OCTET STRING"""
    if isinstance(s, str):
        s = s.encode('utf-8')
    return bytes([ASN1_OCTET_STR]) + encode_length(len(s)) + s

def encode_timeticks(ticks):
    """编码 Timeticks (uint32)"""
    return encode_integer(ticks & 0xFFFFFFFF)

def encode_counter(val):
    """编码 Counter32 (uint32)"""
    return encode_integer(val & 0xFFFFFFFF)

def encode_no_such_object():
    return bytes([ASN1_NO_SUCH_OBJ, 0])

def encode_no_such_instance():
    return bytes([ASN1_NO_SUCH_INST, 0])

def encode_null():
    return bytes([ASN1_NULL, 0])

def encode_varbind(oid, value_encoded):
    """编码单个 VarBind"""
    return bytes([ASN1_SEQUENCE]) + encode_length(len(encode_oid(oid)) + len(value_encoded)) + encode_oid(oid) + value_encoded

def encode_response(request_id, error_status, error_index, varbinds_encoded, version=1):
    """编码 SNMP GETRESPONSE PDU
    正确结构:
      SEQUENCE {               -- 整个消息
        version INTEGER,
        community OCTET_STRING,
        SEQUENCE {              -- Response PDU
          request-id INTEGER,
          error-status INTEGER,
          error-index INTEGER,
          varbind-list SEQUENCE
        }
      }
    """
    # 1. VarBind list
    varbind_list = bytes([ASN1_SEQUENCE]) + encode_length(len(varbinds_encoded)) + varbinds_encoded

    # 2. Response PDU (内部 SEQUENCE)
    pdu_content = (
        encode_integer(request_id) +
        encode_integer(error_status) +
        encode_integer(error_index) +
        varbind_list
    )
    pdu = bytes([0xA2]) + encode_length(len(pdu_content)) + pdu_content

    # 3. Community string
    community_enc = encode_string(COMMUNITY)

    # 4. 整个消息
    msg_content = encode_integer(version) + community_enc + pdu
    return bytes([ASN1_SEQUENCE]) + encode_length(len(msg_content)) + msg_content

# ============ UDS 通信 ============

def uds_call(cmd_id, payload=b"", timeout=3.0):
    """向 xg1x2_core 发送请求"""
    sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    sock.settimeout(timeout)
    try:
        sock.connect(CORE_SOCK)
        # 协议头: I(4)+H(2)+B(1)+H(2)+I(4)+I(4)+I(4) = 21 bytes
        hdr = struct.pack(">IHBHIII", 0x58473158, 1, 1, cmd_id, len(payload), 1, 0)
        sock.sendall(hdr)
        if payload:
            sock.sendall(payload)
        resp = b""
        while len(resp) < 21:
            chunk = sock.recv(21 - len(resp))
            if not chunk:
                return None
            resp += chunk
        _, _, _, _, rlen, _, _ = struct.unpack(">IHBHIII", resp)
        data = b""
        while len(data) < rlen:
            chunk = sock.recv(rlen - len(data))
            if not chunk:
                break
            data += chunk
        return data if data else None
    except Exception:
        return None
    finally:
        sock.close()

def update_state():
    global last_refresh
    if time.time() - last_refresh < 1:
        return
    last_refresh = time.time()

    data = uds_call(1002)  # XG_CMD_SWITCH_GET
    if data and len(data) >= 8:
        dev_state["current_port"] = struct.unpack("<I", data[0:4])[0]
        dev_state["switch_count"] = struct.unpack("<I", data[4:8])[0]

    data = uds_call(3002)  # XG_CMD_SYS_STATUS
    if data and len(data) >= 24:
        dev_state["cpu_usage"]  = struct.unpack("<I", data[16:20])[0]
        dev_state["uptime"]     = struct.unpack("<I", data[20:24])[0]
        dev_state["power_status"] = struct.unpack("<I", data[16:20])[0]  # reuse

    data = uds_call(3001)  # XG_CMD_DEV_INFO
    if data and len(data) >= 96:
        dev_state["model"]     = data[0:32].decode('utf-8', errors='replace').rstrip('\x00') or "XG1X2-RM-1x2"
        dev_state["serial"]   = data[32:64].decode('utf-8', errors='replace').rstrip('\x00') or "XG1X2-DEFAULT-001"
        dev_state["sw_version"] = data[64:96].decode('utf-8', errors='replace').rstrip('\x00') or "1.0.0"

def do_switch_set(port):
    if port not in (1, 2):
        return False
    result = uds_call(1001, bytes([port]))  # XG_CMD_SWITCH_SET
    if result and len(result) >= 4 and result[0] == 0:
        old_port = dev_state["current_port"]
        dev_state["current_port"] = port
        if old_port != port:
            dev_state["switch_count"] += 1
            # 触发 Trap
            send_trap_switch(port, dev_state["switch_count"])
        return True
    return False

# ============ Trap 发送 ============

def _send_snmptrap(args):
    """调用 snmptrap 发送 Trap（后台执行，不阻塞）"""
    cmd = [SNMPTRAP_BIN,
           "-v", "2c",
           "-c", trap_cfg["community"].decode(),
           f'{trap_cfg["host"]}:{trap_cfg["port"]}',
           '']
    cmd += args
    try:
        subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except Exception as e:
        print(f"[Trap] snmptrap failed: {e}", file=sys.stderr)

def _build_trap_v2_pdu(trap_oid, varbinds):
    """构建 SNMPv2 Trap PDU"""
    import struct
    uptime_ticks = int(dev_state.get("uptime", 0) * 100) % (1<<32)
    req_id = int(time.time() * 1000) & 0x7FFFFFFF

    # VarBind list
    vb_content = b""
    for oid, val_enc in varbinds:
        vb_content += encode_varbind(oid, val_enc)

    # PDU: request-id + 0 + 0 + VarBind list
    pdu_content = (encode_integer(req_id)
                   + encode_integer(0)
                   + encode_integer(0)
                   + bytes([ASN1_SEQUENCE]) + encode_length(len(vb_content)) + vb_content)

    # Trap PDU tag = 0xA7 (GetResponse in v2 = Trap)
    pdu = bytes([0xA7]) + encode_length(len(pdu_content)) + pdu_content

    # Community string
    community_enc = bytes([ASN1_OCTET_STR]) + encode_length(len(COMMUNITY)) + COMMUNITY

    # Full packet
    content = encode_integer(SNMP_VERSION_2C) + community_enc + pdu
    packet = bytes([ASN1_SEQUENCE]) + encode_length(len(content)) + content
    return packet

def do_trap_coldstart():
    """发送 coldStart Trap（标准SNMPv2 coldStart）"""
    if not trap_cfg["enabled"]:
        return
    uptime = int(dev_state.get("uptime", 0) * 100) % (1<<32)
    _send_snmptrap([
        "1.3.6.1.6.3.1.1.4.1.0", "o", str(OID_TRAP_COLDSTART),
        "1.3.6.1.6.3.1.1.4.1.0", "o", str(OID_TRAP_COLDSTART),
    ])
    print(f"[Trap] coldStart sent (uptime={uptime})", file=sys.stderr)

def do_trap_configchange(reason=""):
    """发送配置变更 Trap"""
    if not trap_cfg["enabled"]:
        return
    reason_str = str(reason)[:200]
    dev_state["alarm_cfg_reason"] = reason_str
    uptime = int(dev_state.get("uptime", 0) * 100) % (1<<32)
    _send_snmptrap([
        "1.3.6.1.6.3.1.1.4.1.0", "o", str(OID_TRAP_CONFIGCHANGE),
        "1.3.6.1.6.3.1.1.4.1.0", "o", str(OID_TRAP_CONFIGCHANGE),
    ])
    print(f"[Trap] configChange sent: {reason_str}", file=sys.stderr)

def send_trap_switch(port, count):
    if not trap_cfg["enabled"]:
        return
    try:
        # OID: XG1X2-MIB::xgSwitchChanged
        trap_oid = "1.3.6.1.4.1.60401.1.100.200.1"  # xg1x2SwitchNotification
        varbinds = (
            f"1.3.6.1.4.1.60401.1.100.1.1.2 i {port} "
            f"1.3.6.1.4.1.60401.1.100.1.1.3 i {count}"
        )
        cmd = [
            SNMPTRAP_BIN, "-v", "2c",
            "-c", trap_cfg["community"].decode(),
            f"{trap_cfg['host']}:{trap_cfg['port']}",
            "", "0",           # uptime
            trap_oid,
        ] + varbinds.split()
        subprocess.run(cmd, capture_output=True, timeout=5, close_fds=True)
        print(f"[Trap] Sent switch trap: port={port} count={count}", file=sys.stderr)
    except Exception as e:
        print(f"[Trap] Error: {e}", file=sys.stderr)

# ============ SNMP 请求处理 ============

def parse_varbinds(data, pos):
    """解析 VarBind 列表 (RFC 3416)
    返回 (varbinds_list, new_pos)
    """
    varbinds = []
    if data[pos] != ASN1_SEQUENCE:
        return [], pos

    # pos 指向 VarBind list SEQUENCE tag，跳过 tag 读 length 字段
    list_start = pos
    length, pos = decode_length(data, pos + 1)  # pos+1 跳过 tag，指向 length 字段
    # end 是 VarBind list content 结束后的第一个字节（绝对位置）
    end = list_start + 2 + length

    # 用 cur 遍历 VarBind list content
    cur = pos  # pos 已指向 content 起始位置
    while cur < end:
        # VarBind: SEQUENCE { OID, Value }
        if data[cur] != ASN1_SEQUENCE:
            break
        vb_start = cur
        # 跳过 VarBind SEQUENCE tag，读 length 字段
        vb_len, cur = decode_length(data, cur + 1)  # cur 前进到 OID 起始位置
        vb_end = vb_start + 2 + vb_len  # VarBind 整体结束位置

        oid, cur = decode_oid(data, cur)

        # 读取 value: tag + length + content
        value_type = data[cur]; cur += 1
        vlen, cur = decode_length(data, cur)
        value_bytes = data[cur:cur+vlen]; cur += vlen

        # 按类型解码
        if value_type in (ASN1_INTEGER, ASN1_COUNTER, ASN1_GAUGE, ASN1_TIMETICKS):
            val = int.from_bytes(value_bytes, 'big', signed=(value_type == ASN1_INTEGER))
        elif value_type == ASN1_OCTET_STR:
            val = value_bytes
        elif value_type == ASN1_NULL:
            val = None
        else:
            val = None
        varbinds.append((oid, val))
        # 移到下一个 VarBind（即使 cur 还没到 vb_end，也以 vb_end 为准）
        cur = vb_end

    return varbinds, end

def get_oid_value(oid):
    """根据 OID 获取值"""
    if oid == OID_DEVICE_STATUS:
        return encode_integer(1 if dev_state["power_status"] else 3)
    elif oid == OID_SWITCH_PORT:
        return encode_integer(dev_state["current_port"])
    elif oid == OID_SWITCH_COUNT:
        return encode_counter(dev_state["switch_count"])
    elif oid == OID_DEVICE_MODEL:
        return encode_string(dev_state["model"])
    elif oid == OID_DEVICE_SERIAL:
        return encode_string(dev_state["serial"])
    elif oid == OID_SW_VERSION:
        return encode_string(dev_state["sw_version"])
    elif oid == OID_UPTIME:
        return encode_timeticks(int(dev_state["uptime"] * 100))
    elif oid == OID_ALARM_SWITCH:
        return encode_integer(dev_state["alarm_switch"])
    elif oid == OID_ALARM_SWITCH_CLEAR:
        v = dev_state["alarm_switch_clear"]
        dev_state["alarm_switch_clear"] = 0  # 读后清除
        return encode_integer(v)
    elif oid == OID_ALARM_CONFIG_REASON:
        return encode_string(dev_state.get("alarm_cfg_reason", ""))
    elif oid[:len(BASE_OID)] == BASE_OID:
        # XG1X2 范围内但未知 OID
        return None
    else:
        return encode_no_such_object()

def get_next_oid(oid):
    """获取比给定 OID 大的下一个 OID"""
    all_oids = [
        OID_DEVICE_STATUS, OID_SWITCH_PORT, OID_SWITCH_COUNT,
        OID_DEVICE_MODEL, OID_DEVICE_SERIAL, OID_SW_VERSION, OID_UPTIME,
        OID_ALARM_SWITCH, OID_ALARM_SWITCH_CLEAR, OID_ALARM_CONFIG_REASON,
    ]
    for o in all_oids:
        if o > oid:
            return o
    return None

def handle_snmp_request(packet, addr):
    """处理收到的 SNMP 请求包（使用标准 BER 解码，不依赖固定字节数）"""
    try:
        pos = 0
        # Sequence
        if packet[pos] != ASN1_SEQUENCE:
            return None
        pos += 1
        _, pos = decode_length(packet, pos)

        # Version: INTEGER
        version, pos = decode_integer(packet, pos)

        # Community: OCTET STRING
        if packet[pos] != ASN1_OCTET_STR:
            return None
        clen, pos = decode_length(packet, pos + 1)
        community = packet[pos:pos+clen]; pos += clen
        if community != COMMUNITY:
            print(f"[SNMP] Wrong community: {community!r} (expected {COMMUNITY!r})", file=sys.stderr)
            return None

        # PDU type
        pdu_type = packet[pos]; pos += 1
        if pdu_type not in (0xA0, 0xA1, 0xA2):  # GetRequest, GetNextRequest, GetBulkRequest
            return None
        pdu_len, pos = decode_length(packet, pos)

        # Request ID: INTEGER（最小长度编码）
        request_id, pos = decode_integer(packet, pos)

        # Error status: INTEGER
        error_status, pos = decode_integer(packet, pos)

        # Error index: INTEGER
        error_index, pos = decode_integer(packet, pos)

        # VarBinds
        varbinds, pos = parse_varbinds(packet, pos)
        update_state()

        response_varbinds = b""
        error_status_out = SNMP_ERR_NO_ERROR
        error_index_out = 0

        if pdu_type == 0xA0:  # GET
            for i, (oid, _) in enumerate(varbinds, 1):
                val = get_oid_value(oid)
                if val is None:
                    response_varbinds += encode_varbind(oid, encode_no_such_instance())
                else:
                    response_varbinds += encode_varbind(oid, val)

        elif pdu_type == 0xA1:  # GETNEXT
            response_varbinds = b""
            for oid, _ in varbinds:
                next_oid = get_next_oid(oid)
                if next_oid:
                    val = get_oid_value(next_oid)
                    if val:
                        response_varbinds += encode_varbind(next_oid, val)
                    else:
                        response_varbinds += encode_varbind(next_oid, encode_no_such_instance())
                else:
                    # 已到末尾，发送 endOfMib
                    response_varbinds += encode_varbind(oid, encode_no_such_instance())

        elif pdu_type == 0xA2:  # GETBULK
            non_repeaters = max(0, min(error_status, len(varbinds)))
            max_repetitions = max(1, error_index)
            response_varbinds = b""
            remaining = list(varbinds[non_repeaters:])
            current_oid = varbinds[non_repeaters - 1][0] if non_repeaters > 0 else varbinds[0][0]
            for _ in range(max_repetitions):
                next_oid = get_next_oid(current_oid)
                if next_oid:
                    val = get_oid_value(next_oid)
                    if val:
                        response_varbinds += encode_varbind(next_oid, val)
                        current_oid = next_oid
                    else:
                        break
                else:
                    break

        response = encode_response(request_id, error_status_out, error_index_out, response_varbinds, version=version)
        return response

    except Exception as e:
        print(f"[SNMP] Parse error: {e}", file=sys.stderr)
        return None

# ============ 事件监听（FIFO） ============

def event_listener():
    """监听 FIFO 事件，触发 Trap"""
    while True:
        try:
            if not os.path.exists(TRAP_FIFO):
                try:
                    os.mkfifo(TRAP_FIFO, 0o666)
                except FileExistsError:
                    pass
                except Exception as e:
                    print(f"[FIFO] mkfifo failed: {e}", file=sys.stderr)
                    time.sleep(5)
                    continue

            fd = os.open(TRAP_FIFO, os.O_RDONLY | os.O_NONBLOCK)
            buf = b""
            while True:
                try:
                    chunk = os.read(fd, 256)
                    if not chunk:
                        break
                    buf += chunk
                except OSError:
                    break

                lines = buf.decode('utf-8', errors='replace').split('\n')
                for line in lines[:-1]:
                    line = line.strip()
                    if line:
                        print(f"[FIFO] Event: {line!r}", file=sys.stderr)
                        if line.startswith("switch:"):
                            parts = line.split(':', 2)
                            try:
                                port = int(parts[1])
                                dev_state["alarm_switch"] = port
                                dev_state["alarm_switch_clear"] = 0
                                send_trap_switch(port, dev_state["switch_count"])
                            except:
                                pass
                        elif line.startswith("coldstart") or "coldstart" in line.lower():
                            do_trap_coldstart()
                        elif "configchange" in line.lower() or "username" in line.lower() or "password" in line.lower():
                            reason = line.split(";", 1)[-1].strip() if ":" in line else line
                            do_trap_configchange(reason)
                        elif "error" in line.lower() or "abnormal" in line.lower():
                            dev_state["alarm_switch"] = 99  # 99=异常
                            do_trap_configchange("optical switch abnormal")

            os.close(fd)
        except Exception as e:
            print(f"[FIFO] Error: {e}", file=sys.stderr)

        time.sleep(1)

# ============ SO_REUSEPORT SNMP Agent ============

def start_snmp_agent():
    """启动 SNMP Agent（使用 SO_REUSEPORT）"""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    try:
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEPORT, 1)
    except OSError as e:
        print(f"[SNMP] SO_REUSEPORT not available (kernel too old?): {e}", file=sys.stderr)

    sock.bind(('0.0.0.0', SNMP_PORT))
    sock.settimeout(0.5)
    print(f"[SNMP] Agent listening on 0.0.0.0:{SNMP_PORT} (SO_REUSEPORT)", file=sys.stderr)
    print(f"[SNMP] XG1X2 OIDs: 1.3.6.1.4.1.60401.1.100.*", file=sys.stderr)

    running = True
    def shutdown(*a):
        nonlocal running
        running = False
    signal.signal(signal.SIGTERM, shutdown)
    signal.signal(signal.SIGINT, shutdown)

    while running:
        try:
            data, addr = sock.recvfrom(4096)
            if not data:
                continue

            # 只处理 SNMP 包（第一个字节是 0x30 = SEQUENCE）
            if data[0] != ASN1_SEQUENCE:
                continue

            response = handle_snmp_request(data, addr)
            if response:
                sock.sendto(response, addr)

        except socket.timeout:
            continue
        except OSError as e:
            if e.errno == errno.EINTR:
                continue
            print(f"[SNMP] Socket error: {e}", file=sys.stderr)

    print("[SNMP] Shutting down.", file=sys.stderr)
    sock.close()

# ============ 入口 ============

def main():
    print(f"========================================", file=sys.stderr)
    print(f"  XG1X2 SNMP Agent (SO_REUSEPORT)", file=sys.stderr)
    print(f"  Port: {SNMP_PORT} (with snmpd)", file=sys.stderr)
    print(f"  Core UDS: {CORE_SOCK}", file=sys.stderr)
    print(f"========================================", file=sys.stderr)

    # 检查 core
    if not os.path.exists(CORE_SOCK):
        print(f"[SNMP] WARNING: {CORE_SOCK} not found", file=sys.stderr)

    # FIFO 事件监听线程
    t_fifo = threading.Thread(target=event_listener, daemon=True, name="FIFO")
    t_fifo.start()

    # SNMP Agent 主循环
    start_snmp_agent()

if __name__ == "__main__":
    main()
