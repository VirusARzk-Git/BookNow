# BookNow Setup Script
# Run this after cloning the repository

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  BookNow - Project Setup" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

# Navigate to backend folder
$backendPath = Join-Path $PSScriptRoot "backend"
Set-Location $backendPath

# Check if SQLite files already exist
if ((Test-Path "sqlite3.c") -and (Test-Path "sqlite3.h")) {
    Write-Host "`n[OK] SQLite files already exist" -ForegroundColor Green
} else {
    Write-Host "`n[1/4] Downloading SQLite amalgamation..." -ForegroundColor Yellow
    $sqliteUrl = "https://www.sqlite.org/2024/sqlite-amalgamation-3450100.zip"
    Invoke-WebRequest -Uri $sqliteUrl -OutFile "sqlite.zip" -UseBasicParsing
    
    Write-Host "[2/4] Extracting files..." -ForegroundColor Yellow
    Expand-Archive -Path sqlite.zip -DestinationPath . -Force
    
    Write-Host "[3/4] Copying SQLite files..." -ForegroundColor Yellow
    Copy-Item "sqlite-amalgamation-3450100\sqlite3.c" .
    Copy-Item "sqlite-amalgamation-3450100\sqlite3.h" .
    
    Write-Host "[4/4] Cleaning up..." -ForegroundColor Yellow
    Remove-Item sqlite.zip
    Remove-Item sqlite-amalgamation-3450100 -Recurse
    
    Write-Host "[OK] SQLite downloaded successfully" -ForegroundColor Green
}

# Build the project
Write-Host "`n[BUILD] Compiling SQLite..." -ForegroundColor Yellow
gcc -c sqlite3.c -o sqlite3.o

Write-Host "[BUILD] Compiling server..." -ForegroundColor Yellow
g++ -std=c++17 -O2 -o server.exe main.cpp sqlite3.o -lws2_32 -lpthread

if (Test-Path "server.exe") {
    Write-Host "[OK] Build successful!" -ForegroundColor Green
} else {
    Write-Host "[ERROR] Build failed!" -ForegroundColor Red
    exit 1
}

Write-Host "`n========================================" -ForegroundColor Cyan
Write-Host "  Setup Complete!" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "`nTo run the server:"
Write-Host "  cd backend" -ForegroundColor White
Write-Host "  .\server.exe" -ForegroundColor White
Write-Host "`nThen open frontend/index.html in a browser"
Write-Host "`nTo reset database:"
Write-Host "  Remove-Item backend\booknow.db*" -ForegroundColor White
