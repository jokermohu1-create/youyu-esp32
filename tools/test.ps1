$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
  $out=Join-Path $env:TEMP ('tank-test-'+[guid]::NewGuid().ToString('N')+'.exe')
  & g++.exe -std=c++11 -Wall -Wextra -Werror -O2 tests/test.cpp -o $out
  if($LASTEXITCODE -ne 0){throw 'C++ test compilation failed'}
  & $out
  if($LASTEXITCODE -ne 0){throw 'C++ tests failed'}
  & node tests/preview.mjs
  if($LASTEXITCODE -ne 0){throw 'Wasm preview tests failed'}
} finally {
  if($out -and (Test-Path -LiteralPath $out -PathType Leaf)){Remove-Item -LiteralPath $out}
  Pop-Location
}
