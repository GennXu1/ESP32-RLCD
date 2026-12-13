$ErrorActionPreference = "Continue"
$port = New-Object System.IO.Ports.SerialPort COM5,115200,None,8,one
$port.ReadTimeout = 500
try {
    $port.Open()
    # Reset ESP32: RTS controls EN, DTR controls GPIO0
    $port.DtrEnable = $false
    $port.RtsEnable = $true   # EN low -> reset
    Start-Sleep -Milliseconds 150
    $port.RtsEnable = $false  # EN high -> run
    Start-Sleep -Milliseconds 50

    Write-Host "=== Serial output (8 seconds) ===" -ForegroundColor Cyan
    $start = Get-Date
    while ((Get-Date) - $start -lt [TimeSpan]::FromSeconds(20)) {
        try {
            $line = $port.ReadLine()
            if ($line.Trim().Length -gt 0) { Write-Host $line }
        } catch {
            Start-Sleep -Milliseconds 50
        }
    }
} finally {
    if ($port.IsOpen) { $port.Close() }
}
