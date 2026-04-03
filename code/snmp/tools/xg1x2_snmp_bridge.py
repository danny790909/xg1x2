#!/usr/bin/env python3
"""
XG1X2 SNMP Bridge
=================
基于 snmpd pass_persist 协议的 SNMP 子代理 + Trap 主动上报

架构:
  NMS(snmpget/snmpset) --> snmpd(pass_persist) --> 本脚本(stdin/stdout)
                                               --> UDS --> xg1x2_core

  xg1x2_core(业务事件)
      --> /var/run/xg1x2/switch_event.fifo (FIFO事件通道)
      --> 本脚本(事件监听线程)
      --> snmptrap 命令 --> UDP Trap --> NMS

部署:
  snmpd.conf 添加:
    pass 1.3.6.1.4.1.60401.1.100 /usr/bin/python3 /path/to/xg1x2_snmp_bridge.py
"""

import sys
import os
import socket
import struct
import signal
import json
import time
import select
import subprocess
import threading
import fcntl
import stat

# ============ 常量 ============
CORE_SOCK      = "/var/run/xg1x2/xg1x2_core.sock"
TRAP_FIFO      = "/var/run/xg1x2/switch_event.fifo"
TRAP_PORT      = 162
BASE_OID       = "1.3.6.1.4.1.60401.1.100.1.1"

# snmptrap 二进制路径
SNMPTRAP_BIN   = "/usr/bin/snmptrap"

# OID 定义（与 MIB 一致）
OID_DEVICE_STATUS   = f"{BASE_OID}.1"   # INTEGER: 1=OK, 3=ERROR
OID_SWITCH_PORT     = f"{BASE_OID}.2"   # INTEGER: 1 或 2  (RW)
OID_SWITCH_COUNT    = f"{BASE_OID}.3"   # Counter32: 切换次数
OID_DEVICE_MODEL    = f"{BASE_OID}.4"   # String: 设备型号
OID_DEVICE_SERIAL   = f"{BASE_OID}.5"   # String: 序列号
OID_SW_VERSION      = f"{BASE_OID}.6"   # String: 软件版本
OID_UPTIME          = f"{BASE_OID}.7"   # Timeticks: 运行时间

# Trap OID
TRAP_SWITCH_CHANGED = f"{BASE_OID}.2.1.1"   # 光路切换事件

# ============ Trap 配置 ============
class TrapConfig:
    def __init__(self):
        self.host       = "127.0.0.1"
        self.port      = TRAP_PORT
        self.community = "public"
        self.version   = "2c"     # "2c" 或 "3"
        self.enabled   = True
        self.v3_user   = "trapsink"
        self.v3_authKey = ""
        self.v3_privKey = ""
        self.load()

    def load(self):
        """从配置文件加载"""
        for path in ["/mnt/UDISK/xg1x2/param/snmp_trap.cfg",
                     "/tmp/xg1x2/snmp_trap.cfg",
                     "/tmp/snmp_trap.cfg"]:
            try:
                with open(path) as f:
                    for line in f:
                        line = line.strip()
                        if not line or line.startswith('#'):
                            continue
                        if '=' not in line:
                            continue
                        k, _, v = line.partition('=')
                        if k == 'host':         self.host       = v
                        elif k == 'port':       self.port      = int(v)
                        elif k == 'community':  self.community = v
                        elif k == 'version':    self.version   = v
                        elif k == 'enabled':     self.enabled   = v in ('1', 'true', 'yes', 'True')
                        elif k == 'v3_user':     self.v3_user   = v
                        elif k == 'v3_authKey': self.v3_authKey = v
                        elif k == 'v3_privKey': self.v3_privKey = v
            except FileNotFoundError:
                pass
            except Exception as e:
                print(f"[TrapCfg] Warning: {path}: {e}", file=sys.stderr)

    def save(self):
        """保存配置"""
        path = "/mnt/UDISK/xg1x2/param/snmp_trap.cfg"
        os.makedirs(os.path.dirname(path), exist_ok=True)
        try:
            with open(path, 'w') as f:
                f.write(f"host={self.host}\nport={self.port}\n"
                        f"community={self.community}\nversion={self.version}\n"
                        f"enabled={'1' if self.enabled else '0'}\n")
        except Exception as e:
            print(f"[TrapCfg] Save failed: {e}", file=sys.stderr)


cfg = TrapConfig()

# ============ UDS 通信 ============

def uds_call(cmd_id, payload=b"", timeout=3.0):
    """向 xg1x2_core 发送请求，返回响应数据

    字节序约定：所有多字节字段使用网络序（大端序/big-endian）。
    协议头 struct format: '>IHBHIII' = 21 bytes
      - '>': 大端序
      - 'I': uint32_t (magic, length, seq, reserved)
      - 'H': uint16_t (version, cmd)
      - 'B': uint8_t  (type)
    """
    sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    sock.settimeout(timeout)
    try:
        sock.connect(CORE_SOCK)

        # 构建协议头 (21字节, 大端序)
        hdr = struct.pack(">IHBHIII",
                          0x58473158,  # magic
                          1,            # version
                          1,            # type
                          cmd_id,       # cmd (uint16_t)
                          len(payload), # length
                          1,            # seq
                          0)            # reserved
        sock.sendall(hdr)
        if payload:
            sock.sendall(payload)

        # 读响应头 (21字节)
        resp = b""
        while len(resp) < 21:
            chunk = sock.recv(21 - len(resp))
            if not chunk:
                return None
            resp += chunk

        magic, ver, rtype, rcmd, rlen, rseq, rres = struct.unpack(">IHBHIII", resp)
        if magic != 0x58473158:
            print(f"[UDS] Bad magic: 0x{magic:08X}", file=sys.stderr)
            return None

        # 读响应数据
        data = b""
        while len(data) < rlen:
            chunk = sock.recv(rlen - len(data))
            if not chunk:
                break
            data += chunk
        return data if data else None
    except Exception as e:
        print(f"[UDS] Error: {e}", file=sys.stderr)
        return None
    finally:
        sock.close()


# ============ 设备状态查询（通过 UDS）==========

def get_switch_port():
    """通过 core 获取当前光路（4字节 int，大端序）"""
    data = uds_call(1002)   # XG_CMD_SWITCH_GET
    if data and len(data) >= 4:
        return struct.unpack(">I", data[0:4])[0]
    return 1


def get_switch_count():
    """通过 core 获取切换次数"""
    data = uds_call(1002)   # 复用 switch get，前4字节是port，后4字节是count
    if data and len(data) >= 8:
        return struct.unpack(">I", data[4:8])[0]
    return 0


def get_sys_status():
    """通过 core 获取系统状态"""
    data = uds_call(3002)   # XG_CMD_SYS_STATUS
    if not data:
        return None
    return data


def get_device_info():
    """通过 core 获取设备信息"""
    data = uds_call(3001)   # XG_CMD_DEV_INFO
    if not data:
        return None
    return data


def do_switch_set(port):
    """通知 core 切换光路，返回是否成功"""
    if port not in (1, 2):
        return False
    port_bytes = port.to_bytes(4, "big")  # 4字节 int, 大端序
    data = uds_call(1001, port_bytes)   # XG_CMD_SWITCH_SET
    return data is not None and len(data) >= 4 and data[0] == 0


def get_value(oid):
    """根据 OID 获取值（用于 pass_persist GET）"""
    if oid == OID_DEVICE_STATUS:
        st = get_sys_status()
        if st and len(st) >= 20:
            power = struct.unpack(">I", st[16:20])[0]
            return "1" if power else "3"   # 1=OK, 3=ERROR
        return "1"

    elif oid == OID_SWITCH_PORT:
        return str(get_switch_port())

    elif oid == OID_SWITCH_COUNT:
        return str(get_switch_count())

    elif oid == OID_DEVICE_MODEL:
        info = get_device_info()
        if info and len(info) >= 32:
            model = info[0:32].decode('utf-8', errors='replace').rstrip('\x00')
            return model if model else "XG1X2-RM-1x2"
        return "XG1X2-RM-1x2"

    elif oid == OID_DEVICE_SERIAL:
        info = get_device_info()
        # xg_device_info_t 结构体布局（严格按字节偏移）:
        #   model[32]       @0    hw_version[16]  @32
        #   sw_version[16]  @48   boot_version[16]@64
        #   serial[32]      @80   mac[18]         @112
        #   manufacturer[64]@130
        if info and len(info) >= 112:
            serial = info[80:112].decode('utf-8', errors='replace').rstrip('\x00')
            return serial if serial else "XG1X2-DEFAULT-001"
        # fallback 读配置文件
        for path in ["/mnt/UDISK/xg1x2/param/config.json", "/tmp/xg1x2/param/config.json"]:
            try:
                with open(path) as f:
                    j = json.load(f)
                    return j.get("serial", "XG1X2-DEFAULT-001")
            except:
                pass
        return "XG1X2-DEFAULT-001"

    elif oid == OID_SW_VERSION:
        info = get_device_info()
        if info and len(info) >= 64:
            ver = info[48:64].decode('utf-8', errors='replace').rstrip('\x00')
            return ver if ver else "1.0.0"
        return "1.0.0"

    elif oid == OID_UPTIME:
        st = get_sys_status()
        if st and len(st) >= 24:
            uptime_sec = struct.unpack(">I", st[20:24])[0]
            return str(int(uptime_sec * 100))  # timeticks = 1/100秒
        return "0"

    return None


def get_next_oid(oid):
    """获取比给定 OID 大的下一个 OID"""
    all_oids = [
        OID_DEVICE_STATUS,
        OID_SWITCH_PORT,
        OID_SWITCH_COUNT,
        OID_DEVICE_MODEL,
        OID_DEVICE_SERIAL,
        OID_SW_VERSION,
        OID_UPTIME,
    ]
    for i, o in enumerate(all_oids):
        if o > oid:
            return o, i
    # 循环回到第一个
    return all_oids[0], 0


# ============ Trap 发送（通过 snmptrap 命令）==========

def send_trap_v2c(trap_oid, port, switch_count):
    """通过 snmptrap 发送 SNMPv2c Trap"""
    if not cfg.enabled:
        return

    cmd = [
        SNMPTRAP_BIN,
        "-v", "2c",
        "-c", cfg.community,
        f"{cfg.host}:{cfg.port}",
        # uptime
        "", "0",
        # Trap OID
        trap_oid,
        # VarBinds: ifIndex, ifDescr(port), switchCount
        OID_SWITCH_PORT,    "i", str(port),
        OID_SWITCH_COUNT,   "i", str(switch_count),
    ]

    try:
        result = subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            timeout=5,
            close_fds=True
        )
        if result.returncode == 0:
            print(f"[Trap] Sent {trap_oid} port={port} count={switch_count} -> {cfg.host}:{cfg.port}", file=sys.stderr)
        else:
            print(f"[Trap] Failed (exit={result.returncode}): {result.stderr}", file=sys.stderr)
    except FileNotFoundError:
        print(f"[Trap] ERROR: {SNMPTRAP_BIN} not found", file=sys.stderr)
    except subprocess.TimeoutExpired:
        print("[Trap] ERROR: snmptrap timeout", file=sys.stderr)
    except Exception as e:
        print(f"[Trap] ERROR: {e}", file=sys.stderr)


# ============ 事件监听线程（FIFO）==========

def event_listener():
    """独立线程：从 FIFO 读取 core 发来的事件，触发 Trap"""
    print(f"[Bridge] Event listener started, FIFO={TRAP_FIFO}", file=sys.stderr)

    # 确保 FIFO 存在
    if not os.path.exists(TRAP_FIFO):
        try:
            os.mkfifo(TRAP_FIFO, 0o666)
            print(f"[Bridge] Created FIFO: {TRAP_FIFO}", file=sys.stderr)
        except FileExistsError:
            pass
        except Exception as e:
            print(f"[Bridge] mkfifo failed: {e}", file=sys.stderr)
            return

    while True:
        try:
            fd = os.open(TRAP_FIFO, os.O_RDONLY | os.O_NONBLOCK)
            print(f"[Bridge] FIFO opened, waiting for events...", file=sys.stderr)

            # 用 select 监听 FIFO（阻塞直到有数据或超时）
            while True:
                r, _, _ = select.select([fd], [], [], 5.0)
                if r:
                    try:
                        msg = os.read(fd, 256).decode('utf-8', errors='replace').strip()
                        if msg:
                            handle_event(msg)
                    except OSError:
                        break
                # 定期重连检查 FIFO 是否还可用
                try:
                    os.stat(TRAP_FIFO)
                except OSError:
                    print("[Bridge] FIFO disappeared, reopening...", file=sys.stderr)
                    break

            os.close(fd)

        except Exception as e:
            print(f"[Bridge] FIFO error: {e}", file=sys.stderr)

        time.sleep(1)

        # 重建 FIFO
        if not os.path.exists(TRAP_FIFO):
            try:
                os.mkfifo(TRAP_FIFO, 0o666)
            except:
                pass


def handle_event(msg):
    """处理事件，发送 Trap"""
    print(f"[Bridge] Event: {msg!r}", file=sys.stderr)

    if msg.startswith("switch:"):
        # 格式: switch:port:N
        _, port_str = msg.split(':', 1)
        port = int(port_str)
        count = get_switch_count()
        send_trap_v2c(TRAP_SWITCH_CHANGED, port, count)

    elif msg == "cold_start" or msg == "startup":
        send_trap_v2c(f"{BASE_OID}.2.0.0", 1, 0)

    elif msg.startswith("config_change:"):
        send_trap_v2c(f"{BASE_OID}.2.0.1", get_switch_port(), get_switch_count())

    elif msg.startswith("alarm:"):
        # 告警事件
        send_trap_v2c(f"{BASE_OID}.2.2.1", get_switch_port(), get_switch_count())


# ============ Core 状态轮询线程（备用）==========

def poll_core_status():
    """轮询 core 状态，发现变化时触发 Trap（当 FIFO 不可用时的备用方案）"""
    last_port = None
    last_count = None

    while True:
        try:
            port = get_switch_port()
            count = get_switch_count()

            if last_port is not None:
                if port != last_port:
                    # 端口切换了！
                    send_trap_v2c(TRAP_SWITCH_CHANGED, port, count)
                    print(f"[Bridge] Detected switch change: {last_port} -> {port}", file=sys.stderr)
                elif count != last_count and last_count is not None:
                    # 计数变化（外部修改）
                    send_trap_v2c(TRAP_SWITCH_CHANGED, port, count)

            last_port = port
            last_count = count

        except Exception as e:
            print(f"[Bridge] Poll error: {e}", file=sys.stderr)

        time.sleep(2)


# ============ pass_persist 协议处理 ============

def pp_get(oid):
    """处理 GET 请求"""
    val = get_value(oid)
    if val is None:
        print("NONE", flush=True)
    else:
        print(oid, flush=True)
        # 类型
        if oid in (OID_DEVICE_STATUS, OID_SWITCH_PORT, OID_SWITCH_COUNT):
            print("integer", flush=True)
        elif oid == OID_UPTIME:
            print("timeticks", flush=True)
        else:
            print("string", flush=True)
        print(val, flush=True)
    sys.stdout.flush()


def pp_set(oid, val_type, value):
    """处理 SET 请求（目前仅 xg1x2SwitchPort 可写）"""
    if oid == OID_SWITCH_PORT:
        if val_type != "integer":
            print("wrongType", flush=True)
        else:
            port = int(value)
            if port not in (1, 2):
                print("wrongValue", flush=True)
            elif do_switch_set(port):
                print("none", flush=True)
            else:
                print("genErr", flush=True)
    else:
        print("notWritable", flush=True)
    print("", flush=True)
    print("", flush=True)


def pp_getnext(oid):
    """处理 GETNEXT 请求"""
    next_oid, _ = get_next_oid(oid)
    pp_get(next_oid)


def pp_getbulk(nonrep, maxrep, oid):
    """处理 GETBULK 请求"""
    n = int(nonrep)
    m = int(maxrep)
    if n == 0 and m == 0:
        m = 1

    all_oids = [
        OID_DEVICE_STATUS, OID_SWITCH_PORT, OID_SWITCH_COUNT,
        OID_DEVICE_MODEL, OID_DEVICE_SERIAL, OID_SW_VERSION, OID_UPTIME,
    ]

    start_idx = 0
    for i, o in enumerate(all_oids):
        if o > oid:
            start_idx = i
            break
    else:
        start_idx = 0

    count = max(n + m, 1)
    for i in range(count):
        idx = (start_idx + i) % len(all_oids)
        pp_get(all_oids[idx])


def pass_persist_loop():
    """pass_persist 主循环（stdin/stdout 与 snmpd 通信）"""
    signal.signal(signal.SIGTERM, lambda *a: sys.exit(0))
    signal.signal(signal.SIGINT,  lambda *a: sys.exit(0))
    signal.signal(signal.SIGHUP,  lambda *a: None)

    print("[Bridge] Starting pass_persist loop...", file=sys.stderr, flush=True)
    while True:
        try:
            line = sys.stdin.readline()
            print(f"[Bridge] Received: {line!r}", file=sys.stderr, flush=True)
            if not line:
                break
            line = line.strip()

            if not line:
                continue

            # snmpd pass_persist 协议：小写命令
            if line == "PING" or line == "ping":
                # snmpd 用 PING 检测子代理是否存活
                print("PONG", flush=True)

            elif line == "get" or line == "GET":
                oid = sys.stdin.readline().strip()
                print(f"[Bridge] GET oid={oid}", file=sys.stderr, flush=True)
                pp_get(oid)

            elif line == "set" or line == "SET":
                oid    = sys.stdin.readline().strip()
                vtype  = sys.stdin.readline().strip()
                value  = sys.stdin.readline().strip()
                print(f"[Bridge] SET oid={oid} type={vtype} val={value}", file=sys.stderr, flush=True)
                pp_set(oid, vtype, value)

            elif line == "getnext" or line == "GETNEXT":
                oid = sys.stdin.readline().strip()
                print(f"[Bridge] GETNEXT oid={oid}", file=sys.stderr, flush=True)
                pp_getnext(oid)

            elif line == "getbulk" or line == "GETBULK":
                nonrep = sys.stdin.readline().strip()
                maxrep = sys.stdin.readline().strip()
                oid    = sys.stdin.readline().strip()
                print(f"[Bridge] GETBULK n={nonrep} m={maxrep} oid={oid}", file=sys.stderr, flush=True)
                pp_getbulk(nonrep, maxrep, oid)

            else:
                # 忽略未知命令
                print(f"[Bridge] UNKNOWN cmd: {line!r}", file=sys.stderr, flush=True)
                # 跳过一行
                sys.stdin.readline()

        except Exception as e:
            print(f"ERROR: {e}", file=sys.stderr, flush=True)
            sys.stdout.flush()


# ============ 入口 ============

def main():
    print(f"========================================", file=sys.stderr)
    print(f"  XG1X2 SNMP Bridge (pass_persist)", file=sys.stderr)
    print(f"  Python: {sys.version.split()[0]}", file=sys.stderr)
    print(f"  Trap target: {cfg.host}:{cfg.port} (v{cfg.version})", file=sys.stderr)
    print(f"  Core UDS: {CORE_SOCK}", file=sys.stderr)
    print(f"========================================", file=sys.stderr)

    # 检查 core 是否运行
    if not os.path.exists(CORE_SOCK):
        print(f"[Bridge] WARNING: {CORE_SOCK} not found, core may not be running", file=sys.stderr)

    # 启动 FIFO 事件监听线程
    t_fifo = threading.Thread(target=event_listener, daemon=True, name="FIFO-Listener")
    t_fifo.start()

    # 启动状态轮询线程（备用方案）
    t_poll = threading.Thread(target=poll_core_status, daemon=True, name="Core-Poll")
    t_poll.start()

    # pass_persist 主循环
    pass_persist_loop()


if __name__ == "__main__":
    main()
