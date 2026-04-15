#!/bin/sh
# XG1X2 停止脚本
# 用法: ./stop_all.sh

BIN_CORE=xg1x2_core
BIN_SERIAL=xg1x2_cli_serial
BIN_NET=xg1x2_cli_net

echo "[stop_all] Stopping xg1x2 services..."

# 按启动顺序倒序停止（cli_net 和 cli_serial 先停，core 最后停）
killall -9 $BIN_NET    2>/dev/null && echo "[stop_all] $BIN_NET stopped"    || true
killall -9 $BIN_SERIAL 2>/dev/null && echo "[stop_all] $BIN_SERIAL stopped" || true

# SNMP Agent（优先进程名，备选 pkill）
killall -9 xg1x2_snmp_agent.py 2>/dev/null && echo "[stop_all] SNMP agent stopped" || \
pkill -9 -f "xg1x2_snmp_agent" 2>/dev/null && echo "[stop_all] SNMP agent stopped" || true

# core 最后停
killall -9 $BIN_CORE 2>/dev/null && echo "[stop_all] $BIN_CORE stopped" || true

echo "[stop_all] All services stopped."
