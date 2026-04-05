# XG1X2 光开关设备软件升级设计方案

## 一、概述

本文档描述XG1X2光开关设备的软件升级方案，包括升级流程、CLI命令和内部实现逻辑。

---

## 二、升级方案设计

### 2.1 两种升级形态

| 形态 | 说明 | 适用范围 | 风险 |
|------|------|----------|------|
| **应用程序升级** | 只替换 xg1x2_core、xg1x2_cli_net 等程序 | Bug修复、小功能更新 | 低风险，失败可回滚 |
| **整包固件升级** | 替换整个系统镜像（内核+程序+配置） | 大版本更新、底层修改 | 高风险，需要完整镜像 |

**业内通常做法**：大多数设备支持两种，但优先使用**应用程序升级**（风险低、操作简单）。

### 2.2 客户操作界面

**真实产品中，客户通常只能操作CLI界面**，不能进入系统shell。原因：
1. 安全考虑：防止客户误操作
2. 简化操作：所有功能通过CLI统一管理
3. 权限控制：CLI命令经过校验

**但特殊场景可进入shell**（如需要输入工程师密码）。

---

## 三、CLI升级命令设计

### 3.1 命令列表

```
upgrade transfer <protocol> <server> <file>   # 下载升级文件
upgrade verify <file> [hash]                # 验证文件完整性
upgrade apply <file>                         # 执行升级
upgrade cancel                              # 取消升级
display upgrade-status                       # 查看升级状态
```

### 3.2 详细命令说明

#### 命令1: 下载升级文件

```
upgrade transfer tftp 192.168.5.100 xg1x2_core.bin
upgrade transfer ftp user:pass@192.168.5.100 xg1x2_core.bin
upgrade transfer scp user@192.168.5.100:/path/xg1x2_core.bin
```

**内部流程：**
```
CLI → Core (UDS) → 下载程序 → 验证哈希 → 保存到 /tmp/fw/
```

#### 命令2: 验证文件

```
# 自动验证（传输时已生成哈希文件）
upgrade verify xg1x2_core.bin

# 手动验证
upgrade verify xg1x2_core.bin sha256 abc123...
```

**内部流程：**
```
读取哈希文件 → 计算当前哈希 → 对比 → 返回结果
```

#### 命令3: 执行升级

```
upgrade apply xg1x2_core.bin
```

**内部流程：**
```
1. 停止当前服务
2. 备份当前程序
3. 复制新程序到目标目录
4. 启动服务
5. 验证版本号
6. (可选) 重启设备
```

---

## 四、升级服务器配置

### 4.1 服务器路径配置命令

```
# 设置升级服务器地址
set upgrade server 192.168.5.100

# 设置服务器路径
set upgrade path /firmware/

# 设置服务器凭据(可选)
set upgrade username admin
set upgrade password xxxxxx

# 查看当前配置
display upgrade-config
```

### 4.2 配置存储

配置保存在 `/etc/xg1x2/config.json` 中：

```json
{
  "upgrade": {
    "server": "192.168.5.100",
    "path": "/firmware/",
    "protocol": "tftp"
  }
}
```

---

## 五、升级详细流程

### 5.1 应用程序升级流程（推荐）

```
┌─────────────────────────────────────────────────────────────┐
│                    客户在CLI界面操作                      │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│ 1. 设置升级服务器 (可选，默认已有配置)                     │
│    CLI> set upgrade server 192.168.5.100                  │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│ 2. 下载升级文件                                          │
│    CLI> upgrade transfer tftp 192.168.5.100 xg1x2_core.bin│
│                                                          │
│    内部流程:                                              │
│    - Core调用下载程序(TFTP/FTP/SCP)                     │
│    - 下载到 /tmp/fw/xg1x2_core.bin                     │
│    - 计算SHA256哈希                                      │
│    - 保存哈希文件 .sha256                                │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│ 3. 验证文件 (可选)                                      │
│    CLI> upgrade verify xg1x2_core.bin                   │
│                                                          │
│    内部流程:                                              │
│    - 读取 /tmp/fw/xg1x2_core.bin.sha256              │
│    - 计算当前哈希并对比                                   │
│    - 返回验证结果                                        │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│ 4. 执行升级                                             │
│    CLI> upgrade apply xg1x2_core.bin                   │
│                                                          │
│    内部流程:                                              │
│    - 停止 xg1x2_core 服务                              │
│    - 备份旧程序: cp /usr/bin/xg1x2_core /backup/       │
│    - 复制新程序: cp /tmp/fw/xg1x2_core.bin /usr/bin/  │
│    - 设置执行权限: chmod +x                              │
│    - 启动新程序                                          │
│    - 检查是否正常运行                                     │
│    - 返回升级结果                                        │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│ 5. 验证升级成功                                         │
│    CLI> display version                                 │
│    CLI> display logging                                │
└─────────────────────────────────────────────────────────────┘
```

### 5.2 整包固件升级流程

```
┌─────────────────────────────────────────────────────────────┐
│ 1. 下载完整固件包                                        │
│    CLI> upgrade transfer tftp 192.168.5.100 fw.bin    │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│ 2. 验证固件包                                           │
│    CLI> upgrade verify fw.bin sha256 <hash>            │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│ 3. 执行固件升级                                         │
│    CLI> upgrade apply fw.bin                           │
│                                                          │
│    内部流程:                                              │
│    - 保存固件到Flash特殊分区                             │
│    - 更新启动分区标记                                    │
│    - 提示需要重启                                       │
│    - 重启设备                                           │
│    - Bootloader加载新固件                              │
└─────────────────────────────────────────────────────────────┘
```

---

## 六、文件路径设计

### 6.1 目录结构

| 用途 | 路径 | 说明 |
|------|------|------|
| 程序目录 | `/usr/bin/` | 存放主程序 |
| 备份目录 | `/usr/bin/backup/` | 升级前备份 |
| 临时目录 | `/tmp/fw/` | 下载的升级文件 |
| 日志目录 | `/var/log/xg1x2/` | 运行日志 |
| 配置目录 | `/etc/xg1x2/` | 配置文件 |
| Socket目录 | `/var/run/xg1x2/` | UDS通信 |

### 6.2 升级文件命名

```
/tmp/fw/
├── xg1x2_core.bin          # 核心服务程序
├── xg1x2_core.bin.sha256  # 哈希校验文件
├── xg1x2_cli_net.bin      # CLI程序
└── fw.bin                  # 完整固件包
```

---

## 七、回滚机制

### 7.1 自动回滚

升级失败时自动回滚：

```
升级失败检测:
  - 程序启动失败
  - 版本号不匹配
  - 服务无响应

回滚流程:
  1. 停止新程序
  2. 恢复备份: cp /backup/xg1x2_core /usr/bin/
  3. 启动旧程序
  4. 记录错误日志
```

### 7.2 手动回滚

```
# 查看可用备份
CLI> display backup

# 执行回滚
CLI> upgrade rollback
```

---

## 八、编译与部署（服务器操作）

### 8.1 编译

```bash
cd /home/ubuntu/xg1x2/code
make clean
make ARCH=arm

# 输出:
# - core/bin/arm/xg1x2_core
# - cli/net/bin/arm/xg1x2_cli_net
```

### 8.2 部署到服务器

```bash
# 假设升级服务器目录: /var/www/html/firmware/

# 复制程序
cp /home/ubuntu/xg1x2/code/core/bin/arm/xg1x2_core /var/www/html/firmware/
cp /home/ubuntu/xg1x2/code/cli/net/bin/arm/xg1x2_cli_net /var/www/html/firmware/

# 计算哈希
sha256sum /var/www/html/firmware/xg1x2_core.bin
```

---

## 九、命令速查表

### 9.1 升级相关命令

| 命令 | 说明 |
|------|------|
| `upgrade transfer tftp <ip> <file>` | 通过TFTP下载 |
| `upgrade transfer scp <user@ip:/path> <file>` | 通过SCP下载 |
| `upgrade verify <file>` | 验证文件 |
| `upgrade apply <file>` | 执行升级 |
| `upgrade cancel` | 取消下载 |
| `display upgrade-status` | 查看升级状态 |
| `display version` | 查看当前版本 |

### 9.2 配置命令

| 命令 | 说明 |
|------|------|
| `set upgrade server <ip>` | 设置升级服务器 |
| `set upgrade path <path>` | 设置服务器路径 |
| `display upgrade-config` | 查看升级配置 |

---

## 十、版本信息

- **文档版本**: 1.1
- **最后更新**: 2026-03-17
- **当前软件版本**: 1.4.0

