# gen_dashboard 命令行一键构建脚�?# 用法：powershell -ExecutionPolicy Bypass -File build_cli.ps1
# 说明：绕开 C:\Keil_v5 评估版链接器�?2KB 代码限制），使用 E:\ARM MDK Plus 完整授权工具�?# 产物：MDK-ARM\gen_dashboard\gen_dashboard.hex / .axf

$root = Split-Path $PSScriptRoot -Parent
$mdk  = Join-Path $root "MDK-ARM"
$build = Join-Path $env:TEMP "gd_build"
$armcc   = "E:\ARM\ARM\ARMCC\Bin\armcc.exe"
$armasm  = "E:\ARM\ARM\ARMCC\Bin\armasm.exe"
$armlink = "E:\ARM\ARM\ARMCC\Bin\armlink.exe"
$fromelf = "E:\ARM\ARM\ARMCC\Bin\fromelf.exe"
$axf = Join-Path $mdk "gen_dashboard\gen_dashboard.axf"
$hex = Join-Path $mdk "gen_dashboard\gen_dashboard.hex"

if (-not (Test-Path $armcc)) { Write-Host "找不�?$armcc"; exit 1 }

Remove-Item $build -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Path $build | Out-Null

# 1) 收集全部 C 文件
[xml]$x = [System.IO.File]::ReadAllText((Join-Path $mdk "gen_dashboard.uvprojx"))
$cfiles = @()
foreach ($fp in $x.Project.Targets.Target.Groups.Group.Files.File.FilePath) {
  $full = Join-Path $mdk $fp
  if ($fp -match '\.c$' -and (Test-Path $full)) { $cfiles += $full }
}
Write-Host "C files: $($cfiles.Count)"

# 2) 编译
$incs = @(
  "-I`"$($root -replace '\\','/')/Core/Inc`"",
  "-I`"$($root -replace '\\','/')/Drivers/STM32F4xx_HAL_Driver/Inc`"",
  "-I`"$($root -replace '\\','/')/Drivers/STM32F4xx_HAL_Driver/Inc/Legacy`"",
  "-I`"$($root -replace '\\','/')/Drivers/CMSIS/Include`"",
  "-I`"$($root -replace '\\','/')/Drivers/CMSIS/Device/ST/STM32F4xx/Include`"",
  "-I`"$($root -replace '\\','/')/lvgl`"",
  "-I`"$($root -replace '\\','/')/lvgl/src`"",
  "-I`"$($root -replace '\\','/')/lv_port`"",
  "-I`"$($root -replace '\\','/')/can_test`"",
  "-I`"$($root -replace '\\','/')/Middlewares/Third_Party/FreeRTOS/Source/include`"",
  "-I`"$($root -replace '\\','/')/Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2`"",
  "-I`"$($root -replace '\\','/')/Middlewares/Third_Party/FreeRTOS/Source/portable/RVDS/ARM_CM4F`"",
  "-I`"$($root -replace '\\','/')`""
)
$common = @("-c", "--cpu", "Cortex-M4", "--fpu", "FPv4-SP", "--c99", "-DUSE_HAL_DRIVER", "-DSTM32F407xx", "-O2", "--apcs=interwork") + $incs
$errs = @()
foreach ($cf in $cfiles) {
  $obj = Join-Path $build (($cf -replace '\\','_' -replace ':', '' -replace '\.c$', '.o'))
  $out = & $armcc @common @("-o`"$obj`"", "`"$($cf -replace '\\','/')`"") 2>&1
  if ($LASTEXITCODE -ne 0) {
    $errs += "=== $($cf.Substring($mdk.Length)) ==="
    $errs += ($out | Select-Object -First 5)
  }
}
if ($errs.Count -gt 0) { $errs | Write-Host; Write-Host "编译失败"; exit 1 }
Write-Host "编译完成: $($cfiles.Count) 文件 0 错误"

# 3) 汇编 startup
$startupAsm = (Join-Path $mdk 'startup_stm32f407xx.s') -replace '\\','/'
$sout = & $armasm "--cpu" "Cortex-M4" "--fpu" "FPv4-SP" "--apcs=interwork" "-o`"$build\startup.o`"" "`"$startupAsm`"" 2>&1
if ($LASTEXITCODE -ne 0) { $sout | Select-Object -First 8 | Write-Host; Write-Host "startup 汇编失败"; exit 1 }

# 4) 链接
$objs = Get-ChildItem $build -Filter *.o | ForEach-Object { "`"$($_.FullName -replace '\\','/')`"" }
$lout = & $armlink "--cpu" "Cortex-M4" "--ro-base" "0x08000000" "--rw-base" "0x20000000" "--entry" "Reset_Handler" "--first" "startup.o(RESET)" "-o" "$($axf -replace '\\','/')" @($objs) 2>&1
if ($LASTEXITCODE -ne 0) { $lout | Select-Object -First 12 | Write-Host; Write-Host "链接失败"; exit 1 }

# 5) hex
& $fromelf "--i32" "--output=$($hex -replace '\\','/')" "$($axf -replace '\\','/')" 2>&1 | Out-Null
if ($LASTEXITCODE -ne 0) { Write-Host "hex 生成失败"; exit 1 }
Write-Host "构建成功:"
Get-Item $axf, $hex | Select-Object FullName, Length, LastWriteTime | Format-Table -AutoSize
& $fromelf "--text" "-z" "$($axf -replace '\\','/')" 2>&1 | Select-String -Pattern '^ *[0-9]+' | Select-Object -Last 1 | ForEach-Object { Write-Host $_.Line }
