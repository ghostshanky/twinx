$ErrorActionPreference = "Stop"

$toolsDir = Join-Path $PSScriptRoot "tools"
if (-not (Test-Path $toolsDir)) { New-Item -Path $toolsDir -ItemType Directory | Out-Null }

# --- CMake Setup ---
$cmakeVersion = "3.29.0"
$cmakeZipName = "cmake-$cmakeVersion-windows-x86_64.zip"
$cmakeUrl = "https://github.com/Kitware/CMake/releases/download/v$cmakeVersion/$cmakeZipName"
$cmakeDest = Join-Path $toolsDir "cmake"

if (-not (Test-Path "$cmakeDest\bin\cmake.exe")) {
    Write-Host "Downloading CMake $cmakeVersion..."
    $zipPath = Join-Path $toolsDir "cmake.zip"
    Invoke-WebRequest -Uri $cmakeUrl -OutFile $zipPath
    
    Write-Host "Extracting CMake..."
    Expand-Archive -Path $zipPath -DestinationPath $toolsDir -Force
    
    # Rename folder to simplified 'cmake'
    $extractedFolder = Join-Path $toolsDir "cmake-$cmakeVersion-windows-x86_64"
    if (Test-Path $cmakeDest) { Remove-Item -Recurse -Force $cmakeDest }
    Rename-Item -Path $extractedFolder -NewName "cmake"
    
    Remove-Item $zipPath
    Write-Host "CMake installed to $cmakeDest"
} else {
    Write-Host "CMake already present."
}

# --- Gradle Setup ---
$gradleVersion = "8.7"
$gradleZipName = "gradle-$gradleVersion-bin.zip"
$gradleUrl = "https://services.gradle.org/distributions/$gradleZipName"
$gradleDest = Join-Path $toolsDir "gradle"

if (-not (Test-Path "$gradleDest\bin\gradle.bat")) {
    Write-Host "Downloading Gradle $gradleVersion..."
    $zipPath = Join-Path $toolsDir "gradle.zip"
    Invoke-WebRequest -Uri $gradleUrl -OutFile $zipPath
    
    Write-Host "Extracting Gradle..."
    Expand-Archive -Path $zipPath -DestinationPath $toolsDir -Force
    
    # Rename folder (e.g. gradle-8.7 -> gradle)
    $extractedFolder = Join-Path $toolsDir "gradle-$gradleVersion"
    if (Test-Path $gradleDest) { Remove-Item -Recurse -Force $gradleDest }
    Rename-Item -Path $extractedFolder -NewName "gradle"
    
    Remove-Item $zipPath
    Write-Host "Gradle installed to $gradleDest"
} else {
    Write-Host "Gradle already present."
}

# --- OpenSSL Setup ---
$opensslVersion = "3.3.0" 
$opensslZipName = "openssl-3.3.0.zip" 
# FireDaemon verified direct link
$opensslUrl = "https://mirror.firedaemon.com/OpenSSL/openssl-3.3.0.zip"

$opensslDest = Join-Path $toolsDir "openssl"

if (-not (Test-Path "$opensslDest\bin\openssl.exe")) {
    Write-Host "Downloading OpenSSL..."
    $zipPath = Join-Path $toolsDir "openssl.zip"
    try {
        Invoke-WebRequest -Uri $opensslUrl -OutFile $zipPath
        
        Write-Host "Extracting OpenSSL..."
        Expand-Archive -Path $zipPath -DestinationPath $toolsDir -Force
        
        # Check extraction structure. Usually it extracts to a folder like OpenSSL-Win64
        $extractedItems = Get-ChildItem -Path $toolsDir -Directory | Where-Object { $_.Name -like "OpenSSL*" -and $_.Name -ne "openssl" }
        if ($extractedItems) {
             # Move contents or rename
             $source = $extractedItems[0].FullName
             if (Test-Path $opensslDest) { Remove-Item -Recurse -Force $opensslDest }
             Rename-Item -Path $source -NewName "openssl"
        }
        
        Remove-Item $zipPath
        Write-Host "OpenSSL installed to $opensslDest"
    } catch {
        Write-Host "Failed to download/install OpenSSL: $_"
    }
} else {
    Write-Host "OpenSSL already present."
}

Write-Host "Toolchain provisioning complete."
