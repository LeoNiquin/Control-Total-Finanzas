$ErrorActionPreference = "Stop"
$ProgressPreference = "Continue"
$base = Join-Path $env:APPDATA "NIQ STAR CHAIN AI"
$runtime = Join-Path $base "runtime"
$models = Join-Path $base "models"
New-Item -ItemType Directory -Force -Path $runtime,$models | Out-Null
$modelName = "Qwen2.5-1.5B-Instruct-Q4_K_M.gguf"
$modelPath = Join-Path $models $modelName
$modelUrl = "https://huggingface.co/bartowski/Qwen2.5-1.5B-Instruct-GGUF/resolve/main/$modelName"
$modelSha256 = "1adf0b11065d8ad2e8123ea110d1ec956dab4ab038eab665614adba04b6c3370"
Write-Host ""
Write-Host "============================================" -ForegroundColor Cyan
Write-Host "       NIQ STAR CHAIN AI - INSTALADOR" -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host "Se descargaran el motor local y un modelo de IA."
Write-Host "El modelo ocupa aproximadamente 986 MB."
Write-Host "No se necesita Ollama ni una clave de API."
Write-Host ""
$server = Get-ChildItem -Path $runtime -Filter "llama-server.exe" -File -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $server) {
    Write-Host "[1/2] Buscando una compilacion oficial de llama.cpp para Windows x64..." -ForegroundColor Yellow
    $headers = @{ "User-Agent" = "NIQ-STAR-CHAIN-AI-Installer" }
    $releases = Invoke-RestMethod -Uri "https://api.github.com/repos/ggml-org/llama.cpp/releases?per_page=30" -Headers $headers
    $asset = $null
    foreach ($release in $releases) {
        $asset = $release.assets | Where-Object { $_.name -match '^llama-b[0-9]+-bin-win-cpu-x64\.zip$' } | Select-Object -First 1
        if ($asset) { break }
    }
    if (-not $asset) { throw "No se encontro el ZIP oficial de llama.cpp para Windows x64. Revisa tu conexion e intenta nuevamente." }
    $zipPath = Join-Path $env:TEMP $asset.name
    Write-Host "Descargando $($asset.name)..." -ForegroundColor Cyan
    Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $zipPath -Headers $headers
    Write-Host "Extrayendo motor local..." -ForegroundColor Cyan
    Expand-Archive -LiteralPath $zipPath -DestinationPath $runtime -Force
    Remove-Item $zipPath -Force -ErrorAction SilentlyContinue
    $server = Get-ChildItem -Path $runtime -Filter "llama-server.exe" -File -Recurse | Select-Object -First 1
    if (-not $server) { throw "El ZIP se extrajo, pero no se encontro llama-server.exe." }
} else { Write-Host "[1/2] Motor local ya instalado." -ForegroundColor Green }
if (-not (Test-Path $modelPath)) {
    Write-Host "[2/2] Descargando el modelo de IA (aprox. 986 MB)..." -ForegroundColor Yellow
    Invoke-WebRequest -Uri $modelUrl -OutFile $modelPath
} else { Write-Host "[2/2] Modelo de IA ya descargado." -ForegroundColor Green }
Write-Host "Verificando integridad del modelo..." -ForegroundColor Cyan
$actualHash = (Get-FileHash -LiteralPath $modelPath -Algorithm SHA256).Hash.ToLowerInvariant()
if ($actualHash -ne $modelSha256) {
    Remove-Item $modelPath -Force
    throw "La verificacion del modelo fallo. Se elimino el archivo incompleto; vuelve a ejecutar este instalador."
}
Write-Host ""
Write-Host "Instalacion lista. Iniciando la IA local..." -ForegroundColor Green
Write-Host "No cierres esta ventana mientras uses NIQ STAR CHAIN AI." -ForegroundColor Yellow
Write-Host "Puedes volver a ejecutar este archivo cuando quieras iniciar el motor." -ForegroundColor Gray
Write-Host ""
Set-Location $server.DirectoryName
& $server.FullName -m $modelPath --host 127.0.0.1 --port 8080 --ctx-size 4096
if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "El motor se cerro con un error. Comprueba la memoria disponible y vuelve a intentarlo." -ForegroundColor Red
    Read-Host "Presiona Enter para cerrar"
}
