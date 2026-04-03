#!/bin/bash
cd /home/ubuntu/xg1x2/code

# 版本号递增
VER=$(cat .build_version)
VER=$((VER + 1))
echo $VER > .build_version

# 写入版本头文件
cat > /tmp/ver.h << EOF
#ifndef XG1X2_VER_H
#define XG1X2_VER_H
#define XG1X2_BUILD_NUM $VER
#endif
EOF

echo "========================================="
echo " Build #$VER"
echo "========================================="

# x86 编译
source /opt/atk-dlt113is-toolchain/environment-setup 2>/dev/null || true
if [ -d "/opt/atk-dlt113is-toolchain" ]; then
    make ARCH=arm 2>&1 | tail -5
else
    make ARCH=x86 2>&1 | tail -5
fi
