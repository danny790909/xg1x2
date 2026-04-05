#!/usr/bin/env python3
"""Translate OSW-BOX Chinese manual to English"""
from docx import Document
from docx.shared import Pt, RGBColor, Cm
from docx.enum.text import WD_ALIGN_PARAGRAPH

src = Document('/home/ubuntu/xg1x2/docs/manual/OSW-BOX_用户操作手册_v1.0.docx')
dst = Document()

s = dst.sections[0]
s.page_width = Cm(21); s.page_height = Cm(29.7)
s.left_margin = Cm(2.5); s.right_margin = Cm(2.5)
s.top_margin = Cm(2.5); s.bottom_margin = Cm(2.5)

# ---- Translation helpers ----
def tr(text):
    m = {
        'OSW-BOX 1×2 光开关设备': 'OSW-BOX 1×2 Optical Switch',
        '用户操作手册': 'User Operation Manual',
        'Version 1.0  |  2026年4月': 'Version 1.0  |  April 2026',
        '目  录': 'Table of Contents',
        '前言': 'Preface',
        '设备概述': 'Product Overview',
        '初始配置': 'Initial Configuration',
        'CLI 模式与用户级别': 'CLI Modes and User Levels',
        '显示命令（Privileged 模式）': 'Display Commands (Privileged Mode)',
        '操作命令（Privileged 模式）': 'Operation Commands (Privileged Mode)',
        '配置命令（Config 模式）': 'Configuration Commands (Config Mode)',
        '升级操作': 'Firmware Upgrade',
        'SNMP 配置': 'SNMP Configuration',
        '故障排除': 'Troubleshooting',
        '命令索引': 'Command Reference',
        '快捷键': 'Keyboard Shortcuts',
        '产品型号与功能': 'Models and Functions',
        '默认参数': 'Default Parameters',
        '物理接口': 'Physical Interfaces',
        '串口登录（首次配置）': 'Serial Login (First-Time Configuration)',
        '步骤 1：连接串口线': 'Step 1: Connect the Serial Cable',
        '使用 RS-232 (转RJ45)串口线连接设备的 Console 接口与电脑串口。':
            'Use an RS-232 (to RJ45) serial cable to connect the device Console port to your computer.',
        '串口参数：波特率 115200，数据位 8，停止位 1，无校验（8N1），流控制无。':
            'Serial parameters: 115200 baud, 8 data bits, 1 stop bit, no parity (8N1), no flow control.',
        '步骤 2：连接网线': 'Step 2: Connect the Ethernet Cable',
        '使用网线连接设备的 MGMT接口。': 'Connect an Ethernet cable to the device MGMT port.',
        '步骤 3：上电启动': 'Step 3: Power On and Boot',
        '等待设备启动完成，串口终端显示登录提示符"Macis"':
            'Wait for the device to fully boot. The serial terminal will display the login prompt "Micas"',
        '首次配置建议通过串口连接，因为此时网络参数未知，网络尚不可用。':
            'For first-time configuration, use serial connection since network parameters are unknown and the network is not yet accessible.',
        '串口登录后，直接进入 User 模式，无需输入用户名密码（物理串口默认拥有 root 权限）：':
            'After serial login, you enter User mode directly without username/password (physical serial grants root privilege by default):',
        '📌 注意：串口登录绕过用户名/密码验证，直接输入 privilege 并输入特权密码即可进入配置模式。这是为了方便本地管理。':
            'NOTE: Serial login bypasses username/password. Enter privilege mode directly and use the admin password. This is for convenient local management.',
        '配置 IP 地址、子网掩码、网关': 'Configuring IP Address, Subnet Mask, and Gateway',
        '当设备默认 IP（192.168.5.88）与客户网络不在同一网段时，需要修改 IP 地址。':
            'When the device default IP (192.168.5.88) is not in the same subnet as your network, modify the IP address.',
        '示例：客户电脑 IP 为 192.168.1.93，需要将设备 IP 改为同网段地址 192.168.1.90':
            'Example: Your PC IP is 192.168.1.93. Change the device IP to 192.168.1.90 (same subnet).',
        '设置默认网关（同网段外通信必需）：': 'Set the default gateway (required for communication outside the local subnet):',
        '配置主机名': 'Configuring Hostname',
        '📌 注意：主机名会体现在 CLI 提示符中，便于多台设备管理。':
            'NOTE: The hostname appears in the CLI prompt, making it easier to manage multiple devices.',
        '配置 NTP 时间同步': 'Configuring NTP Time Synchronization',
        '步骤 1：设置时区（默认已经是Asia/Tokyo时区）': 'Step 1: Set timezone (Asia/Tokyo is the default)',
        '步骤 2：设置 NTP 服务器地址': 'Step 2: Set NTP server address',
        '步骤 3：启用 NTP 并立即同步': 'Step 3: Enable NTP and sync immediately',
        '步骤 4：查看 NTP 状态': 'Step 4: Check NTP status',
        '配置 SNMP Trap（告警上报）': 'Configuring SNMP Trap (Alert Reporting)',
        'Trap 用于将设备告警主动推送到 NMS（网管服务器）。':
            'Trap proactively sends device alerts to the NMS (Network Management Server).',
        '配置 Syslog（日志上报）': 'Configuring Syslog (Log Reporting)',
        'Syslog 用于将设备运行日志推送到日志服务器。':
            'Syslog sends device operation logs to the logging server.',
        '配置 VLAN': 'Configuring VLAN',
        '如果是第一次测试，可以先不配置VLAN，等其他功能测试好后，再配置VLAN也可以':
            'For first-time testing, you can skip VLAN configuration and configure it after other features are tested.',
        '创建 VLAN：': 'Create a VLAN:',
        '将 MGMT0 接口加入 VLAN（trunk 模式）：': 'Add MGMT0 to VLAN (trunk mode):',
        '保存配置到启动区': 'Saving Configuration to Flash',
        '📌 注意：所有配置修改后必须执行 save memory，否则重启后配置丢失。':
            'NOTE: Execute save memory after any configuration change, otherwise changes are lost after reboot.',
        '重启设备使配置生效': 'Rebooting to Apply Configuration',
        'Save之后需要重启设备（reload）才能生效。重启前请确认网关地址正确，否则设备将无法远程访问。':
            'After save, you must reload for changes to take effect. Confirm the gateway is correct before rebooting.',
        '⚠️ 警告：reload 将重启设备，Telnet/SSH 连接会中断。':
            'WARNING: reload restarts the device and interrupts Telnet/SSH connections.',
        '参数配置完整流程（推荐顺序）': 'Complete Initial Configuration Workflow (Recommended Order)',
        '模式概述': 'Mode Overview',
        '模式切换关系': 'Mode Transition',
        '用户账户': 'User Accounts',
        '📌 注意：Telnet 登录时使用 operator/operator。登录后输入 privilege 并输入 admin 密码即可进入特权模式。':
            'NOTE: For Telnet login use operator/operator. After login, enter privilege and use the admin password.',
        '进入/退出各模式': 'Entering and Exiting Modes',
        '返回上级模式：exit 或 end（Config-If/Config → Privileged）。直接退出连接：exit / quit（User 模式）。':
            'Return to parent mode: exit or end. Disconnect: exit/quit (User mode).',
        'display version — 设备版本信息': 'display version — Device Version Information',
        'display system resources — 系统资源状态': 'display system resources — System Resource Status',
        'display optical-switch status — 光开关状态': 'display optical-switch status — Optical Switch Status',
        'display ip interface brief — IP 接口摘要': 'display ip interface brief — IP Interface Summary',
        'display interface mgmt 0 — MGMT0 详细': 'display interface mgmt 0 — MGMT0 Details',
        'display ntp — NTP 状态': 'display ntp — NTP Status',
        'display logging — 运行日志': 'display logging — System Logs',
        'display current-configuration — 当前运行配置': 'display current-configuration — Running Configuration',
        '显示内存中当前生效的配置（未保存重启后丢失）。':
            'Shows the configuration currently in memory (lost after reboot if not saved).',
        'display startup-configuration — 启动配置': 'display startup-configuration — Startup Configuration',
        '显示保存到 配置文件的启动配置（重启后生效）。':
            'Shows the configuration saved to the config file (takes effect after reboot).',
        'display vlan — VLAN 配置': 'display vlan — VLAN Configuration',
        'show users — 本地用户列表': 'show users — Local User List',
        'switch to — 光路切换': 'switch to — Optical Path Switching',
        '将光路切换到指定端口：': 'Switch to the specified optical port:',
        '切换后可通过 display optical-switch status 确认当前光路状态。':
            'Use display optical-switch status to confirm the current optical path after switching.',
        'ping — 连通性测试': 'ping — Connectivity Test',
        'traceroute — 路由追踪': 'traceroute — Route Tracing',
        'ntp sync — 立即同步 NTP': 'ntp sync — Manual NTP Synchronization',
        'save memory — 保存配置': 'save memory — Save Configuration',
        'reload — 重启设备': 'reload — Reboot Device',
        'delete startup-configuration — 恢复出厂设置': 'delete startup-configuration — Factory Reset',
        '📌 注意：此命令将内存配置写入 flash。修改任何参数后必须执行，否则重启后丢失。':
            'NOTE: This writes in-memory config to flash. Must be executed after any parameter change.',
        '⚠️ 警告：重启期间设备无法管理，请提前告知相关人员。':
            'WARNING: During reload the device is unreachable. Notify relevant personnel before rebooting.',
        '⚠️ 警告：执行后所有配置参数将恢复为默认值，包括 IP 地址、管理密码等。设备将重启。':
            'WARNING: This restores all parameters to defaults. The device will reboot.',
        '所有配置命令均在 configure terminal 之后执行。':
            'All configuration commands are executed after configure terminal.',
        '📌 注意：常用时区： Asia/Tokyo、UTC。设置时区后建议执行 ntp sync 立即同步。':
            'NOTE: Common timezones: Asia/Tokyo, UTC. After setting timezone, run ntp sync.',
        '接口配置': 'Interface Configuration',
        '网关与主机名': 'Gateway and Hostname',
        '服务开关': 'Service Control',
        'NTP 配置': 'NTP Configuration',
        'SNMP 配置': 'SNMP Configuration',
        'VLAN 配置': 'VLAN Configuration',
        '升级操作': 'Upgrade Commands',
        '通过 TFTP 升级': 'Upgrading via TFTP',
        '通过 SCP 升级': 'Upgrading via SCP',
        '步骤 1：准备 TFTP 服务器': 'Step 1: Prepare TFTP Server',
        '在电脑上安装 TFTP 服务器软件（如 tftpd32/tftpd64）':
            'Install TFTP server software on your PC (e.g., tftpd32/tftpd64)',
        '将升级包文件放入 TFTP 服务器目录':
            'Place the firmware package in the TFTP server directory',
        '确保设备与 TFTP 服务器网络互通（可先 ping 确认）':
            'Verify network connectivity to the TFTP server (ping first)',
        '步骤 2：下载升级包到设备': 'Step 2: Download Firmware to Device',
        '步骤 3：验证升级包': 'Step 3: Verify the Package',
        '步骤 4：应用升级包（设备将自动重启）': 'Step 4: Apply the Upgrade (Device Will Auto-Reboot)',
        '⚠️ 警告：升级过程中请勿断电，否则可能导致系统损坏！':
            'WARNING: Do NOT power off during upgrade. Power loss may cause permanent damage!',
        'Telnet 无法连接': 'Cannot Connect via Telnet',
        '确认设备 Telnet 已启用：display startup-configuration 中有 "service telnet"':
            'Verify Telnet is enabled: display startup-configuration should show "service telnet"',
        '确认网线连接正常，MGMT接口灯亮':
            'Verify the Ethernet cable is connected and the MGMT port LED is on',
        '确认客户端电脑与设备 IP 在同一网段，或网关配置正确':
            'Verify the PC is on the same subnet as the device, or the gateway is configured',
        '尝试 ping 设备 IP，确认网络连通': 'Ping the device IP to confirm network connectivity',
        '步骤 2：检查 IP 配置': 'Step 2: Check IP Configuration',
        '← 确认 IP 地址、子网掩码、网关是否正确': '← Verify IP address, subnet mask, and gateway are correct',
        '步骤 3：重启 Telnet 服务': 'Step 3: Reload the Device',
        '步骤 4：通过串口重置 Telnet': 'Step 4: Reset Telnet via Serial',
        '串口无输出': 'Serial Port Has No Output',
        '确认串口参数：115200 8N1，无流控制': 'Verify serial parameters: 115200 8N1, no flow control',
        '尝试按下回车键，看是否有提示符出现': 'Press Enter and check if the prompt appears',
        '检查串口线是否正常，尝试换一根线': 'Check the serial cable; try a different one',
        '确认设备已上电启动（等待 30 秒启动完成）':
            'Verify the device is powered on (wait 30 seconds for full boot)',
        '修改 IP 后无法连接': 'Cannot Connect After Changing IP',
        '修改 IP 后必须执行 save memory + reload 才能生效':
            'IP changes require save memory + reload to take effect',
        'reload 后用新 IP 连接，旧 IP 将无法访问':
            'After reload, use the new IP. The old IP will be unreachable.',
        '如果忘记 IP，通过串口连接后 display interface mgmt 0 查看':
            'If you forgot the IP, connect via serial and run display interface mgmt 0',
        '光路切换无反应': 'Optical Path Switching Has No Response',
        '通过串口执行 display optical-switch status 查看当前状态':
            'Run display optical-switch status via serial to check current state',
        '确认光电开关连接正常': 'Verify the optical switch connections are correct',
        '通过面板上的Power指示灯是否一闪一闪来确认 core 进程正常运行':
            'Confirm the core process is running by checking if the Power LED blinks',
        'NTP 同步失败': 'NTP Synchronization Fails',
        '确认 ntp server 已配置：display ntp 查看': 'Verify ntp server is configured: display ntp',
        '确认设备可访问外网或 NTP 服务器（ping NTP 服务器地址）':
            'Verify the device can reach the internet or NTP server (ping NTP server)',
        '确认时区正确：clock timezone Asia/ Tokyo': 'Verify timezone is correct: clock timezone Asia/Tokyo',
        '手动触发同步：ntp sync，查看是否成功': 'Manually trigger sync: ntp sync, check if successful',
        'SNMP 查询无响应': 'SNMP Query Has No Response',
        '确认 SNMP Agent 运行：pgrep xg1x2_snmp_agent':
            'Verify SNMP Agent is running: pgrep xg1x2_snmp_agent',
        '确认端口 8116 未被占用：netstat -ulnp | grep 8116':
            'Verify port 8116 is not occupied: netstat -ulnp | grep 8116',
        '确认 SNMP Community 正确：默认 public': 'Verify SNMP community is correct: default is public',
        '从 NMS 所在电脑 ping 设备 IP 确认网络连通':
            'Ping the device IP from the NMS PC to confirm connectivity',
        '确认防火墙未阻断 UDP 8116 端口': 'Verify the firewall allows UDP port 8116',
        '忘记特权密码': 'Forgot Privilege Password',
        '通过串口连接（物理串口无需密码）': 'Connect via serial (physical serial bypasses auth)',
        '如果连串口密码也忘记，恢复出厂设置：': 'If serial password is also forgotten, factory reset:',
        '升级后设备无法启动': 'Device Fails to Boot After Upgrade',
        '在 U-Boot 启动时按任意键进入启动菜单':
            'Press any key during U-Boot to enter the boot menu',
        '选择从旧分区启动（A/B 双分区）': 'Select the old partition to boot from (A/B dual partition)',
        '降级到正常版本后重新升级': 'Downgrade to a known-good version, then re-upgrade',
        '常见错误提示': 'Common Error Messages',
        '% Access denied': '% Access denied',
        'Configuration saved to flash': 'Configuration saved to flash',
        'Please save memory and restart': 'Please save memory and restart',
        'Failed to connect to core': 'Failed to connect to core',
        'NTP synchronization failed': 'NTP synchronization failed',
        'Upgrade package invalid': 'Upgrade package invalid',
        '用户名或密码错误': 'Wrong username or password',
        '保存成功': 'Save successful',
        'IP/网关修改后未保存重启': 'IP/gateway changed but not rebooted',
        'core 进程未运行': 'core process not running',
        'NTP 服务器不可达': 'NTP server unreachable',
        '升级包损坏或不完整': 'Upgrade package corrupt or incomplete',
        '确认使用 operator/operator 登录，privilege 密码为 admin':
            'Use operator/operator for Telnet; privilege password is admin',
        '无需处理，重启后配置生效': 'No action needed; reboot to apply',
        '执行 save memory + reload': 'Run save memory + reload',
        '检查 /var/run/xg1x2/xg1x2_core.sock，重启设备':
            'Check /var/run/xg1x2/xg1x2_core.sock; reload device',
        '检查网络连通性和 NTP 服务器地址':
            'Check network connectivity and NTP server address',
        '重新下载升级包并验证': 'Re-download and verify the upgrade package',
        '按    键': 'Key', '功    能': 'Function',
        'Enter': 'Enter', 'Tab': 'Tab', 'Backspace': 'Backspace',
        'Ctrl+C': 'Ctrl+C', '? (在命令后)': '? (after command)',
        '执行命令 / 确认输入': 'Execute command / confirm input',
        '命令补全（部分支持）': 'Command completion (partial support)',
        '删除上一个字符': 'Delete previous character',
        '取消当前输入': 'Cancel current input',
        '显示该命令的帮助': 'Show help for that command',
        '附录 A  命令索引': 'Appendix A  Command Reference',
        '附录 B  快捷键': 'Appendix B  Keyboard Shortcuts',
        'OSW-BOX 1×2 光开关设备是一款基于全志 T113-i 平台的网络管理设备，具备以下核心功能：':
            'The OSW-BOX 1×2 Optical Switch is a network management device based on the Allwinner T113-i platform with the following features:',
        '光路切换：支持 1×2 光开关控制，远程切换光路':
            'Optical Switching: 1×2 optical switch control with remote switching',
        '网络管理：支持 Telnet / SSH CLI 管理':
            'Network Management: Telnet / SSH CLI management',
        'SNMP 监控：支持 SNMP v2c 查询及 Trap 上报':
            'SNMP Monitoring: SNMP v2c query and Trap reporting',
        '配置管理：支持启动配置保存、恢复出厂设置':
            'Configuration Management: Startup config save and factory reset',
        'NTP 同步：支持时间服务器同步': 'NTP Synchronization: Time server synchronization',
        'VLAN 支持：支持 802.1Q VLAN': 'VLAN Support: 802.1Q VLAN',
        '本手册面向 OSW-BOX 1×2 光开关设备的运维人员和测试工程师，详细介绍设备的物理连接、CLI 操作、参数配置、日常维护及故障排除。':
            'This manual is intended for operators and test engineers working with the OSW-BOX 1×2 Optical Switch device. It covers physical connection, CLI operation, parameter configuration, daily maintenance, and troubleshooting.',
        '手册中所有命令行示例均以 CLI 界面为准。':
            'All command examples in this manual are based on the CLI interface.',
        '本文档使用以下符号约定：': 'Notation used in this manual:',
        '命令字体：`command` — 等宽字体，表示实际输入的命令或输出内容':
            '`command` — Monospace font indicates actual CLI input/output',
        '尖括号 <> — 必填参数': '<angle brackets> — Required parameter',
        '方括号 [] — 可选参数': '[square brackets] — Optional parameter',
        '| — 多选一': '| — Mutually exclusive options',
    }
    if text in m:
        return m[text]
    # prefix
    if text.startswith('步骤 ') and text[3:].encode().isdigit():
        return text
    return text

def is_code(text):
    code_kw = ['Micas>', 'Micas#', 'Password:', 'Micas(','display ', 'configure ', 'interface ',
                'hostname ', 'service ', 'snmp-agent ', 'ntp ', 'clock ',
                'vlan ', 'switchport ', 'switch to', 'ping ', 'traceroute',
                'ssh ', 'telnet ', 'reload', 'save ', 'delete ', 'copy ',
                'firmware', 'privilege', 'show ', 'no ', 'end', 'exit',
                '===', '---', 'bytes from', 'icmp_seq', 'ping stat',
                'rtt min', 'traceroute', 'Entered', 'Exited',
                'Hostname set', 'Default gateway', 'Switch to',
                'System will reboot', 'Connecting to', 'Downloading',
                'Verifying', 'Applying', 'Configuration saved',
                'SNMP Trap host set', 'VLAN ', 'NTP enabled',
                'NTP sync', 'This will erase', 'Device Model', 'Hardware Ver',
                'Software Ver', 'Bootloader Ver', 'Serial Number', 'MAC Address',
                'CPU Usage', 'Memory:', 'Uptime:', 'Firmware:', 'Device:',
                'Optical Switch', 'LED Status', 'System LED', 'Port1 LED', 'Port2 LED',
                'Statistics', 'Switch Count', 'Interface ', 'Hardware:',
                'MTU:', 'IP Address', 'Default Gateway', 'NTP Server',
                'Timezone:', 'Enabled:', 'Synced:', 'State:', 'Offset:', 'Last Sync',
                'Current Port', 'VLAN Info', 'Port Mode', 'Mgmt VLAN',
                'VID ', 'Name ', 'Status', 'Ports', 'Total VLAN',
                'User ', 'Privilege', 'active', '2026-', '! Current',
                '! Startup', '! Last updated', '! Source', 'Logging host set',
                '1.  ', '2.  ', '3.  ', '4.  ', '5.  ', '6.  ', '7.  ',
                '8.  ', '9.  ', '10. ', '11. ', '12. ', '13. ', '14. ',
                '====']
    t = text.strip()
    for k in code_kw:
        if t.startswith(k) or k in t:
            return True
    return False

def is_note(text):
    return '📌' in text

def is_warn(text):
    return '⚠️' in text

def add_para(dst, text, style='normal'):
    if is_note(text):
        parts = text.split('：', 1)
        if len(parts) == 2:
            p = dst.add_paragraph()
            p.paragraph_format.left_indent = Cm(0.5)
            r1 = p.add_run('NOTE: ')
            r1.font.bold = True; r1.font.color.rgb = RGBColor(0xC5,0x5A,0x11)
            r1.font.name = 'Arial'; r1.font.size = Pt(10)
            r2 = p.add_run(tr(parts[1]))
            r2.font.name = 'Arial'; r2.font.size = Pt(10)
        return
    if is_warn(text):
        parts = text.split('：', 1)
        if len(parts) == 2:
            p = dst.add_paragraph()
            p.paragraph_format.left_indent = Cm(0.5)
            r1 = p.add_run('WARNING: ')
            r1.font.bold = True; r1.font.color.rgb = RGBColor(0xC0,0x00,0x00)
            r1.font.name = 'Arial'; r1.font.size = Pt(10)
            r2 = p.add_run(tr(parts[1]))
            r2.font.name = 'Arial'; r2.font.size = Pt(10)
        return
    p = dst.add_paragraph()
    if is_code(text):
        p.paragraph_format.left_indent = Cm(1)
        r = p.add_run(text)
        r.font.name = 'Courier New'; r.font.size = Pt(9)
        r.font.color.rgb = RGBColor(0x1F, 0x49, 0x7D)
    else:
        r = p.add_run(tr(text))
        r.font.name = 'Arial'; r.font.size = Pt(10.5)

# ---- Cover ----
dst.add_paragraph(); dst.add_paragraph()
t = dst.add_paragraph(); t.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = t.add_run('OSW-BOX 1×2 Optical Switch'); r.font.name='Arial'; r.font.size=Pt(22); r.font.bold=True
s = dst.add_paragraph(); s.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = s.add_run('User Operation Manual'); r.font.name='Arial'; r.font.size=Pt(18); r.font.bold=True
dst.add_paragraph()
i = dst.add_paragraph(); i.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = i.add_run('Version 1.0  |  April 2026'); r.font.name='Arial'; r.font.size=Pt(11)
r.font.color.rgb = RGBColor(0x60,0x60,0x60)
dst.add_page_break()

# ---- TOC ----
t = dst.add_paragraph(); t.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = t.add_run('Table of Contents'); r.font.name='Arial'; r.font.size=Pt(16); r.font.bold=True
dst.add_paragraph()
for item in ['1  Preface','2  Product Overview','3  Initial Configuration',
             '4  CLI Modes and User Levels','5  Display Commands',
             '6  Operation Commands','7  Configuration Commands',
             '8  Firmware Upgrade','9  SNMP Configuration',
             '10  Troubleshooting','A  Command Reference','B  Keyboard Shortcuts']:
    p = dst.add_paragraph(); p.paragraph_format.left_indent = Cm(1)
    r = p.add_run(item); r.font.name='Arial'; r.font.size=Pt(11)
dst.add_page_break()

# ---- Process paragraphs ----
for para in src.paragraphs:
    text = ''.join(r.text for r in para.runs)
    if not text.strip():
        dst.add_paragraph()
        continue
    style = para.style.name
    if 'Heading 1' in style:
        t2 = tr(text)
        h = dst.add_heading(t2, level=1)
        h.runs[0].font.name = 'Arial'; h.runs[0].font.size = Pt(16)
    elif 'Heading 2' in style:
        h = dst.add_heading(tr(text), level=2)
        h.runs[0].font.name = 'Arial'; h.runs[0].font.size = Pt(13)
    elif 'List Bullet' in style:
        p = dst.add_paragraph(style='List Bullet')
        p.paragraph_format.left_indent = Cm(0.5)
        r = p.add_run(tr(text)); r.font.name='Arial'; r.font.size=Pt(10.5)
    else:
        add_para(dst, text)

# ---- Process tables ----
def tc(text):
    """Translate table cell"""
    m = {
        '参数': 'Parameter', '默认值': 'Default', '说明': 'Description',
        '接口': 'Interface', '用户名': 'Username', '密码': 'Password',
        '特权级别': 'Privilege', '登录方式': 'Login Method', '模式': 'Mode',
        '提示符': 'Prompt', '命令': 'Command', '示例': 'Example',
        '步骤': 'Step', '对象名': 'Object Name', 'OID': 'OID',
        '类型': 'Type', '事件': 'Event', '触发条件': 'Trigger Condition',
        '错误提示': 'Error Message', '原因': 'Cause', '处理方法': 'Resolution',
        '按键': 'Key', '功能': 'Function',
        '管理 IP': 'Management IP', '设备默认管理地址': 'Device default management address',
        '子网掩码': 'Subnet Mask', '网关': 'Gateway',
        'Telnet': 'Telnet', '禁用': 'Disabled', '端口 23': 'Port 23',
        'SSH': 'SSH', '启用': 'Enabled',
        'SNMP Community': 'SNMP Community', '特权密码': 'Privilege Password',
        'privilege 模式密码': 'Password for privilege mode',
        'root 密码': 'root Password', '串口登录密码': 'Serial login password',
        'operator 密码': 'operator Password', '普通用户登录密码': 'Normal user login password',
        'NTP 时区': 'NTP Timezone', 'NTP 服务器': 'NTP Server', '未配置': 'Not configured',
        'Console (串口)': 'Console (Serial)',
        'RS-232，CLI 管理，波特率 115200，8N1': 'RS-232, CLI management, 115200 baud, 8N1',
        'MGMT (网口)': 'MGMT (Ethernet)',
        '100/1000M 自适应，管理与数据共用': '100/1000M auto-negotiate, management and data shared',
        'LED灯': 'LEDs',
        'Power：系统运行灯（闪烁是正常）；1：port1指示灯；':
            'Power: system running LED (blinking is normal); 1: port1 indicator;',
        'COM(光路输入)': 'COM (Optical Input)', '输入光路的接线口': 'Optical input connection port',
        '光路输出': 'Optical Output', '1：port1输出的接线口，2：port2输出的接线口': '1: port1 output port, 2: port2 output port',
        'Privilege': 'Privilege', 'Status': 'Status',
        'root': 'root', 'operator': 'operator', 'admin': 'admin',
        'Serial only': 'Serial only', 'Telnet/SSH': 'Telnet/SSH',
        'via privilege cmd': 'via privilege cmd',
        '物理串口免密，Telnet 不可用': 'Physical serial bypasses auth; Telnet not allowed',
        'Telnet 登录，可执行 help 和 display': 'Telnet login; can execute help and display',
        '所有命令，Telnet 下通过 privilege 进入': 'All commands; enter via privilege from Telnet',
        'privilege ': 'privilege ',
        'Telnet': 'Telnet', 'SSH': 'SSH',
        'User Mode': 'User Mode', 'Privileged Mode': 'Privileged Mode',
        'Config Mode': 'Config Mode', 'Config-If Mode': 'Config-If Mode',
        '只能查看信息，无法修改配置': 'View information only; cannot modify config',
        '可查看状态、切换光路、保存配置、重启': 'View status, switch optical path, save config, reboot',
        '可配置所有参数': 'Configure all parameters',
        '可配置指定接口（如 MGMT0）': 'Configure specific interface (e.g., MGMT0)',
        'SNMP 端口': 'SNMP Port', 'Agent 监听端口': 'Agent listening port',
        'SNMP 版本': 'SNMP Version', '支持 v2c': 'v2c only',
        'SNMP Community': 'SNMP Community',
        'Trap 端口': 'Trap Port', '默认目标端口': 'Default destination port',
        'MIB OID 前缀': 'MIB OID Prefix', '私有 MIB OID': 'Private MIB OID',
        '设备状态（1=正常，2=告警）': 'Device status (1=OK, 2=Alert)',
        '当前光路端口（1或2）': 'Current optical port (1 or 2)',
        '光路切换次数': 'Optical switch count',
        '设备型号': 'Device model', '设备序列号': 'Device serial number',
        '软件版本': 'Software version', '设备运行时间': 'Device uptime',
        '当前光路端口': 'Current optical port', 'INTEGER (RW)': 'INTEGER (RW)',
        'Counter32': 'Counter32', 'STRING (RO)': 'STRING (RO)',
        'TimeTicks (RO)': 'TimeTicks (RO)', '设备冷启动': 'Device cold start',
        '光路切换完成': 'Optical path switched', '配置参数变更': 'Configuration changed',
        'INTEGER': 'INTEGER',
        '设备状态': 'Device status',
        'privilege ': 'privilege ',
    }
    t = text.strip()
    if t in m:
        return m[t]
    # partial
    for k, v in m.items():
        if t.startswith(k):
            return v + t[len(k):]
    return text

# Copy all tables
for tbl in src.tables:
    new_tbl = dst.add_table(rows=len(tbl.rows), cols=len(tbl.columns))
    new_tbl.style = 'Table Grid'
    for ri, row in enumerate(tbl.rows):
        for ci, cell in enumerate(row.cells):
            new_cell = new_tbl.rows[ri].cells[ci]
            new_cell.text = ''
            p = new_cell.paragraphs[0]
            run = p.add_run(tc(cell.text))
            run.font.name = 'Arial'
            run.font.size = Pt(9.5)
            if ri == 0:
                run.font.bold = True

# ---- Save ----
out = '/home/ubuntu/xg1x2/docs/manual/OSW-BOX_User_Operation_Manual_v1.0.docx'
dst.save(out)
print(f'Generated: {out}')
