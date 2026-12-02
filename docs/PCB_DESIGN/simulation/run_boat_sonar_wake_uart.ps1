param(
  [string]$LtspicePath = "$env:LOCALAPPDATA\Programs\ADI\LTspice\LTspice.exe"
)

$ErrorActionPreference = 'Stop'
$source = Join-Path $PSScriptRoot 'boat_sonar_wake_uart_logic.cir'
if (-not (Test-Path -LiteralPath $LtspicePath)) {
  throw "LTspice executable not found: $LtspicePath"
}
if (-not (Test-Path -LiteralPath $source)) {
  throw "Simulation netlist not found: $source"
}

$runDir = Join-Path ([System.IO.Path]::GetTempPath()) ('flytec-ltspice-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $runDir | Out-Null
$netlist = Join-Path $runDir 'boat_sonar_wake_uart_logic.cir'
Copy-Item -LiteralPath $source -Destination $netlist
$log = [System.IO.Path]::ChangeExtension($netlist, '.log')

try {
  $process = Start-Process -FilePath $LtspicePath -ArgumentList @('-b', $netlist) -WindowStyle Hidden -Wait -PassThru
  if ($process.ExitCode -ne 0) { throw "LTspice exited with code $($process.ExitCode)" }
  if (-not (Test-Path -LiteralPath $log)) { throw "LTspice did not create its log: $log" }
  $logText = Get-Content -LiteralPath $log -Raw

  function Read-Measurement([string]$name) {
    $number = '([-+0-9.eE]+)'
    $escapedName = [regex]::Escape($name)
    $pattern = '(?im)^' + $escapedName + '\s*(?:=\s*' + $number + '|:\s*[^=\r\n]*=\s*' + $number + ')'
    $match = [regex]::Match($logText, $pattern)
    if (-not $match.Success) { throw "Missing LTspice measurement '$name' in $log" }
    $value = if ($match.Groups[1].Success) { $match.Groups[1].Value } else { $match.Groups[2].Value }
    return [double]::Parse($value, [Globalization.CultureInfo]::InvariantCulture)
  }

  $measurements = [ordered]@{
    wake_low_width_s = Read-Measurement 'wake_low_width'
    wake_release_to_uart_s = Read-Measurement 'wake_release_to_uart'
    sonar_high_min_v = Read-Measurement 'sonar_high_min'
    sonar_low_max_v = Read-Measurement 'sonar_low_max'
    uart_start_bit_width_s = Read-Measurement 'uart_start_bit_width'
  }

  if ([math]::Abs($measurements.wake_low_width_s - 0.020) -gt 0.0001) { throw 'Wake pulse outside 20 ms ±0.1 ms' }
  if ([math]::Abs($measurements.wake_release_to_uart_s - 0.500) -gt 0.0001) { throw 'UART start delay outside 500 ms ±0.1 ms' }
  if ($measurements.sonar_high_min_v -lt 3.2) { throw 'Translated high level below 3.2 V' }
  if ($measurements.sonar_low_max_v -gt 0.1) { throw 'Translated low level above 0.1 V' }
  if ($measurements.uart_start_bit_width_s -lt 0.0000085 -or $measurements.uart_start_bit_width_s -gt 0.0000089) { throw 'UART start bit outside 8.5–8.9 us' }

  $measurements.GetEnumerator() | ForEach-Object { '{0}={1:G12}' -f $_.Key, $_.Value }
  'PASS: idealized wake/UART waveform matches candidate timing windows.'
  'LIMIT: behavioral translator model only; this does not verify physical silicon or boat readiness.'
}
finally {
  Remove-Item -LiteralPath $runDir -Recurse -Force -ErrorAction SilentlyContinue
}
