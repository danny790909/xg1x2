#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
生成 OSW-BOX 测试SOP Word 文档
"""
from docx import Document
from docx.shared import Pt, RGBColor, Cm
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml.ns import qn
from docx.oxml import OxmlElement
import datetime

doc = Document()

# 页面设置
section = doc.sections[0]
section.page_width   = Cm(21)
section.page_height  = Cm(29.7)
section.left_margin  = Cm(2.5)
section.right_margin = Cm(2.5)
section.top_margin   = Cm(2.5)
section.bottom_margin = Cm(2.5)

# 辅助函数
def set_run(run, name='Consolas', size=10, bold=False, color=None, italic=False):
    run.font.name = name
    run.font.size = Pt(size)
    run.font.bold = bold
    run.font.italic = italic
    if color:
        run.font.color.rgb = RGBColor(*color)

def h1(text):
    p = doc.add_heading(text, level=1)
    p.runs[0].font.name = '微软雅黑'
    p.runs[0].font.size = Pt(16)
    p.runs[0].font.bold = True

def h2(text):
    p = doc.add_heading(text, level=2)
    p.runs[0].font.name = '微软雅黑'
    p.runs[0].font.size = Pt(13)
    p.runs[0].font.bold = True

def h3(text):
    p = doc.add_heading(text, level=3)
    p.runs[0].font.name = '微软雅黑'
    p.runs[0].font.size = Pt(11)
    p.runs[0].font.bold = True

def p(text='', bold=False, indent=0, italic=False, color=None, align=WD_ALIGN_PARAGRAPH.LEFT, size=10):
    pp = doc.add_paragraph()
    pp.alignment = align
    pp.paragraph_format.left_indent = Cm(indent)
    if text:
        run = pp.add_run(text)
        set_run(run, '微软雅黑', size, bold=bold, italic=italic, color=color)
    return pp

def code(text):
    pp = doc.add_paragraph()
    pp.paragraph_format.left_indent = Cm(1)
    pp.paragraph_format.space_before = Pt(1)
    pp.paragraph_format.space_after = Pt(1)
    run = pp.add_run(text)
    set_run(run, 'Consolas', 9, color=(0x1F, 0x49, 0x7D))

def bullet(text, level=0):
    pp = doc.add_paragraph(style='List Bullet')
    pp.paragraph_format.left_indent = Cm(1 + level * 0.5)
    run = pp.add_run(text)
    set_run(run, '微软雅黑', 10)
    return pp

def checkbox(text):
    pp = doc.add_paragraph()
    pp.paragraph_format.left_indent = Cm(0.5)
    run = pp.add_run('☐ ' + text)
    set_run(run, '微软雅黑', 10)

def underline(n=40):
    pp = doc.add_paragraph()
    run = pp.add_run('_' * n)
    set_run(run, 'Consolas', 10)

def sep():
    doc.add_paragraph()

def shade_cell(cell, fill_hex):
    tc = cell._tc
    tcPr = tc.get_or_add_tcPr()
    shd = OxmlElement('w:shd')
    shd.set(qn('w:val'), 'clear')
    shd.set(qn('w:color'), 'auto')
    shd.set(qn('w:fill'), fill_hex)
    tcPr.append(shd)

def make_table(headers, rows, col_widths=None):
    table = doc.add_table(rows=0, cols=len(headers))
    table.style = 'Table Grid'
    row = table.add_row()
    for i, h in enumerate(headers):
        cell = row.cells[i]
        cell.text = h
        shade_cell(cell, '1F497D')
        for pp in cell.paragraphs:
            for run in pp.runs:
                run.font.name = '微软雅黑'
                run.font.size = Pt(9)
                run.font.bold = True
                run.font.color.rgb = RGBColor(0xFF, 0xFF, 0xFF)
    for rd in rows:
        row = table.add_row()
        for i, v in enumerate(rd):
            row.cells[i].text = str(v)
            for pp in row.cells[i].paragraphs:
                for run in pp.runs:
                    run.font.name = '微软雅黑'
                    run.font.size = Pt(9)
    if col_widths:
        for i, w in enumerate(col_widths):
            for cell in table.columns[i].cells:
                cell.width = Cm(w)
    return table

def test_item(title, purpose, steps, expected, result_fill=True):
    h2(title)
    # 目的
    pp = doc.add_paragraph()
    run = pp.add_run('【测试目的】')
    run.font.bold = True
    run.font.name = '微软雅黑'
    run.font.size = Pt(10)
    p(purpose, indent=0)
    # 步骤
    pp = doc.add_paragraph()
    run = pp.add_run('【操作步骤】')
    run.font.bold = True
    run.font.name = '微软雅黑'
    run.font.size = Pt(10)
    for step in steps:
        if isinstance(step, tuple):
            code(step[0])
            if len(step) > 1 and step[1]:
                for s in step[1]:
                    bullet(s, level=1)
        else:
            bullet(step)
    # 预期
    pp = doc.add_paragraph()
    run = pp.add_run('【预期结果】')
    run.font.bold = True
    run.font.name = '微软雅黑'
    run.font.size = Pt(10)
    for ex in expected:
        bullet(ex)
    # 结果
    pp = doc.add_paragraph()
    run = pp.add_run('【实际结果】')
    run.font.bold = True
    run.font.name = '微软雅黑'
    run.font.size = Pt(10)
    underline(40)
    pp = doc.add_paragraph()
    run = pp.add_run('【通过】')
    run.font.bold = True
    run.font.name = '微软雅黑'
    run.font.size = Pt(10)
    checkbox('是')
    checkbox('否')
    sep()

# ============================================================
# 封面
# ============================================================
pp = doc.add_paragraph()
pp.alignment = WD_ALIGN_PARAGRAPH.CENTER
pp.paragraph_format.space_before = Pt(60)
run = pp.add_run('OSW-BOX 1×2 光开关设备')
set_run(run, '微软雅黑', 24, bold=True)

pp = doc.add_paragraph()
pp.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = pp.add_run('测试 SOP')
set_run(run, '微软雅黑', 28, bold=True)

sep(); sep()
pp = doc.add_paragraph()
pp.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = pp.add_run('（出厂检验 / 中间商验收 / 最终用户收货）')
set_run(run, '微软雅黑', 12, color=(0x44, 0x44, 0x44))

sep(); sep(); sep()
info = [
    ('文件编号', 'OSW-BOX-SOP-001'),
    ('版    本', 'V1.0'),
    ('日    期', '2026-04-09'),
    ('设备型号', 'XG1X2-RM-1x2'),
    ('固件版本', 'V1.0.8 及以上'),
]
tbl = doc.add_table(rows=0, cols=2)
tbl.style = 'Table Grid'
tbl.alignment = WD_ALIGN_PARAGRAPH.CENTER
for label, value in info:
    row = tbl.add_row()
    row.cells[0].text = label
    row.cells[1].text = value
    for cell in row.cells:
        for pp in cell.paragraphs:
            for run in pp.runs:
                run.font.name = '微软雅黑'
                run.font.size = Pt(11)
for cell in tbl.columns[0].cells:
    cell.width = Cm(4)
for cell in tbl.columns[1].cells:
    cell.width = Cm(6)

doc.add_page_break()

# ============================================================
# 目录
# ============================================================
h1('目录')
toc = [
    '1. 测试目的与范围',
    '2. 测试环境准备',
    '3. 设备初始状态确认',
    '4. 测试前准备：记录设备标签信息',
    '5. 测试项目',
    '    5.1  设备信息验证（型号/序列号/MAC地址）',
    '    5.2  串口登录',
    '    5.3  Telnet 登录',
    '    5.4  特权模式切换',
    '    5.5  设备版本查看',
    '    5.6  系统资源查看',
    '    5.7  网络连通性测试（Ping）',
    '    5.8  光路切换测试',
    '    5.9  光路切换后重启保持测试',
    '    5.10 NTP 时间同步',
    '    5.11 SNMP 查询测试',
    '    5.12 SNMP SET 切换光路',
    '    5.13 SNMP Trap 告警测试',
    '    5.14 用户管理与密码修改',
    '    5.15 网络初始化配置',
    '    5.16 恢复出厂设置',
    '6. 测试完成后回归初始值',
    '7. 测试记录总表',
    '附录 A  SNMP OID 参考表',
    '附录 B  CLI 命令速查',
]
for item in toc:
    pp = doc.add_paragraph(item)
    pp.paragraph_format.left_indent = Cm(1 if item.startswith('    ') else 0)
    pp.runs[0].font.name = '微软雅黑'
    pp.runs[0].font.size = Pt(10)

doc.add_page_break()

# ============================================================
# 第1章
# ============================================================
h1('1. 测试目的与范围')
h2('1.1 测试目的')
p('验证 OSW-BOX 1×2 光开关设备在出厂默认状态下的各项功能是否正常工作，确认设备可正常交付使用。')
h2('1.2 适用范围')
bullet('设备型号：XG1X2-RM-1x2')
bullet('固件版本：V1.0.8 及以上')
bullet('测试阶段：出厂检验 / 中间商验收 / 最终用户收货')

# ============================================================
# 第2章
# ============================================================
h1('2. 测试环境准备')
h2('2.1 测试设备与工具')
make_table(
    ['序号', '项目', '说明'],
    [
        ['1', '测试电脑', 'Windows/Linux，带网络和串口'],
        ['2', '串口线', 'USB转TTL串口线（115200, 8N1）'],
        ['3', '网线', 'Cat5e 及以上'],
        ['4', '直流电源', '12V DC，功率 ≥ 10W'],
        ['5', 'SNMP 测试工具', 'Linux: snmpwalk/snmpset（net-snmp套件）'],
        ['6', 'Telnet 客户端', 'Windows: MobaXterm/PuTTY；Linux: telnet'],
        ['7', '串口软件', 'Windows: MobaXterm；Linux: minicom 或 screen'],
        ['8', 'NTP 服务器（可选）', '用于 NTP 同步测试'],
    ],
    [1.5, 4, 9.5]
)

h2('2.2 设备默认参数')
make_table(
    ['参数', '默认值'],
    [
        ['管理 IP', '192.168.1.90'],
        ['子网掩码', '255.255.255.0'],
        ['默认网关', '192.168.5.1'],
        ['Telnet 端口', '8023'],
        ['SNMP 端口', '8116'],
        ['SNMP Community', 'public'],
        ['用户名（特权）', 'root'],
        ['密码（特权）', 'root'],
        ['用户名（操作）', 'operator'],
        ['密码（操作）', 'operator'],
        ['初始光路', 'Port 1'],
        ['时区', 'Asia/Tokyo'],
    ],
    [5, 10]
)

h2('2.3 测试电脑网络配置')
p('将测试电脑的 IP 设置为与设备同一网段（默认 192.168.1.x），例如：')
code('IP 地址:   192.168.1.100')
code('子网掩码:  255.255.255.0')
code('网关:      192.168.1.1')

# ============================================================
# 第3章
# ============================================================
h1('3. 设备初始状态确认')
p('在开始测试前，请先确认设备处于出厂状态：')
bullet('设备上电，观察前面板指示灯：')
p2 = doc.add_paragraph(); p2.paragraph_format.left_indent = Cm(2)
bullet('Power LED（绿色）：上电后亮起', level=1)
bullet('Run LED（绿色）：1Hz 闪烁（正常运行）', level=1)
bullet('Port1 LED（绿色）：光路在 Port1 时亮', level=1)
bullet('Port2 LED（绿色）：光路在 Port2 时亮', level=1)
bullet('等待 30 秒，让系统完全启动')
bullet('用串口或 Telnet 连接设备，确认可正常登录')

# ============================================================
# 第4章
# ============================================================
h1('4. 测试前准备：记录设备标签信息')
h2('4.1 读取设备标签（实物）')
p('观察设备前面板或侧面标签，记录以下信息：')
make_table(
    ['项目', '标签值（实物）'],
    [
        ['设备型号', ''],
        ['序列号（Serial No.）', ''],
        ['MAC 地址', ''],
        ['生产日期', ''],
    ],
    [5, 10]
)

h2('4.2 读取设备信息（软件）')
p('通过串口或 Telnet 登录设备，执行以下命令：')
code('Micas# display version')
p('记录命令输出：')
make_table(
    ['项目', '软件值'],
    [
        ['Device Model', ''],
        ['Hardware Ver', ''],
        ['Software Ver', ''],
        ['Bootloader Ver', ''],
        ['Serial Number', ''],
        ['MAC Address', ''],
    ],
    [5, 10]
)

h2('4.3 比对验证')
make_table(
    ['检查项', '标签值', '软件值', '是否一致'],
    [
        ['设备型号', '', '', '□ 是  □ 否'],
        ['序列号', '', '', '□ 是  □ 否'],
        ['MAC 地址', '', '', '□ 是  □ 否'],
    ],
    [3.5, 3.5, 3.5, 4.5]
)
pp = doc.add_paragraph()
pp.paragraph_format.space_before = Pt(6)
run = pp.add_run('注意：如果软件读取的 Device Model 显示为 "Unknown"，请检查 UBoot 环境变量是否已正确配置产品型号（联系技术支持）。')
set_run(run, '微软雅黑', 9, italic=True, color=(0xCC, 0x00, 0x00))

# ============================================================
# 第5章
# ============================================================
doc.add_page_break()
h1('5. 测试项目')

# 5.1
test_item(
    '5.1  设备信息验证（型号/序列号/MAC地址）',
    '确认设备标签信息与系统读取信息一致。',
    [
        '完成第 4 节"测试前准备"的操作，记录并比对标签信息。',
        '执行 display version 命令，确认 Device Model / Serial Number / MAC Address 均正确显示。',
    ],
    [
        'Device Model 显示实际设备型号（如 XG1X2-RM-1x2）',
        'Serial Number 显示实际序列号',
        'MAC Address 显示实际 MAC 地址',
        '无乱码或 "Unknown"',
    ]
)

# 5.2
test_item(
    '5.2  串口登录',
    '验证通过串口 CLI 登录设备的功能。',
    [
        '将串口线一端连接设备 console 口，另一端连接测试电脑 USB 口。',
        ('打开串口软件（如 MobaXterm），配置参数：', [
            '波特率（Baud Rate）：115200',
            '数据位（Data Bits）：8',
            '停止位（Stop Bits）：1',
            '校验位（Parity）：None',
            '流控制（Flow Control）：None',
        ]),
        '按 Enter 键，出现登录提示：',
        '输入用户名 operator，按 Enter：',
        '输入密码 operator，按 Enter（密码不显示）：',
    ],
    [
        '串口连接正常，无乱码',
        '显示登录提示符 Username:',
        '输入密码时无回显（不显示字符）',
        '登录后显示 Micas> 提示符',
    ]
)
code('XG1X2 Optical Switch')
code('Username:')
code('Username: operator')
code('Password:')
code("User mode. Type 'privilege' to enter privilege mode.")
code('Micas>')

# 5.3
test_item(
    '5.3  Telnet 登录',
    '验证通过 Telnet 远程管理设备的功能。',
    [
        '确认测试电脑 IP 与设备 IP（默认 192.168.1.90）在同一网段。',
        ('在测试电脑上执行 Telnet 连接：', []),
        '连接成功后，显示：',
        '输入用户名 root，按 Enter；输入密码 root，按 Enter：',
    ],
    [
        'Telnet 连接成功（3秒内响应）',
        '显示欢迎信息和登录提示',
        '用户名/密码验证成功',
    ]
)
code('telnet 192.168.1.90 8023')
code('XG1X2 Optical Switch')
code('Username: root')
code("User mode. Type 'privilege' to enter privilege mode.")
code('Micas>')

# 5.4
test_item(
    '5.4  特权模式切换',
    '验证从普通用户模式切换到特权（Privilege）模式。',
    [
        '在 User mode 提示符 Micas> 下，输入 privilege，按 Enter：',
        '输入特权密码 root，按 Enter：',
    ],
    [
        '输入 privilege 后出现 Password: 提示',
        '输入正确密码后提示符变为 Micas#',
        '提示符中包含 #（表示特权模式）',
    ]
)
code('Micas> privilege')
code('Password:')
code('Micas#')

# 5.5
test_item(
    '5.5  设备版本查看',
    '验证设备版本信息显示正常。',
    [
        '在 Micas# 提示符下执行：',
    ],
    [
        '显示完整版本信息',
        'Device Model / Serial Number / MAC 与标签一致',
        '无乱码或 "Unknown"',
    ]
)
code('Micas# display version')
code('  Device Model:    XG1X2-RM-1x2')
code('  Hardware Ver:    1.0')
code('  Software Ver:    1.0.8')
code('  Bootloader Ver:  1.0.0')
code('  Serial Number:   XG1X2-20260409-001')
code('  MAC Address:     80:BA:16:01:A3:A4')

# 5.6
test_item(
    '5.6  系统资源查看',
    '验证系统资源（CPU/内存/运行时间）显示正常。',
    [''],
    [
        'CPU/内存使用率合理（< 50%）',
        'Power 显示 OK',
        'Uptime 为自本次启动后的时间',
        'Device 字段显示正确型号（非 Unknown）',
    ]
)
code('Micas# display system resources')
code('  CPU Usage:       1.5%')
code('  Memory:         8.2 MB / 64.0 MB (12.8% used)')
code('  Power:          OK')
code('  Uptime:         0 days 0:00:35')
code('  Firmware:       XG1X2 1.0.8')
code('  Device:         XG1X2-RM-1x2')

# 5.7
test_item(
    '5.7  网络连通性测试（Ping）',
    '验证设备网络连通性。',
    [
        '确认测试电脑 IP（如 192.168.1.100），确保与设备 IP 同一网段且网络互通。',
        '在设备上 Ping 测试电脑：',
    ],
    [
        'Ping 成功，收到响应',
        '无丢包（0% packet loss）',
        '延迟正常（< 10ms，同一局域网）',
    ]
)
code('Micas# ping 192.168.1.100')
code('PING 192.168.1.100: 56 data bytes')
code('64 bytes from 192.168.1.100: seq=0 ttl=64 time=1.234 ms')
code('64 bytes from 192.168.1.100: seq=1 ttl=64 time=0.876 ms')
code('64 bytes from 192.168.1.100: seq=2 ttl=64 time=1.102 ms')
code('64 bytes from 192.168.1.100: seq=3 ttl=64 time=0.989 ms')
code('')
code('--- 192.168.1.100 ping statistics ---')
code('4 packets transmitted, 4 received, 0% packet loss')

# 5.8
test_item(
    '5.8  光路切换测试',
    '验证光路切换功能及 LED 指示灯联动。',
    [
        ('步骤1：查看当前光路状态', []),
        ('步骤2：切换到 Port 2', []),
        ('观察：Port2 LED（绿色）亮起，Port1 LED 熄灭。', []),
        ('步骤3：切换回 Port 1', []),
        '观察：Port1 LED（绿色）亮起，Port2 LED 熄灭。',
    ],
    [
        'switch to port2 执行成功，显示 "Switch to port 2 OK"',
        '切换后 display optical-switch status 显示 Port: 2',
        '切换后 Switch Count 递增',
        'LED 指示灯与光路同步（Port1 LED ↔ Port2 LED 正确切换）',
        '切换回 Port 1 后状态同样正确',
    ]
)
code('Micas# display optical-switch status')
code('Micas# switch to port2')
code('Switch to port 2 OK')
code('')
code('Micas# display optical-switch status')
code('  Optical Switch Status')
code('  =======================')
code('  Port:          2 (ACTIVE)')
code('  Status:        OK')
code('  Switch Count:  XXXX')
code('  Last Switch:   2026-04-09 HH:MM:SS')
code('')
code('Micas# switch to port1')
code('Switch to port 1 OK')

# 5.9
doc.add_page_break()
test_item(
    '5.9  光路切换后重启保持测试',
    '验证设备重启后光路位置保持不变（掉电记忆功能）。',
    [
        ('步骤1：记录初始光路', [
            '执行 switch to port2，记录 Port = 2，Switch Count = N',
        ]),
        ('步骤2：重启设备', [
            '执行 reload，等待约 30 秒让设备完全重启',
            '观察 Power LED 和 Run LED 正常亮起闪烁',
        ]),
        ('步骤3：重新登录并检查光路状态', [
            '重新 Telnet 或串口登录',
            '执行 display optical-switch status',
            '观察：光路是否仍为 Port 2；Switch Count 是否仍为 N',
        ]),
        ('步骤4：交叉验证', [
            '切换到 Port 1，重启，验证同样保持',
        ]),
    ],
    [
        '重启后光路保持为 Port 2（重启前切换到的端口）',
        'Switch Count 在重启后不变',
        'Port2 LED 与显示状态一致',
    ]
)

# 5.10
test_item(
    '5.10 NTP 时间同步',
    '验证设备可从 NTP 服务器同步时间。',
    [
        '【注意】NTP 功能需要设备可访问互联网。若测试环境无外网，可跳过本测试项。',
        ('步骤1：查看 NTP 当前状态', []),
        ('步骤2：配置 NTP 服务器（进入配置模式）', []),
        ('步骤3：触发同步', []),
        ('步骤4：查看同步结果（等待 5-10 秒后）', []),
    ],
    [
        'NTP Server 显示配置的服务器地址',
        'Synced 显示 Yes（如果无外网连接则显示 No，属正常）',
        '显示正确的时区（Asia/Tokyo）',
        'Last Sync 时间已更新',
    ]
)
code('Micas# display ntp')
code('Micas# configure terminal')
code('Micas(config)# ntp server pool.ntp.org')
code('NTP server set to pool.ntp.org')
code("Use 'ntp sync' to synchronize now.")
code('Micas(config)# end')
code('Micas# ntp sync')
code('NTP sync triggered...')
code('Micas# display ntp')

# 5.11
test_item(
    '5.11 SNMP 查询测试',
    '验证通过 SNMP 协议查询设备状态。',
    [
        ('步骤1：查询当前光路端口', []),
        ('步骤2：查询设备型号', []),
        ('步骤3：查询序列号', []),
        ('步骤4：WALK 遍历所有对象', []),
    ],
    [
        'GET 查询成功，返回正确数据类型',
        'WALK 返回所有 7 个对象',
        '值与 display version 命令输出一致',
        '无 SNMP Error（noSuchName 等）',
    ]
)
code('snmpget -v 2c -c public 192.168.1.90:8116 \\')
code('    1.3.6.1.4.1.60401.1.100.1.1.2')
code('=> iso.3.6.1.4.1.60401.1.100.1.1.2 = INTEGER: 1')
code('')
code('snmpwalk -v 2c -c public 192.168.1.90:8116 \\')
code('    1.3.6.1.4.1.60401.1.100.1.1')
make_table(
    ['OID 末尾', '对象名', '数据类型', '示例值'],
    [
        ['.1', 'DeviceStatus', 'INTEGER', '1 (=OK)'],
        ['.2', 'SwitchPort', 'INTEGER', '1 (=Port1) / 2 (=Port2)'],
        ['.3', 'SwitchCount', 'Counter32', 'XX'],
        ['.4', 'DeviceModel', 'STRING', '"XG1X2-RM-1x2"'],
        ['.5', 'DeviceSerial', 'STRING', '"XG1X2-XXXXXXXX-XXX"'],
        ['.6', 'SoftwareVersion', 'STRING', '"1.0.8"'],
        ['.7', 'Uptime', 'Timeticks', '(XXXX) 0:00:00.00'],
    ],
    [2.5, 3.5, 3, 6]
)

# 5.12
test_item(
    '5.12 SNMP SET 切换光路',
    '验证通过 SNMP SET 命令远程控制光路切换。',
    [
        '步骤1：记录切换前状态（当前 Port 和 Switch Count N）',
        ('步骤2：通过 SNMP SET 切换到 Port 2', []),
        '步骤3：验证 Switch Count 应为 N+1',
        ('步骤4：通过 SNMP SET 切换回 Port 1', []),
    ],
    [
        'SET 命令成功执行（返回新值）',
        'Switch Count 递增',
        '设备上 LED 指示灯同步变化',
        'SET 无效值（如 SET 3）返回错误',
    ]
)
code('snmpset -v 2c -c public 192.168.1.90:8116 \\')
code('    1.3.6.1.4.1.60401.1.100.1.1.2 i 2')
code('=> iso.3.6.1.4.1.60401.1.100.1.1.2 = INTEGER: 2')
code('')
code('snmpset -v 2c -c public 192.168.1.90:8116 \\')
code('    1.3.6.1.4.1.60401.1.100.1.1.2 i 1')

# 5.13
test_item(
    '5.13 SNMP Trap 告警测试',
    '验证设备主动发送 SNMP Trap 告警的功能。',
    [
        ('步骤1：在测试电脑（Linux）上启动 Trap 监听：', []),
        '步骤2：触发 Trap（通过 CLI 切换光路）',
        '步骤3：观察 NMS 端是否收到 Trap 通知',
    ],
    [
        '光路切换后 NMS 收到 Trap（5 秒内）',
        'Trap 包含当前端口号（Port=2）',
        'Trap 包含切换计数',
    ]
)
code('snmptrapd -f -Lo udp:162 &')
code('')
code('Micas# switch to port2')
code('=> NMS 收到 Trap:')
code('2026-04-09 HH:MM:SS 192.168.1.90 [udp:162]:')
code('iso.3.6.1.4.1.60401.1.100.200.1  [xg1x2SwitchNotification]')
code('  iso.3.6.1.4.1.60401.1.100.1.1.2 = INTEGER: 2')
code('  iso.3.6.1.4.1.60401.1.100.1.1.3 = Counter32: XX')

# 5.14
test_item(
    '5.14 用户管理与密码修改',
    '验证用户管理和密码修改功能。',
    [
        ('步骤1：查看在线用户', []),
        ('步骤2：修改特权密码', []),
        '步骤3：退出并重新登录，确认新密码有效。',
        '步骤4：测试完成后恢复默认密码（见第 6 节）。',
    ],
    [
        'show users 正确显示用户名和权限级别',
        '密码修改成功，无乱码',
        '新密码可正常登录',
    ]
)
code('Micas# show users')
code('User             Privilege  Status')
code('--------------------------------------')
code('root             15         active')
code('operator         5          active')
code('')
code('Micas# password root')
code('Changing password for root')
code('New password: ********')
code('Confirm: ********')
code('Password changed successfully')

# 5.15
test_item(
    '5.15 网络初始化配置',
    '验证设备 IP 地址可通过 CLI 修改并保存。',
    [
        ('步骤1：进入配置模式', []),
        ('步骤2：配置管理接口 IP', []),
        ('步骤3：配置默认网关', []),
        ('步骤4：保存配置', []),
        ('步骤5：用新 IP 登录 Telnet 验证', []),
        '【注意】测试完成后需恢复默认 IP（见第 6 节）。',
    ],
    [
        'IP 地址设置成功',
        '网关设置成功',
        '配置保存后重启不丢失',
        '新 IP 可正常 Telnet 登录',
    ]
)
code('Micas# configure terminal')
code('Micas(config)# interface mgmt 0')
code('Micas(config-if)# ip address 192.168.5.88 255.255.255.0')
code('IP address set to 192.168.5.88/255.255.255.0')
code('Micas(config-if)# end')
code('Micas(config)# ip default-gateway 192.168.5.1')
code('Micas# save memory')
code('Configuration saved.')
code('')
code('telnet 192.168.5.88 8023')

# 5.16
test_item(
    '5.16 恢复出厂设置',
    '验证设备可执行恢复出厂设置（清除所有配置）。',
    [
        ('步骤1：执行恢复出厂设置', []),
        ('步骤2：重启设备', []),
        ('步骤3：验证', []),
    ],
    [
        '所有配置恢复为出厂默认值',
        'IP = 192.168.1.90',
        '光路 = Port 1',
        '密码 = root/root',
        '无残留测试数据',
    ]
)
code('Micas# delete startup-configuration')
code('This will delete all configuration and reset to factory defaults.')
code('Continue? [Y/N]: Y')
code('Configuration deleted. Please reboot.')
code('')
code('Micas# reload')

# ============================================================
# 第6章
# ============================================================
doc.add_page_break()
h1('6. 测试完成后回归初始值')
p('完成所有测试后，执行以下操作将设备恢复到出厂默认状态：')

h2('6.1 恢复光路')
code('Micas# switch to port1')

h2('6.2 恢复网络配置')
code('Micas# configure terminal')
code('Micas(config)# interface mgmt 0')
code('Micas(config-if)# ip address 192.168.5.88 255.255.255.0')
code('Micas(config-if)# end')
code('Micas(config)# ip default-gateway 192.168.5.1')
code('Micas(config)# end')

h2('6.3 保存配置')
code('Micas# save memory')
code('Configuration saved.')

h2('6.4 恢复默认密码')
code('Micas# password root')
code('Changing password for root')
code('New password: root')
code('Confirm: root')
code('Password changed successfully')

h2('6.5 回归值确认清单')
make_table(
    ['参数', '期望值', '实际值', '确认'],
    [
        ['光路位置', 'Port 1', '', '☐'],
        ['IP 地址', '192.168.5.88', '', '☐'],
        ['子网掩码', '255.255.255.0', '', '☐'],
        ['默认网关', '192.168.5.1', '', '☐'],
        ['Telnet 端口', '8023', '', '☐'],
        ['SNMP 端口', '8116', '', '☐'],
        ['特权密码', 'root', '', '☐'],
        ['NTP 配置', '清除', '', '☐'],
    ],
    [3.5, 3.5, 3.5, 3.5]
)

# ============================================================
# 第7章
# ============================================================
h1('7. 测试记录总表')
h2('7.1 设备基本信息')
make_table(
    ['项目', '内容'],
    [
        ['设备型号', ''],
        ['序列号', ''],
        ['MAC 地址', ''],
        ['硬件版本', ''],
        ['软件版本', ''],
        ['Bootloader 版本', ''],
        ['测试日期', ''],
        ['测试人', ''],
    ],
    [4, 11]
)

h2('7.2 测试结果汇总')
make_table(
    ['序号', '测试项', '预期结果', '实际结果', '通过', '备注'],
    [
        ['T1', '设备信息验证（标签比对）', '型号/序列号/MAC 与标签一致', '', '□ 是 □ 否', ''],
        ['
