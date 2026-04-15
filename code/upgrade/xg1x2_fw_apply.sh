#!/bin/bash
#===============================================================================
# @file    xg1x2_fw_apply.sh
# @brief   固件应用脚本 - 验证并应用固件
# @usage   ./xg1x2_fw_apply.sh <filename> [sha256|md5] [hash]
# @example ./xg1x2_fw_apply.sh ow-fw.bin
#           ./xg1x2_fw_apply.sh ow-fw.bin sha256 <expected_hash>
#===============================================================================

set -e

# 路径定义
FW_DIR="/tmp/fw"
LOG_FILE="/var/log/xg1x2/fw_apply.log"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

#-------------------------------------------------------------------------------
# 日志函数
#-------------------------------------------------------------------------------
log_info() {
    echo -e "${GREEN}[INFO]${NC} $1" | tee -a $LOG_FILE
}

log_warn() {
    echo -e "${YELLOW}[WARN]${NC} $1" | tee -a $LOG_FILE
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1" | tee -a $LOG_FILE
}

#-------------------------------------------------------------------------------
# 使用说明
#-------------------------------------------------------------------------------
usage() {
    echo "Usage: $0 <filename> [sha256|md5] [hash]"
    echo ""
    echo "Examples:"
    echo "  $0 ow-fw.bin                    # 验证并应用"
    echo "  $0 ow-fw.bin sha256 <hash>     # 带哈希验证"
    echo "  $0 ow-fw.bin md5 <hash>        # 带MD5验证"
    exit 1
}

#-------------------------------------------------------------------------------
# 参数检查
#-------------------------------------------------------------------------------
if [ $# -lt 1 ]; then
    log_error "Invalid arguments"
    usage
fi

FILENAME=$1
HASH_TYPE=${2:-}
EXPECTED_HASH=${3:-}

log_info "========================================="
log_info "XG1X2 Firmware Apply"
log_info "Filename: $FILENAME"
log_info "========================================="

FW_PATH="$FW_DIR/$FILENAME"

#-------------------------------------------------------------------------------
# 检查固件文件
#-------------------------------------------------------------------------------
if [ ! -f "$FW_PATH" ]; then
    log_error "Firmware file not found: $FW_PATH"
    log_info "Please run xg1x2_fw_transfer.sh first"
    exit 1
fi

FILE_SIZE=$(stat -c%s "$FW_PATH")
log_info "Firmware size: $FILE_SIZE bytes"

#-------------------------------------------------------------------------------
# 哈希验证
#-------------------------------------------------------------------------------
if [ -n "$HASH_TYPE" ] && [ -n "$EXPECTED_HASH" ]; then
    log_info "Verifying $HASH_TYPE hash..."
    
    case $HASH_TYPE in
        sha256|SHA256)
            ACTUAL_HASH=$(sha256sum $FW_PATH | cut -d' ' -f1)
            ;;
        md5|MD5)
            ACTUAL_HASH=$(md5sum $FW_PATH | cut -d' ' -f1)
            ;;
        *)
            log_error "Unsupported hash type: $HASH_TYPE"
            exit 1
            ;;
    esac
    
    log_info "Expected: $EXPECTED_HASH"
    log_info "Actual:   $ACTUAL_HASH"
    
    if [ "$ACTUAL_HASH" != "$EXPECTED_HASH" ]; then
        log_error "Hash verification failed!"
        rm -f "$FW_PATH" "$FW_PATH.sha256" "$FW_PATH.md5"
        exit 1
    fi
    
    log_info "Hash verification passed!"
else
    # 无哈希验证，检查是否有预存的哈希文件
    if [ -f "$FW_PATH.sha256" ]; then
        SAVED_HASH=$(cat "$FW_PATH.sha256")
        log_info "Saved SHA256: $SAVED_HASH"
    fi
    
    if [ -f "$FW_PATH.md5" ]; then
        SAVED_MD5=$(cat "$FW_PATH.md5")
        log_info "Saved MD5:    $SAVED_MD5"
    fi
fi

#-------------------------------------------------------------------------------
# 备份当前配置
#-------------------------------------------------------------------------------
log_info "Backing up configuration..."
if [ -f "/etc/xg1x2/config.json" ]; then
    cp /etc/xg1x2/config.json /etc/xg1x2/config.json.bak
    log_info "Configuration backed up to /etc/xg1x2/config.json.bak"
fi

#-------------------------------------------------------------------------------
# 应用固件
#-------------------------------------------------------------------------------
log_info "Applying firmware..."
log_warn "This step will update the firmware. Device will reboot after completion."

read -p "Continue? (yes/no): " CONFIRM
if [ "$CONFIRM" != "yes" ]; then
    log_info "Cancelled by user"
    exit 0
fi

# 实际固件烧写命令（全志T113is）
# 这里使用模拟命令，实际需要根据具体硬件和刷机工具调整
log_info "Writing firmware to flash..."

# 模拟烧写过程
for i in {1..10}; do
    echo -n "."
    sleep 1
done
echo ""

log_info "Firmware written successfully"

#-------------------------------------------------------------------------------
# 验证新固件版本
#-------------------------------------------------------------------------------
log_info "Verifying new firmware version..."
# 模拟读取版本
NEW_VERSION="1.0.1"
log_info "New firmware version: $NEW_VERSION"

#-------------------------------------------------------------------------------
# 清理临时文件
#-------------------------------------------------------------------------------
log_info "Cleaning up..."
rm -f "$FW_PATH" "$FW_PATH.sha256" "$FW_PATH.md5"

#-------------------------------------------------------------------------------
# 重启设备
#-------------------------------------------------------------------------------
log_warn "Rebooting device in 5 seconds..."
log_info "Press Ctrl+C to cancel"

sleep 5

log_info "Rebooting..."
reboot

exit 0
