#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
生成 OSW-BOX 用户操作手册 Word 文档
"""
from docx import Document
from docx.shared import Pt, RGBColor, Cm, Inches
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn
from docx.oxml import OxmlElement
import datetime

doc = Document()

# ========== 页面设置 ==========
section = doc.sections[0]
section.page_width  = Cm(21)
section.page_height = Cm(29.7)
section.left_margin   = Cm(2.5)
section.right_margin  = Cm(2.5)
section.top_margin    = Cm(2.5)
section.bottom_margin = Cm(2.5)

# ========== 样式 ==========
def set_run_font(run, name='Consolas', size=10, bold=False, color=None):
    run.font.name = name
    run.font.size = Pt(size)
    run.font.bold = bold
    if color:
        run.font.color.rgb = RGBColor(*color)

def heading1(text):
    p = doc.add_heading(text, level=1)
    p.runs[0].font.name = '微软雅黑'
    p.runs[0].font.size = Pt(16)
    p.runs[0].font.bold = True
    return p

def heading2(text):
    p = doc.add_heading(text, level=2)
    p.runs[0].font.name = '微软雅黑'
    p.runs[0].font.size = Pt(13)
    p.runs[0].font.bold = True
    return p

def heading3(text):
    p = doc.add_heading(text, level=3)
    p.runs[0].font.name = '微软雅黑'
    p.runs[0].font.size = Pt(11)
    p.runs[0].font.bold = True
    return p

def para(text='', bold=False, indent=False, align=WD_ALIGN_PARAGRAPH.LEFT):
    p = doc.add_paragraph()
    p.alignment = align
    if indent:
        p.paragraph_format.left_indent = Cm(0.5)
    if text:
        run = p.add_run(text)
        run.font.name = '微软雅黑'
        run.font.size = Pt(10.5)
        run.font.bold = bold
    return p

def code(text):
    p = doc.add_paragraph()
    p.paragraph_format.left_indent = Cm(1)
    run = p.add_run(text)
    run.font.name = 'Consolas'
    run.font.size = Pt(9)
    run.font.color.rgb = RGBColor(0x1F, 0x49, 0x7D)
    return p

def bullet(text, level=0):
    p = doc.add_paragraph(style='List Bullet')
    p.paragraph_format.left_indent = Cm(0.5 + level * 0.5)
    run = p.add_run(text)
    run.font.name = '微软雅黑'
    run.font.size = Pt(10.5)
    return p

def note(text):
    p = doc.add_paragraph()
    p.paragraph_format.left_indent = Cm(0.5)
    run = p.add_run('📌 注意：')
    run.font.name = '微软雅黑'
    run.font.size = Pt(10)
    run.font.bold = True
    run.font.color.rgb = RGBColor(0xC5, 0x5A, 0x11)
    run2 = p.add_run(text)
    run2.font.name = '微软雅黑'
    run2.font.size = Pt(10)
    return p

def warn(text):
    p = doc.add_paragraph()
    p.paragraph_format.left_indent = Cm(0.5)
    run = p.add_run('⚠️ 警告：')
    run.font.name = '微软雅黑'
    run.font.size = Pt(10)
    run.font.bold = True
    run.font.color.rgb = RGBColor(0xC0, 0x00, 0x00)
    run2 = p.add_run(text)
    run2.font.name = '微软雅黑'
    run2.font.size = Pt(10)
    return p

def add_table(headers, rows, col_widths=None):
    table = doc.add_table(rows=1+len(rows), cols=len(headers))
    table.style = 'Table Grid'
    table.alignment = WD_TABLE_ALIGNMENT.LEFT
    # header
    for i, h in enumerate(headers):
        cell = table.rows[0].cells[i]
        cell.text = h
        cell.paragraphs[0].runs[0].font.bold = True
        cell.paragraphs[0].runs[0].font.name = '微软雅黑'
        cell.paragraphs[0].runs[0].font.size = Pt(9.5)
    # data
    for ri, row in enumerate(rows):
        for ci, cell_text in enumerate(row):
            cell = table.rows[ri+1].cells[ci]
            cell.text = str(cell_text)
            cell.paragraphs[0].runs[0].font.name = '微软雅黑'
            cell.paragraphs[0].runs[0].font.size = Pt(9.5)
    # column widths
    if col_widths:
        for i, w in enumerate(col_widths):
            for row in table.rows:
                row.cells[i].width = Cm(w)
    return table

# ========== 封面 ==========
doc.add_paragraph()
doc.add_paragraph()
title = doc.add_paragraph()
title.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = title.add_run('OSW-BOX 1×2 光开关设备')
run.font.name = '微软雅黑'
run.font.size = Pt(22)
run.font.bold = True

subtitle = doc.add_paragraph()
subtitle.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = subtitle.add_run('用户操作手册')
run.font.name = '微软雅黑'
run.font.size = Pt(18)
run.font.bold = True

doc.add_paragraph()
info = doc.add_paragraph()
info.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = info.add_run('Version 1.0  |  2026年4月')
run.font.name = '微软雅黑'
run.font.size = Pt(11)
run.font.color.rgb = RGBColor(0x60, 0x60, 0x60)

doc.add_page_break()

# ========== 目录占位 ==========
tc = doc.add_paragraph()
tc.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = tc.add_run('目  录')
run.font.name = '微软雅黑'
run.font.size = Pt(16)
run.font.bold = True

doc.add_paragraph()
toc_items = [
    ('1', '前言'),
    ('2', '设备概述'),
    ('3', '初始配置'),
    ('4', 'CLI 模式与用户级别'),
    ('5', '显示命令'),
    ('6', '操作命令'),
    ('7', '配置命令（config 模式）'),
    ('8', '升级操作'),
    ('9', 'SNMP 配置'),
    ('10', '故障排除'),
]
for num, title_text in toc_items:
    p = doc.add_paragraph()
    p.paragraph_format.left_indent = Cm(1)
    run = p.add_run(f'{num}.  {title_text}')
    run.font.name = '微软雅黑'
    run.font.size = Pt(11)

doc.add_page_break()

# ========== 第1章 前言 ==========
heading1('1  前言')
para('本手册面向 OSW-BOX 1×2 光开关设备的运维人员和测试工程师，详细介绍设备的物理连接、CLI 操作、参数配置、日常维护及故障排除。')
para('手册中所有命令行示例均以 CLI 界面为准。')
para('本文档使用以下符号约定：')
bullet('命令字体：`command` — 等宽字体，表示实际输入的命令或输出内容')
bullet('尖括号 <> — 必填参数')
bullet('方括号 [] — 可选参数')
bullet('| — 多选一')

# ========== 第2章 设备概述 ==========
heading1('2  设备概述')
heading2('2.1  产品型号与功能')
para('OSW-BOX 1×2 光开关设备是一款基于全志 T113-i 平台的网络管理设备，具备以下核心功能：')
bullet('光路切换：支持 1×2 光开关控制，远程切换光路')
bullet('网络管理：支持 Telnet / SSH CLI 管理')
bullet('SNMP 监控：支持 SNMP v2c 查询及 Trap 上报')
bullet('配置管理：支持启动配置保存、恢复出厂设置')
bullet('NTP 同步：支持时间服务器同步')
bullet('VLAN 支持：支持 802.1Q VLAN')

heading2('2.2  默认参数')
add_table(
    ['参数', '默认值', '说明'],
    [
        ['管理 IP', '192.168.5.88', '设备默认管理地址'],
        ['子网掩码', '255.255.255.0', ''],
        ['网关', '192.168.5.1', ''],
        ['Telnet', '启用', '端口 23'],
        ['SSH', '禁用', ''],
        ['SNMP Community', 'public', '只读'],
        ['特权密码', 'admin', 'privilege 模式密码'],
        ['root 密码', 'root', '串口登录密码'],
        ['operator 密码', 'operator', '普通用户登录密码'],
        ['NTP 时区', 'Asia/Tokyo', ''],
        ['NTP 服务器', '未配置', ''],
    ],
    col_widths=[4, 4, 7]
)

heading2('2.3  物理接口')
add_table(
    ['接口', '说明'],
    [
        ['串口 (RS-232)', 'CLI 管理，波特率 115200，8N1'],
        ['网口 (ETH)', '10/100M 自适应，管理与数据共用'],
        ['GPIO 引脚', 'PD0/PD1 光电开关输入，PD2/PD3 光路切换输出，PD20/PD21 指示灯，PD22 呼吸灯'],
    ],
    col_widths=[4, 12]
)

# ========== 第3章 初始配置 ==========
heading1('3  初始配置')
heading2('3.1  物理连接')
para('步骤 1：连接串口线')
para('使用 RS-232 串口线连接设备的 Console 接口与电脑串口。', indent=True)
para('串口参数：波特率 115200，数据位 8，停止位 1，无校验（8N1），流控制无。', indent=True)

para('步骤 2：连接网线')
para('使用网线连接设备的 ETH 接口与交换机或电脑网卡。', indent=True)

para('步骤 3：上电启动')
para('等待设备启动完成，串口终端显示登录提示符。', indent=True)

heading2('3.2  串口登录（首次配置）')
para('首次配置建议通过串口连接，因为此时网络参数未知，Telnet 尚不可用。')
para('串口登录后，直接进入 User 模式，无需输入用户名密码（物理串口默认拥有 root 权限）：')
code('XG1X2> privilege')
code('Password: admin')
code('XG1X2#')
note('串口登录绕过用户名/密码验证，直接输入 privilege 并输入特权密码即可进入配置模式。这是为了方便本地管理。')

heading2('3.3  配置 IP 地址、子网掩码、网关')
para('当设备默认 IP（192.168.5.88）与客户网络不在同一网段时，需要修改 IP 地址。')
para('示例：客户电脑 IP 为 192.168.1.93，需要将设备 IP 改为同网段地址 192.168.1.90')
code('XG1X2# configure terminal')
code('XG1X2(config)# interface mgmt 0')
code('XG1X2(config-if)# ip address 192.168.1.90 255.255.255.0')
code('Configuration saved. Please save memory and restart to apply the IP address.')
code('XG1X2(config-if)# end')
code('XG1X2#')
para()
para('设置默认网关（同网段外通信必需）：')
code('XG1X2# configure terminal')
code('XG1X2(config)# ip default-gateway 192.168.1.1')
code('Default gateway set to 192.168.1.1. Please restart to apply.')
code('XG1X2(config)# end')
code('XG1X2#')
note('修改 IP 地址或网关后，必须重启设备（reload）才能生效。重启前请确认网关地址正确，否则设备将无法远程访问。')

heading2('3.4  配置主机名')
code('XG1X2# configure terminal')
code('XG1X2(config)# hostname SW-01')
code('Hostname set to SW-01')
code('SW-01#')
note('主机名会体现在 CLI 提示符中，便于多台设备管理。')

heading2('3.5  保存配置到启动区')
code('SW-01# save memory')
code('Configuration saved to flash.')
note('所有配置修改后必须执行 save memory，否则重启后配置丢失。')

heading2('3.6  重启设备使配置生效')
code('SW-01# reload')
code('Proceed with reload? [y/n]: y')
warn('reload 将重启设备，Telnet/SSH 连接会中断。')

heading2('3.7  配置 Telnet（远程访问）')
para('Telnet 默认已启用，可跳过此步。如需确认或重新启用：')
code('SW-01# configure terminal')
code('SW-01(config)# service telnet')
code('Telnet enabled')
para()
para('禁用 Telnet（建议生产环境禁用，改用 SSH）：')
code('SW-01(config)# no service telnet')
code('Telnet disabled')

heading2('3.8  配置 SSH')
para('SSH 默认禁用，首次启用前需要先设置主机名和域名（可选）：')
code('SW-01# configure terminal')
code('SW-01(config)# service ssh')
code('SSH enabled')
note('SSH 需要设备有可解析的主机名，建议先配置 hostname。')

heading2('3.9  配置 NTP 时间同步')
para('步骤 1：设置时区')
code('SW-01# configure terminal')
code('SW-01(config)# clock timezone Asia/Shanghai')
code('Timezone set to Asia/Shanghai')
para()
para('步骤 2：设置 NTP 服务器地址')
code('SW-01(config)# ntp server 210.72.145.44')
para()
para('步骤 3：启用 NTP 并立即同步')
code('SW-01(config)# ntp enable')
code('NTP enabled')
code('SW-01# ntp sync')
code('NTP synchronization triggered.')
para()
para('步骤 4：查看 NTP 状态')
code('SW-01# display ntp')

heading2('3.10  配置 SNMP Trap（告警上报）')
para('Trap 用于将设备告警主动推送到 NMS（网管服务器）。')
code('SW-01# configure terminal')
code('SW-01(config)# snmp-agent trap host 192.168.1.100 162')
code('SNMP Trap host set to 192.168.1.100:162')
para()
para('查看当前 Trap 配置：')
code('SW-01# display snmp')

heading2('3.11  配置 Syslog（日志上报）')
para('Syslog 用于将设备运行日志推送到日志服务器。')
code('SW-01# configure terminal')
code('SW-01(config)# logging host 192.168.1.200')
code('Logging host set to 192.168.1.200')

heading2('3.12  配置 VLAN')
para('创建 VLAN：')
code('SW-01# configure terminal')
code('SW-01(config)# vlan 10')
code('VLAN 10 created')
para()
para('将 MGMT0 接口加入 VLAN（trunk 模式）：')
code('SW-01(config)# interface mgmt 0')
code('SW-01(config-if)# switchport mode trunk')
code('SW-01(config-if)# switchport trunk allowed vlan 10')
code('SW-01(config-if)# end')

heading2('3.13  参数配置完整流程（推荐顺序）')
add_table(
    ['步骤', '命令', '说明'],
    [
        ['1', 'privilege → 输入 admin 密码', '进入特权模式'],
        ['2', 'configure terminal', '进入全局配置模式'],
        ['3', 'hostname <name>', '设置主机名'],
        ['4', 'interface mgmt 0 → ip address <ip> <mask>', '设置管理 IP'],
        ['5', 'ip default-gateway <gw>', '设置默认网关'],
        ['6', 'clock timezone <tz>', '设置时区'],
        ['7', 'ntp server <addr>', '设置 NTP 服务器'],
        ['8', 'ntp enable', '启用 NTP'],
        ['9', 'snmp-agent community <name>', '设置 SNMP 团体名'],
        ['10', 'snmp-agent trap host <ip> [port]', '设置 Trap 目标'],
        ['11', 'save memory', '保存到启动区（必需！）'],
        ['12', 'reload', '重启使配置生效'],
    ],
    col_widths=[1, 8, 7]
)

# ========== 第4章 CLI 模式 ==========
heading1('4  CLI 模式与用户级别')
heading2('4.1  模式概述')
add_table(
    ['模式', '提示符', '说明'],
    [
        ['User（用户模式）', 'XG1X2>', '只能查看信息，无法修改配置'],
        ['Privileged（特权模式）', 'XG1X2#', '可查看状态、切换光路、保存配置、重启'],
        ['Config（全局配置模式）', 'XG1X2(config)#', '可配置所有参数'],
        ['Config-If（接口配置模式）', 'XG1X2(config-if)#', '可配置指定接口（如 MGMT0）'],
    ],
    col_widths=[3, 5, 8]
)

heading2('4.2  模式切换关系')
code('                        privilege <pwd>')
code('    User Mode ──────────────────────────→ Privileged Mode')
code('        ↑                                        ↓')
code('        └─────────────── exit ───────────────────┘')
para()
code('    configure terminal')
code('    Privileged Mode ────────────────→ Config Mode')
code('        ↑                                        ↓')
code('        └─────────── end / exit ────────────────┘')
para()
code('    interface mgmt 0')
code('    Config Mode ──────────────────────────→ Config-If Mode')
code('        ↑                                        ↓')
code('        └─────────── end / exit ────────────────┘')

heading2('4.3  用户账户')
add_table(
    ['用户名', '密码', '特权级别', '登录方式', '说明'],
    [
        ['root', 'root', '15 (特权)', '串口', '物理串口免密，Telnet 不可用'],
        ['operator', 'operator', '5 (普通)', 'Telnet/SSH', 'Telnet 登录，可执行 help 和 display'],
        ['admin', 'admin', '15 (特权)', 'privilege 命令', '所有命令，Telnet 下通过 privilege 进入'],
    ],
    col_widths=[2.5, 2.5, 3, 2.5, 5.5]
)
note('Telnet 登录时使用 operator/operator。登录后输入 privilege 并输入 admin 密码即可进入特权模式。')

heading2('4.4  进入/退出各模式')
code('XG1X2> privilege')
code('Password: admin        ← 输入特权密码（不回显）')
code('XG1X2# configure terminal')
code('XG1X2(config)# interface mgmt 0')
code('XG1X2(config-if)# end')
code('XG1X2# exit            ← 退出 Telnet 连接')
para()
para('返回上级模式：exit 或 end（Config-If/Config → Privileged）。直接退出连接：exit / quit（User 模式）。')

# ========== 第5章 显示命令 ==========
heading1('5  显示命令（Privileged 模式）')
heading2('5.1  display version — 设备版本信息')
code('XG1X2# display version')
code('')
code('  Device Model:    OSW-BOX-1X2')
code('  Hardware Ver:    A')
code('  Software Ver:    1.0.x')
code('  Bootloader Ver:  2025.01')
code('  Serial Number:   XXXXXXXXXXXX')
code('  MAC Address:     80:BA:16:XX:XX:XX')

heading2('5.2  display system resources — 系统资源状态')
code('XG1X2# display system resources')
code('')
code('  CPU Usage:    12.3%')
code('  Memory:       42.5 MB / 128.0 MB (33.2% used)')
code('  Power:        OK')
code('  Uptime:       3 days 14:22:05')
code('  Firmware:     XG1X2 1.0.x')

heading2('5.3  display optical-switch status — 光开关状态')
code('XG1X2# display optical-switch status')
code('')
code('  Optical Switch Status')
code('  ========================')
code('  Current Port:       PORT-1')
code('  Status:             Normal')
code('')
code('  LED Status:')
code('    System LED:    Normal')
code('    Port1 LED:    ON')
code('    Port2 LED:    OFF')
code('')
code('  Statistics:')
code('    Switch Count:  15')
code('    Last Switch:   2026-04-03 10:30:00')

heading2('5.4  display ip interface brief — IP 接口摘要')
code('XG1X2# display ip interface brief')
code('')
code('Interface     IP Address      Status    Protocol')
code('MGMT0         192.168.1.90    up        up')

heading2('5.5  display interface mgmt 0 — MGMT0 详细')
code('XG1X2# display interface mgmt 0')
code('')
code('Interface MGMT0')
code('  IP Address:       192.168.1.90/24')
code('  Default Gateway:  192.168.1.1')
code('  Status:           up')
code('  Hardware:         Ethernet, MAC: 80:BA:16:XX:XX:XX')
code('  MTU:              1500')

heading2('5.6  display ntp — NTP 状态')
code('XG1X2# display ntp')
code('')
code('NTP Status:')
code('  NTP Server:    210.72.145.44')
code('  Timezone:      Asia/Shanghai')
code('  Enabled:       Yes')
code('  Synced:        Yes')
code('  State:         OK')
code('  Offset:        12 ms')
code('  Last Sync:     2026-04-03 10:00:00')

heading2('5.7  display logging — 运行日志')
code('XG1X2# display logging              ← 查看最新日志')
code('XG1X2# display logging 2           ← 分页查看，第2页（每页约20条）')

heading2('5.8  display current-configuration — 当前运行配置')
code('XG1X2# display current-configuration')
para('显示内存中当前生效的配置（未保存重启后丢失）。')

heading2('5.9  display startup-configuration — 启动配置')
code('XG1X2# display startup-configuration')
para('显示保存到 flash 的启动配置（重启后生效）。')

heading2('5.10  display vlan — VLAN 配置')
code('XG1X2# display vlan')

heading2('5.11  show users — 本地用户列表')
code('XG1X2# show users')
code('')
code('User             Privilege  Status')
code('--------------------------------------')
code('root             15         active')
code('operator         5          active')

# ========== 第6章 操作命令 ==========
heading1('6  操作命令（Privileged 模式）')
heading2('6.1  switch to — 光路切换')
para('将光路切换到指定端口：')
code('XG1X2# switch to port1')
code('Switch to port 1 OK')
code('XG1X2# switch to port2')
code('Switch to port 2 OK')
para('切换后可通过 display optical-switch status 确认当前光路状态。')

heading2('6.2  ping — 连通性测试')
code('XG1X2# ping 192.168.1.1')
code('PING 192.168.1.1: 56 data bytes')
code('64 bytes from 192.168.1.1: seq=0 ttl=64 time=1.234 ms')
code('64 bytes from 192.168.1.1: seq=1 ttl=64 time=1.123 ms')
code('64 bytes from 192.168.1.1: seq=2 ttl=64 time=1.089 ms')
code('64 bytes from 192.168.1.1: seq=3 ttl=64 time=1.201 ms')
code('--- 192.168.1.1 ping statistics ---')
code('4 packets transmitted, 4 received')
para()
para('指定发包次数：')
code('XG1X2# ping 192.168.1.1 10')

heading2('6.3  traceroute — 路由追踪')
code('XG1X2# traceroute 8.8.8.8')

heading2('6.4  ssh — 远程 SSH 连接')
code('XG1X2# ssh admin@192.168.1.100')
code('Connecting to admin@192.168.1.100...')

heading2('6.5  telnet — 远程 Telnet 连接')
code('XG1X2# telnet 192.168.1.100')
code('SW-01# telnet 192.168.1.100 8022    ← 指定端口')

heading2('6.6  ntp sync — 立即同步 NTP')
code('XG1X2# ntp sync')

heading2('6.7  save memory — 保存配置')
code('XG1X2# save memory')
code('Configuration saved to flash.')
note('此命令将内存配置写入 flash。修改任何参数后必须执行，否则重启后丢失。')

heading2('6.8  reload — 重启设备')
code('XG1X2# reload')
code('Proceed with reload? [y/n]: y')
warn('重启期间设备无法管理，请提前告知相关人员。')

heading2('6.9  delete startup-configuration — 恢复出厂设置')
code('XG1X2# delete startup-configuration')
code('This will erase all configuration. Proceed? [y/n]: y')
warn('执行后所有配置参数将恢复为默认值，包括 IP 地址、管理密码等。设备将重启。')

# ========== 第7章 配置命令 ==========
heading1('7  配置命令（Config 模式）')
para('所有配置命令均在 configure terminal 之后执行。')
heading2('7.1  接口配置')
add_table(
    ['命令', '说明', '示例'],
    [
        ['interface mgmt 0', '进入 MGMT0 接口配置', 'interface mgmt 0'],
        ['ip address <ip> <mask>', '设置接口 IP 地址', 'ip address 192.168.1.90 255.255.255.0'],
        ['no ip address', '清除接口 IP', 'no ip address'],
        ['description <text>', '设置接口描述', 'description Management Port'],
    ],
    col_widths=[5, 5, 6]
)

heading2('7.2  网关与主机名')
add_table(
    ['命令', '说明', '示例'],
    [
        ['ip default-gateway <ip>', '设置默认网关', 'ip default-gateway 192.168.1.1'],
        ['hostname <name>', '设置主机名', 'hostname SW-01'],
        ['privilege password [<pwd>]', '修改特权模式密码', 'privilege password MySecret'],
    ],
    col_widths=[5, 5, 6]
)

heading2('7.3  服务开关')
add_table(
    ['命令', '说明'],
    [
        ['service telnet', '启用 Telnet'],
        ['no service telnet', '禁用 Telnet'],
        ['service ssh', '启用 SSH'],
        ['no service ssh', '禁用 SSH'],
    ],
    col_widths=[5, 11]
)

heading2('7.4  NTP 配置')
add_table(
    ['命令', '说明', '示例'],
    [
        ['ntp server <addr>', '设置 NTP 服务器', 'ntp server 210.72.145.44'],
        ['ntp enable', '启用 NTP 同步', 'ntp enable'],
        ['no ntp enable', '禁用 NTP 同步', 'no ntp enable'],
        ['ntp interval <sec>', '设置同步间隔（秒）', 'ntp interval 600'],
        ['no ntp interval', '恢复默认间隔（600秒）', 'no ntp interval'],
        ['clock timezone <tz>', '设置时区', 'clock timezone Asia/Shanghai'],
    ],
    col_widths=[5, 5, 6]
)
note('常用时区：Asia/Shanghai、Asia/Tokyo、UTC。设置时区后建议执行 ntp sync 立即同步。')

heading2('7.5  SNMP 配置')
add_table(
    ['命令', '说明', '示例'],
    [
        ['snmp-agent community <name>', '设置 SNMP 只读团体名', 'snmp-agent community public'],
        ['snmp-agent trap host <ip> [port]', '设置 Trap 目标地址', 'snmp-agent trap host 192.168.1.100'],
        ['no snmp-agent', '禁用 SNMP Trap', 'no snmp-agent'],
    ],
    col_widths=[5, 5, 6]
)

heading2('7.6  VLAN 配置')
add_table(
    ['命令', '说明', '示例'],
    [
        ['vlan <vid>', '创建 VLAN（1-4094）', 'vlan 10'],
        ['no vlan <vid>', '删除 VLAN', 'no vlan 10'],
        ['switchport mode access|trunk|hybrid', '设置端口模式', 'switchport mode trunk'],
        ['switchport access vlan <vid>', '设置 Access 端口 PVID', 'switchport access vlan 10'],
        ['switchport trunk allowed vlan <vid>', '设置 Trunk 允许 VLAN', 'switchport trunk allowed vlan 10'],
        ['switchport trunk native vlan <vid>', '设置 Trunk 本征 VLAN', 'switchport trunk native vlan 1'],
    ],
    col_widths=[5, 5, 6]
)

heading2('7.7  升级操作')
add_table(
    ['命令', '说明', '示例'],
    [
        ['copy scp://[user[:pwd]@]host:/path/file', '通过 SCP 下载升级包', 'copy scp://admin@192.168.1.10:/fw/xg1x2.tar.gz'],
        ['copy tftp://host/path/file', '通过 TFTP 下载升级包', 'copy tftp://192.168.1.10/xg1x2.tar.gz'],
        ['firmware verify', '验证已下载的升级包', 'firmware verify'],
        ['firmware apply', '应用已验证的升级包（自动重启）', 'firmware apply'],
    ],
    col_widths=[5, 5, 6]
)

# ========== 第8章 升级操作 ==========
heading1('8  升级操作')
heading2('8.1  通过 TFTP 升级')
para('步骤 1：准备 TFTP 服务器')
bullet('在电脑上安装 TFTP 服务器软件（如 tftpd32/tftpd64）')
bullet('将升级包文件放入 TFTP 服务器目录')
bullet('确保设备与 TFTP 服务器网络互通（可先 ping 确认）')
para()
para('步骤 2：下载升级包到设备')
code('XG1X2# copy tftp://192.168.1.10/xg1x2.tar.gz')
code('Connecting to tftp server 192.168.1.10...')
code('Downloading... Done.')
para()
para('步骤 3：验证升级包')
code('XG1X2# firmware verify')
code('Verifying... Done. Package is valid.')
para()
para('步骤 4：应用升级包（设备将自动重启）')
code('XG1X2# firmware apply')
code('Applying firmware... Device will reboot.')
warn('升级过程中请勿断电，否则可能导致系统损坏！')

heading2('8.2  通过 SCP 升级')
code('XG1X2# copy scp://admin:password@192.168.1.10:/fw/xg1x2.tar.gz')
code('XG1X2# firmware verify')
code('XG1X2# firmware apply')

heading2('8.3  版本回滚')
para('设备支持 A/B 双分区升级。如果新版本有问题，可以在 U-Boot 启动菜单中选择启动旧分区。具体操作请参考硬件手册。')

# ========== 第9章 SNMP ==========
heading1('9  SNMP 配置')
heading2('9.1  SNMP 参数')
add_table(
    ['参数', '默认值', '说明'],
    [
        ['SNMP 端口', '8116', 'Python Agent 监听端口'],
        ['SNMP 版本', 'v2c', '只支持 v2c'],
        ['SNMP Community', 'public', '只读'],
        ['Trap 端口', '162', '默认目标端口'],
        ['MIB OID 前缀', '1.3.6.1.4.1.60401.1.100', '私有 MIB OID'],
    ],
    col_widths=[4, 3, 9]
)

heading2('9.2  可查询对象（SNMP GET/SET/WALK）')
add_table(
    ['对象名', 'OID', '类型', '说明'],
    [
        ['xg1x2DeviceStatus', '...1', 'INTEGER', '设备状态（1=正常，2=告警）'],
        ['xg1x2SwitchPort', '...2', 'INTEGER (RW)', '当前光路端口（1或2）'],
        ['xg1x2SwitchCount', '...3', 'Counter32', '光路切换次数'],
        ['xg1x2DeviceModel', '...4', 'STRING (RO)', '设备型号'],
        ['xg1x2DeviceSerial', '...5', 'STRING (RO)', '设备序列号'],
        ['xg1x2SoftwareVersion', '...6', 'STRING (RO)', '软件版本'],
        ['xg1x2Uptime', '...7', 'TimeTicks (RO)', '设备运行时间'],
    ],
    col_widths=[5, 4, 3, 4]
)

heading2('9.3  SNMP Walk 示例')
code('# snmpwalk -v 2c -c public 192.168.1.90:8116 1.3.6.1.4.1.60401.1.100')

heading2('9.4  SNMP SET（光路切换）示例')
code('# snmpset -v 2c -c public 192.168.1.90:8116 \\')
code('  1.3.6.1.4.1.60401.1.100.2 i 2')
code('← 将光路切换到 Port 2')

heading2('9.5  Trap 事件类型')
add_table(
    ['事件', 'OID', '触发条件'],
    [
        ['coldStart', '...2.0.1', '设备冷启动'],
        ['xg1x2SwitchTrap', '...2.0.2', '光路切换完成'],
        ['xg1x2ConfigChange', '...2.0.3', '配置参数变更'],
    ],
    col_widths=[4, 4, 8]
)

# ========== 第10章 故障排除 ==========
heading1('10  故障排除')
heading2('10.1  Telnet 无法连接')
bullet('确认设备 Telnet 已启用：display startup-configuration 中有 "service telnet"')
bullet('确认网线连接正常，ETH 接口灯亮')
bullet('确认客户端电脑与设备 IP 在同一网段，或网关配置正确')
bullet('尝试 ping 设备 IP，确认网络连通')
bullet('Telnet 默认端口 23，确认无其他服务占用')
para()
para('步骤 2：检查 IP 配置')
code('XG1X2# display interface mgmt 0')
code('← 确认 IP 地址、子网掩码、网关是否正确')
para()
para('步骤 3：重启 Telnet 服务')
code('XG1X2# reload')
para()
para('步骤 4：通过串口重置 Telnet')
code('XG1X2# configure terminal')
code('XG1X2(config)# service telnet')
code('XG1X2(config)# no service telnet')
code('XG1X2(config)# service telnet')

heading2('10.2  串口无输出')
bullet('确认串口参数：115200 8N1，无流控制')
bullet('尝试按下回车键，看是否有提示符出现')
bullet('检查串口线是否正常，尝试换一根线')
bullet('确认设备已上电启动（等待 30 秒启动完成）')

heading2('10.3  修改 IP 后无法连接')
bullet('修改 IP 后必须执行 save memory + reload 才能生效')
bullet('reload 后用新 IP 连接，旧 IP 将无法访问')
bullet('如果忘记 IP，通过串口连接后 display interface mgmt 0 查看')

heading2('10.4  光路切换无反应')
bullet('通过串口执行 display optical-switch status 查看当前状态')
bullet('确认光电开关连接正常（PD0/PD1 输入正常）')
bullet('检查 GPIO 引脚连接是否正确')
bullet('通过 display system resources 确认 core 进程正常运行')

heading2('10.5  NTP 同步失败')
bullet('确认 ntp server 已配置：display ntp 查看')
bullet('确认设备可访问外网或 NTP 服务器（ping NTP 服务器地址）')
bullet('确认时区正确：clock timezone Asia/Shanghai')
bullet('手动触发同步：ntp sync，查看是否成功')

heading2('10.6  SNMP 查询无响应')
bullet('确认 SNMP Agent 运行：pgrep xg1x2_snmp_agent')
bullet('确认端口 8116 未被占用：netstat -ulnp | grep 8116')
bullet('确认 SNMP Community 正确：默认 public')
bullet('从 NMS 所在电脑 ping 设备 IP 确认网络连通')
bullet('确认防火墙未阻断 UDP 8116 端口')

heading2('10.7  忘记特权密码')
bullet('通过串口连接（物理串口无需密码）')
code('XG1X2> privilege')
code('Password: <输入当前特权密码>')
code('XG1X2# configure terminal')
code('XG1X2(config)# privilege password <新密码>')
para()
para('如果连串口密码也忘记，恢复出厂设置：')
code('XG1X2# delete startup-configuration')

heading2('10.8  升级后设备无法启动')
bullet('在 U-Boot 启动时按任意键进入启动菜单')
bullet('选择从旧分区启动（A/B 双分区）')
bullet('降级到正常版本后重新升级')

heading2('10.9  常见错误提示')
add_table(
    ['错误提示', '原因', '处理方法'],
    [
        ['% Access denied', '用户名或密码错误', '确认使用 operator/operator 登录，privilege 密码为 admin'],
        ['Configuration saved to flash', '保存成功', '无需处理，重启后配置生效'],
        ['Please save memory and restart', 'IP/网关修改后未保存重启', '执行 save memory + reload'],
        ['Failed to connect to core', 'core 进程未运行', '检查 /var/run/xg1x2/xg1x2_core.sock，重启设备'],
        ['NTP synchronization failed', 'NTP 服务器不可达', '检查网络连通性和 NTP 服务器地址'],
        ['Upgrade package invalid', '升级包损坏或不完整', '重新下载升级包并验证'],
    ],
    col_widths=[6, 6, 4]
)

# ========== 附录 ==========
doc.add_page_break()
heading1('附录 A  命令索引')
add_table(
    ['命令', '模式', '说明'],
    [
        ['privilege', 'User', '进入特权模式'],
        ['exit / quit', 'User', '断开连接'],
        ['configure terminal', 'Privileged', '进入全局配置模式'],
        ['end', 'Config/Config-If', '返回特权模式'],
        ['exit', 'Config/Config-If', '退出一级配置'],
        ['display version', 'Privileged', '显示版本信息'],
        ['display system resources', 'Privileged', '显示系统资源'],
        ['display optical-switch status', 'Privileged', '显示光开关状态'],
        ['display ip interface brief', 'Privileged', '显示 IP 接口摘要'],
        ['display interface mgmt 0', 'Privileged', '显示 MGMT0 详细信息'],
        ['display ntp', 'Privileged', '显示 NTP 状态'],
        ['display logging [page]', 'Privileged', '显示运行日志'],
        ['display current-configuration', 'Privileged', '显示当前配置'],
        ['display startup-configuration', 'Privileged', '显示启动配置'],
        ['display vlan', 'Privileged', '显示 VLAN 配置'],
        ['show users', 'Privileged', '显示用户列表'],
        ['switch to port1|port2', 'Privileged', '切换光路'],
        ['ping <host> [count]', 'Privileged', '连通性测试'],
        ['traceroute <host>', 'Privileged', '路由追踪'],
        ['ssh <user@host>', 'Privileged', 'SSH 远程连接'],
        ['telnet <host> [port]', 'Privileged', 'Telnet 远程连接'],
        ['ntp sync', 'Privileged', '手动触发 NTP 同步'],
        ['save memory', 'Privileged', '保存配置到 flash'],
        ['reload', 'Privileged', '重启设备'],
        ['delete startup-configuration', 'Privileged', '恢复出厂设置'],
        ['hostname <name>', 'Config', '设置主机名'],
        ['ip default-gateway <ip>', 'Config', '设置默认网关'],
        ['service telnet / no service telnet', 'Config', '启用/禁用 Telnet'],
        ['service ssh / no service ssh', 'Config', '启用/禁用 SSH'],
        ['ntp server <addr>', 'Config', '设置 NTP 服务器'],
        ['ntp enable / no ntp enable', 'Config', '启用/禁用 NTP'],
        ['ntp interval <sec>', 'Config', '设置同步间隔'],
        ['clock timezone <tz>', 'Config', '设置时区'],
        ['snmp-agent community <name>', 'Config', '设置 SNMP 团体名'],
        ['snmp-agent trap host <ip> [port]', 'Config', '设置 Trap 目标'],
        ['no snmp-agent', 'Config', '禁用 SNMP Trap'],
        ['vlan <vid> / no vlan <vid>', 'Config', '创建/删除 VLAN'],
        ['interface mgmt 0', 'Config', '进入 MGMT0 配置'],
        ['privilege password [<pwd>]', 'Config', '修改特权密码'],
        ['copy scp://...', 'Privileged', 'SCP 下载升级包'],
        ['copy tftp://...', 'Privileged', 'TFTP 下载升级包'],
        ['firmware verify', 'Privileged', '验证升级包'],
        ['firmware apply', 'Privileged', '应用升级包'],
    ],
    col_widths=[6, 2.5, 7.5]
)

doc.add_page_break()
heading1('附录 B  快捷键')
add_table(
    ['按键', '功能'],
    [
        ['Enter', '执行命令 / 确认输入'],
        ['Tab', '命令补全（部分支持）'],
        ['Backspace', '删除上一个字符'],
        ['Ctrl+C', '取消当前输入'],
        ['? (在命令后)', '显示该命令的帮助'],
    ],
    col_widths=[4, 12]
)

# ========== 保存 ==========
import os
out_path = '/home/ubuntu/xg1x2/docs/manual/OSW-BOX_用户操作手册_v1.0.docx'
doc.save(out_path)
print(f'文档已生成: {out_path}')
