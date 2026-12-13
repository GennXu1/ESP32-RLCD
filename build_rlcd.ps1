param([string]$Action = "build")
$ErrorActionPreference = "Continue"
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

# Remove MSYS vars (ESP-IDF refuses MSys environment)
Remove-Item Env:MSYSTEM -ErrorAction SilentlyContinue
Remove-Item Env:MSYS2 -ErrorAction SilentlyContinue

# Core environment variables
$env:IDF_PATH = 'D:\Espressif\frameworks\esp-idf-v5.5.6'
$env:IDF_TOOLS_PATH = 'D:\Espressif'
$env:IDF_PYTHON_ENV_PATH = 'D:\Espressif\python_env\idf5.5_py3.11_env'
$env:IDF_PYTHON = 'D:\Espressif\python_env\idf5.5_py3.11_env\Scripts\python.exe'
$env:ESP_ROM_ELF_DIR = 'D:\Espressif\tools\esp-rom-elfs\20260528'

# Toolchain paths
$toolPaths = @(
    'D:\Espressif\tools\xtensa-esp-elf\esp-14.2.0_20260121\xtensa-esp-elf\bin',
    'D:\Espressif\tools\cmake\3.30.2\bin',
    'D:\Espressif\tools\ninja\1.12.1',
    'D:\Espressif\tools\idf-git\2.44.0\cmd',
    'D:\Espressif\tools\idf-exe\1.0.3',
    'D:\Espressif\tools\idf-python\3.11.2',
    'D:\Espressif\tools\ccache\4.8\ccache-4.8-windows-x86_64',
    'D:\Espressif\python_env\idf5.5_py3.11_env\Scripts',
    'D:\Espressif'
)
$env:PATH = ($toolPaths -join ';') + ';' + $env:PATH

Set-Location "D:\MyAIworkSpace\orca\workspace\ESP32-RLCD"

Write-Host "=== Running: idf.py $Action ===" -ForegroundColor Cyan
$idfArgs = @($env:IDF_PATH + '\tools\idf.py') + ($Action -split ' ')
& $env:IDF_PYTHON @idfArgs
$exitCode = $LASTEXITCODE
Write-Host "=== Exit code: $exitCode ==="
