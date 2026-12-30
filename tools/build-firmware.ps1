param(
  [ValidateSet('bare','screen','button','ili9341')][string]$ProfileName='bare',
  [string]$Cli=$env:ARDUINO_CLI,
  [switch]$Phone,
  [switch]$Gestures,
  [switch]$Setup
)
$ErrorActionPreference='Stop'
if (-not $Cli) {
  $found=Get-Command arduino-cli.exe -ErrorAction SilentlyContinue
  if ($found) { $Cli=$found.Source }
  else { throw 'Add arduino-cli.exe to PATH or pass its full path with -Cli.' }
}
if (-not (Test-Path -LiteralPath $Cli)) { throw 'Pass -Cli with the full arduino-cli.exe path.' }
$cacheDir=Join-Path $env:LOCALAPPDATA 'CyberTankToolchain'
$root=Split-Path -Parent $PSScriptRoot
$variables=@{
  ARDUINO_DIRECTORIES_DATA=(Join-Path $cacheDir 'data')
  ARDUINO_DIRECTORIES_DOWNLOADS=(Join-Path $cacheDir 'staging')
  ARDUINO_DIRECTORIES_USER=(Join-Path $cacheDir 'sketchbook')
  ARDUINO_BUILD_CACHE_PATH=(Join-Path $cacheDir 'build-cache')
  ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS='https://espressif.github.io/arduino-esp32/package_esp32_index.json'
}
function Invoke-TankCompiler {
  & $Cli @args
  if ($LASTEXITCODE -ne 0) { throw "arduino-cli failed with $LASTEXITCODE" }
}
$previous=@{}
try {
  foreach ($item in $variables.GetEnumerator()) {
    $previous[$item.Key]=[Environment]::GetEnvironmentVariable($item.Key,'Process')
    [Environment]::SetEnvironmentVariable($item.Key,$item.Value,'Process')
  }
  if ($Setup) {
    Invoke-TankCompiler core update-index
    Invoke-TankCompiler core install esp32:esp32@2.0.17
    Invoke-TankCompiler lib install --no-deps 'Adafruit BusIO@1.17.2' 'Adafruit GFX Library@1.12.1' 'Adafruit ST7735 and ST7789 Library@1.11.0' 'Adafruit ILI9341@1.7.1'
  }
  $number=@{bare=0;screen=1;button=2;ili9341=3}[$ProfileName]
  $fqbn='esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,FlashMode=qio,PartitionScheme=app3M_fat9M_16MB'
  $build=Join-Path $cacheDir "build-youyu-public-$ProfileName"
  $flags="-DTANK_PROFILE=$number"
  if ($Phone) {
    if ($ProfileName -ne 'ili9341') { throw 'Use -ProfileName ili9341 with -Phone' }
    $build+='-phone'
    $flags+=' -DTANK_PHONE=1'
  }
  if ($Gestures) {
    $build+='-gestures'
    $flags+=' -DTANK_GESTURES=1'
  }
  Invoke-TankCompiler compile --jobs 4 --fqbn $fqbn --build-path $build --build-property "compiler.cpp.extra_flags=$flags" (Join-Path $root 'firmware\CyberTank')
  Write-Output "Compiled only ($flags) in $build"
} finally {
  foreach ($item in $previous.GetEnumerator()) {
    [Environment]::SetEnvironmentVariable($item.Key,$item.Value,'Process')
  }
}
