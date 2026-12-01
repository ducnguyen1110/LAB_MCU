param([string]$ToolchainBin)

$ErrorActionPreference = 'Stop'
if (-not $ToolchainBin) {
    $gcc = Get-Command arm-none-eabi-gcc.exe -ErrorAction SilentlyContinue
    if ($gcc) {
        $ToolchainBin = Split-Path $gcc.Source
    } else {
        $gcc = Get-ChildItem C:/ST -Filter arm-none-eabi-gcc.exe -File -Recurse | Select-Object -First 1
        if (-not $gcc) { throw 'Set -ToolchainBin to your GNU ARM toolchain bin directory.' }
        $ToolchainBin = $gcc.DirectoryName
    }
}
$ToolchainBin = (Resolve-Path $ToolchainBin).Path
function Invoke-ArmTool($name, $arguments) {
    & (Join-Path $ToolchainBin "arm-none-eabi-$name.exe") @arguments
    if ($LASTEXITCODE -ne 0) { throw "arm-none-eabi-$name failed ($LASTEXITCODE)" }
}

Push-Location $PSScriptRoot
try {
    $flags = @('-mcpu=cortex-m3', '-mthumb', '-DSTM32F103x6', '-DUSE_HAL_DRIVER',
        '-Os', '-g', '-ffunction-sections', '-fdata-sections', '-Wall',
        '-ICore/Inc', '-IDrivers/STM32F1xx_HAL_Driver/Inc',
        '-IDrivers/CMSIS/Device/ST/STM32F1xx/Include', '-IDrivers/CMSIS/Include')
    $null = New-Item -ItemType Directory -Force -Path 'Debug', 'Debug/obj'
    $sources = Get-ChildItem Core/Src/*.c, Core/Startup/*.s, Drivers/STM32F1xx_HAL_Driver/Src/*.c -File
    $objects = foreach ($source in $sources) {
        if ($source.Name -eq 'main.c') { continue }
        $object = "Debug/obj/$($source.BaseName).o"
        Invoke-ArmTool gcc ($flags + @('-c', $source.FullName, '-o', $object))
        $object
    }
    $names = @('LAB5', 'LAB5_Loopback', 'LAB5_Sensor')
    for ($mode = 0; $mode -lt $names.Count; $mode++) {
        $name = $names[$mode]
        $elf = "Debug/$name.elf"
        $hex = "Debug/$name.hex"
        Invoke-ArmTool gcc ($flags + @("-DLAB5_MODE=$mode", '-c', 'Core/Src/main.c', '-o', 'Debug/obj/main.o'))
        Invoke-ArmTool gcc (@('-mcpu=cortex-m3', '-mthumb', '-TSTM32F103C6UX_FLASH.ld',
            '--specs=nosys.specs', '--specs=nano.specs', '-Wl,--gc-sections',
            '-o', $elf, 'Debug/obj/main.o') + $objects)
        Invoke-ArmTool objcopy @('-O', 'ihex', $elf, $hex)
        Invoke-ArmTool size @($elf)
    }
} finally {
    Pop-Location
}
