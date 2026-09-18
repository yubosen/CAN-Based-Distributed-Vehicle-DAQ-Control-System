# ============================================================
#  PCAN OBD-II 模拟器（自动响应器 · 三阶段告警测试版）
#  监听探索者板发来的 0x7DF 请求帧，自动回复 0x7E8 响应帧
#
#  测试序列（循环）：
#   阶段1 正常巡航(20s): 车速60 转速2000 水温85 电压12.5 节气门30% 负荷40%
#   阶段2 超速(15s):     车速135 转速6500     -> 触发超速告警(>120)
#   阶段3 水温过高(15s):  车速40 转速1800 水温110 -> 触发水温告警(>105)
#
#  使用方法：
#    1. PCAN-USB 插入电脑（驱动已装好）
#    2. 右键本脚本 -> 使用 PowerShell 运行
#    3. 板子周期发 0x7DF 请求，本程序自动回 0x7E8
#    4. 观察仪表盘：正常值 -> 超速告警 -> 水温告警 -> 循环
#  按 Ctrl+C 停止
# ============================================================

Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;

public struct PCANMsg
{
    public uint ID;
    public byte MSGTYPE;
    public byte LEN;
    [MarshalAs(UnmanagedType.ByValArray, SizeConst = 8)]
    public byte[] DATA;
}

public static class PCANApi
{
    [DllImport("PCANBasic.dll", CallingConvention = CallingConvention.StdCall)]
    public static extern uint CAN_Initialize(ushort channel, ushort baud);
    [DllImport("PCANBasic.dll", CallingConvention = CallingConvention.StdCall)]
    public static extern uint CAN_Uninitialize(ushort channel);
    [DllImport("PCANBasic.dll", CallingConvention = CallingConvention.StdCall)]
    public static extern uint CAN_Read(ushort channel, out PCANMsg msg, IntPtr ts);
    [DllImport("PCANBasic.dll", CallingConvention = CallingConvention.StdCall)]
    public static extern uint CAN_Write(ushort channel, ref PCANMsg msg);
}
"@

# PCAN 常量
$PCAN_USBBUS1   = 0x51     # 第一个 USB 通道
$PCAN_BAUD_500K = 0x001C   # 500 kbit/s
$PCAN_ERROR_OK  = 0

$ch = $PCAN_USBBUS1

# 初始化
$sts = [PCANApi]::CAN_Initialize($ch, $PCAN_BAUD_500K)
if ($sts -ne $PCAN_ERROR_OK) {
    Write-Host ("初始化失败, 错误码: 0x{0:X8}" -f $sts) -ForegroundColor Red
    Write-Host "请确认: 1) PCAN-USB 已插入并装好驱动  2) 未被 PCAN-View 占用" -ForegroundColor Yellow
    Read-Host "按回车退出"
    exit 1
}
Write-Host "==============================================" -ForegroundColor Green
Write-Host " PCAN OBD-II 模拟器 · 三阶段告警测试版" -ForegroundColor Green
Write-Host " 阶段1 正常巡航(60km/h 20s)" -ForegroundColor White
Write-Host " 阶段2 超速 135km/h (15s) -> 超速告警" -ForegroundColor Red
Write-Host " 阶段3 水温 110度 (15s) -> 水温告警" -ForegroundColor Yellow
Write-Host " 按 Ctrl+C 停止" -ForegroundColor Green
Write-Host "==============================================" -ForegroundColor Green

$t0 = [DateTime]::Now
$cycle = 0.0

# 根据时间确定当前阶段, 返回该阶段的模拟参数
function Get-PhaseParams($t) {
    $period = 50.0   # 一个完整循环 50 秒
    $tp = $t % $period
    if ($tp -lt 20.0) {
        # 阶段1: 正常巡航 60km/h
        return @{ name = "正常巡航";  speed = 60;  rpm = 2000; temp = 85;  volt = 12.5; throt = 30; load = 40 }
    }
    elseif ($tp -lt 35.0) {
        # 阶段2: 超速 135km/h
        return @{ name = "超速告警!"; speed = 135; rpm = 6500; temp = 85;  volt = 12.5; throt = 70; load = 75 }
    }
    else {
        # 阶段3: 水温过高 110 度
        return @{ name = "水温过高!"; speed = 40;  rpm = 1800; temp = 110; volt = 12.5; throt = 15; load = 25 }
    }
}

$lastPhase = ""
$frameCount = 0

while ($true) {
    $msg = New-Object PCANMsg
    $sts = [PCANApi]::CAN_Read($ch, [ref]$msg, [IntPtr]::Zero)

    if ($sts -eq $PCAN_ERROR_OK) {
        # 只处理 OBD-II 请求帧: ID=0x7DF, DATA = 02 01 <PID> ...
        if ($msg.ID -eq 0x7DF -and $msg.LEN -ge 3 -and $msg.DATA[0] -eq 0x02 -and $msg.DATA[1] -eq 0x01) {
            $pid = $msg.DATA[2]

            # 计算当前阶段的模拟值（每个请求帧推进一点时间）
            $elapsed = ([DateTime]::Now - $t0).TotalSeconds
            $phase = Get-PhaseParams $elapsed

            # 阶段切换时打印提示
            if ($phase.name -ne $lastPhase) {
                Write-Host ("---- 阶段切换: {0} (车速 {1} km/h, 水温 {2} 度) ----" -f $phase.name, $phase.speed, $phase.temp) -ForegroundColor Magenta
                $lastPhase = $phase.name
            }

            $resp = New-Object PCANMsg
            $resp.ID     = 0x7E8
            $resp.MSGTYPE = 0     # 标准帧
            $resp.LEN    = 8
            $resp.DATA   = New-Object byte[] 8
            $resp.DATA[0] = 0x41  # 模式 01 回显
            $resp.DATA[1] = $pid

            switch ($pid) {
                0x0C {  # 发动机转速: (A*256+B)/4 = RPM
                    $v = [int]($phase.rpm * 4)
                    $resp.DATA[2] = [byte](($v -shr 8) -band 0xFF)
                    $resp.DATA[3] = [byte]($v -band 0xFF)
                }
                0x0D {  # 车速: A = km/h
                    $resp.DATA[2] = [byte][int]$phase.speed
                }
                0x05 {  # 冷却液温度: A-40 = temp
                    $resp.DATA[2] = [byte]([int]$phase.temp + 40)
                }
                0x42 {  # 电池电压: A/4 = 12.5V -> A=50
                    $resp.DATA[2] = [byte]([int]($phase.volt * 4))
                }
                0x11 {  # 节气门开度: A*100/255 = %
                    $resp.DATA[2] = [byte]([int]($phase.throt * 255.0 / 100.0))
                }
                0x04 {  # 发动机负荷: A*100/255 = %
                    $resp.DATA[2] = [byte]([int]($phase.load * 255.0 / 100.0))
                }
                default {
                    $resp.DATA[2] = 0
                }
            }

            $wsts = [PCANApi]::CAN_Write($ch, [ref]$resp)
            if ($wsts -eq $PCAN_ERROR_OK) {
                $frameCount++
                if (($frameCount % 12) -eq 1) {
                    Write-Host ("[{0}] 车速 {1,3} km/h | 转速 {2,4} rpm | 水温 {3,3} 度 | 电压 {4,5} V" -f $phase.name, $phase.speed, $phase.rpm, $phase.temp, $phase.volt) -ForegroundColor Cyan
                }
            }
        }
    }
    Start-Sleep -Milliseconds 2
}

[PCANApi]::CAN_Uninitialize($ch) | Out-Null
