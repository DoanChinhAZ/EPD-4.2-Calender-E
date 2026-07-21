param(
  [Parameter(Mandatory=$true)][string]$SdkPath,
  [switch]$Flash,
  [switch]$Clean
)

$ErrorActionPreference = "Stop"
$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$ResolvedSdk = (Resolve-Path $SdkPath).Path
$env:NRF5_SDK_PATH = $ResolvedSdk

Push-Location $ProjectRoot
try {
  python tools\preflight.py --sdk $env:NRF5_SDK_PATH
  if ($LASTEXITCODE -ne 0) { throw "SDK preflight failed" }

  if ($Clean) {
    pio run -t clean
    if ($LASTEXITCODE -ne 0) { throw "PlatformIO clean failed" }
  }

  pio run
  if ($LASTEXITCODE -ne 0) { throw "PlatformIO build failed" }

  if ($Flash) {
    pio run -t upload
    if ($LASTEXITCODE -ne 0) { throw "ST-Link upload failed" }
  }
}
finally {
  Pop-Location
}
