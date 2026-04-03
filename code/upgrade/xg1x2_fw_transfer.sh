#!/bin/bash
#===============================================================================
# @file    xg1x2_fw_transfer.sh
# @brief   固件传输脚本 - 支持FTP/TFTP/SCP
# @usage   ./xg1x2_fw_transfer.sh <protocol> <url> <filename>
# @example ./xg1x2_fw_transfer.sh tftp 192.168.5.50 ow-fw.bin
#           ./xg1x2_fw_transfer.sh ftp user:pass@192.168.5.50 ow-fw.bin
#           ./xg1x2_fw_transfer.sh scp user@192.168.5.50:/path/ow-fw.bin
#===============================================================================

set -e

# 路径定义
FW_DIR="/tmp/fw"
LOG_FILE="/var/log/xg1x2/fw_transfer.log"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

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
    echo "Usage: $0 <protocol> <url> <filename>"
    echo ""
    echo "Protocols: tftp, ftp, scp"
    echo ""
    echo "Examples:"
    echo "  $0 tftp 192.168.5.50 ow-fw.bin"
    echo "  $0 ftp user:pass@192.168.5.50 ow-fw.bin"
    echo "  $0 scp user@192.168.5.50:/path/ow-fw.bin"
    exit 1
}

#-------------------------------------------------------------------------------
# 创建目录
#-------------------------------------------------------------------------------
mkdir -p $FW_DIR

#-------------------------------------------------------------------------------
# 参数检查
#-------------------------------------------------------------------------------
if [ $# -lt 3 ]; then
    log_error "Invalid arguments"
    usage
fi

PROTOCOL=$1
URL=$2
FILENAME=$3

log_info "========================================="
log_info "XG1X2 Firmware Transfer"
log_info "Protocol: $PROTOCOL"
log_info "URL: $URL"
log_info "Filename: $FILENAME"
log_info "========================================="

#-------------------------------------------------------------------------------
# 传输固件
#-------------------------------------------------------------------------------
DEST_PATH="$FW_DIR/$FILENAME"

case $PROTOCOL in
    tftp|TFTP)
        log_info "Transferring via TFTP..."
        if command -v tftp &> /dev/null; then
            tftp -g -r $FILENAME -l $DEST_PATH $URL
            if [ $? -eq 0 ]; then
                log_info "TFTP transfer completed"
            else
                log_error "TFTP transfer failed"
                exit 1
            fi
        else
            log_error "tftp command not found"
            exit 1
        fi
        ;;
        
    ftp|FTP)
        log_info "Transferring via FTP..."
        # 解析FTP URL格式: user:pass@host/file
        FTP_HOST=$(echo $URL | cut -d'@' -f2)
        FTP_FILE=$(echo $URL | cut -d'@' -f2 | cut -d'/' -f2-)
        FTP_USER=$(echo $URL | cut -d'@' -f1 | cut -d':' -f1)
        FTP_PASS=$(echo $URL | cut -d'@' -f1 | cut -d':' -f2-)
        
        if command -v ftp &> /dev/null; then
            echo "open $FTP_HOST
user $FTP_USER $FTP_PASS
binary
get $FTP_FILE $DEST_PATH
bye" | ftp -n
            log_info "FTP transfer completed"
        else
            log_error "ftp command not found"
            exit 1
        fi
        ;;
        
    scp|SCP)
        log_info "Transferring via SCP..."
        if command -v scp &> /dev/null; then
            scp $URL $DEST_PATH
            if [ $? -eq 0 ]; then
                log_info "SCP transfer completed"
            else
                log_error "SCP transfer failed"
                exit 1
            fi
        else
            log_error "scp command not found"
            exit 1
        fi
        ;;
        
    *)
        log_error "Unsupported protocol: $PROTOCOL"
        usage
        ;;
esac

#-------------------------------------------------------------------------------
# 验证文件
#-------------------------------------------------------------------------------
if [ ! -f "$DEST_PATH" ]; then
    log_error "Firmware file not found: $DEST_PATH"
    exit 1
fi

FILE_SIZE=$(stat -c%s "$DEST_PATH")
log_info "Firmware size: $FILE_SIZE bytes"

#-------------------------------------------------------------------------------
# 计算哈希值
#-------------------------------------------------------------------------------
log_info "Calculating hash..."
SHA256=$(sha256sum $DEST_PATH | cut -d' ' -f1)
MD5=$(md5sum $DEST_PATH | cut -d' ' -f1)

log_info "SHA256: $SHA256"
log_info "MD5:    $MD5"

#-------------------------------------------------------------------------------
# 保存哈希值
#-------------------------------------------------------------------------------
echo "$SHA256" > "$DEST_PATH.sha256"
echo "$MD5" > "$DEST_PATH.md5"

#-------------------------------------------------------------------------------
# 完成
#-------------------------------------------------------------------------------
log_info "========================================="
log_info "Firmware transfer completed successfully!"
log_info "File: $DEST_PATH"
log_info "========================================="
log_info ""
log_info "Next step: Run xg1x2_fw_apply.sh to apply the firmware"
log_info "  ./xg1x2_fw_apply.sh $FILENAME"

exit 0
