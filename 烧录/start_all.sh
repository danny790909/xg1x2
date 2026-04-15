#!/bin/sh
# XG1X2 启动脚本（ARM 版）
# 用法: ./start_all.sh

set -e
BIN_DIR="/usr/bin"
RUN_DIR="/var/run/xg1x2"
LOG_DIR="/mnt/UDISK/xg1x2/log"
PARAM_DIR="/mnt/UDISK/xg1x2/param"
SNMP_AGENT="$BIN_DIR/xg1x2_snmp_agent.py"

echo "======================================"
echo " 1x2 Optical Switch Services"
echo "======================================"

# 创建必要的目录
mkdir -p "$RUN_DIR" "$LOG_DIR" "$PARAM_DIR"

# 1. 启动 xg1x2_core
if ! pgrep -f "xg1x2_core" > /dev/null 2>&1; then
    echo "[start_all] Starting xg1x2_core..."
    "$BIN_DIR/xg1x2_core" &
    sleep 1
    if pgrep -f "xg1x2_core" > /dev/null; then
        echo "[start_all] xg1x2_core started (PID: $(pgrep -f xg1x2_core | head -1))"
    else
        echo "[start_all] ERROR: xg1x2_core failed to start"
    fi
else
    echo "[start_all] xg1x2_core already running"
fi

# 2. 启动 xg1x2_snmp_agent（Python独立方案）
if ! pgrep -f "xg1x2_snmp_agent" > /dev/null 2>&1; then
    echo "[start_all] Starting xg1x2_snmp_agent..."
    python3 "$SNMP_AGENT" &
    sleep 1
    if pgrep -f "xg1x2_snmp_agent" > /dev/null; then
        echo "[start_all] xg1x2_snmp_agent started (PID: $(pgrep -f xg1x2_snmp_agent | head -1))"
    else
        echo "[start_all] WARNING: xg1x2_snmp_agent may have failed to start"
    fi
else
    echo "[start_all] xg1x2_snmp_agent already running"
fi

# 3. 启动 xg1x2_cli_net（Telnet）
if [ -f "$PARAM_DIR/config.json" ]; then
    TELNET_ENABLED=$(grep -o '"telnet_enabled": [01]' "$PARAM_DIR/config.json" | grep -o '[01]')
    if [ "$TELNET_ENABLED" = "1" ]; then
        if ! pgrep -f "xg1x2_cli_net" > /dev/null 2>&1; then
            echo "[start_all] Starting xg1x2_cli_net (Telnet port 23)..."
            "$BIN_DIR/xg1x2_cli_net" &
        else
            echo "[start_all] xg1x2_cli_net already running"
        fi
    else
        echo "[start_all] Telnet is disabled (see 'no service telnet')."
    fi
fi


# 4. 启动 xg1x2_cli_serial（/dev/ttyS0）
if ! pgrep -f "xg1x2_cli_serial" > /dev/null 2>&1; then
    echo "[start_all] Starting xg1x2_cli_serial..."
    # 原来的 "$BIN_DIR/xg1x2_cli_serial" &
    # 工业级启动：完全绑定串口，关闭日志输出，不占用控制台
    setsid "$BIN_DIR/xg1x2_cli_serial" /dev/ttyAS0 115200 </dev/ttyAS0 >/dev/ttyAS0 2>/dev/null &
else
    echo "[start_all] xg1x2_cli_serial already running"
fi

sleep 1

echo ""
echo " Core PID: $(pgrep -f xg1x2_core 2>/dev/null | head -1 || echo 'N/A')"
echo " SNMP Agent: $(pgrep -f xg1x2_snmp_agent 2>/dev/null | head -1 || echo 'N/A')"
echo " CLI Serial: $(pgrep -f xg1x2_cli_serial 2>/dev/null | head -1 || echo 'N/A')"
echo " CLI Net: $(pgrep -f xg1x2_cli_net 2>/dev/null | head -1 || echo 'N/A')"
echo "[start_all] All services started."