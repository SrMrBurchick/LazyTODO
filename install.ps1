param(
    [string]$Prefix = (Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'Programs\LazyTODO'),
    [string]$Generator = '',
    [string]$Architecture = '',
    [string[]]$CMakeArgs = @()
)
$ErrorActionPreference = 'Stop'
$Prefix = [IO.Path]::GetFullPath($Prefix)
$root = $PSScriptRoot
$build = Join-Path $root 'build\install-windows'
function Invoke-CMake {
    & cmake @args
    if ($LASTEXITCODE -ne 0) { throw "CMake failed with exit code $LASTEXITCODE" }
}
$configure = @('-S', $root, '-B', $build, '-DCMAKE_BUILD_TYPE=Release')
if ($Generator) { $configure += @('-G', $Generator) }
if ($Architecture) { $configure += @('-A', $Architecture) }
$configure += $CMakeArgs
Invoke-CMake @configure
Invoke-CMake --build $build --config Release --target LazyTODO --parallel 2
Invoke-CMake --install $build --config Release --prefix $Prefix --component Runtime
$bin = [IO.Path]::GetFullPath((Join-Path $Prefix 'bin')).TrimEnd('\')
function Contains-Bin([string]$pathValue) {
    foreach ($entry in ($pathValue -split ';')) {
        if ([string]::Equals([Environment]::ExpandEnvironmentVariables($entry.Trim()).TrimEnd('\'), $bin, [StringComparison]::OrdinalIgnoreCase)) { return $true }
    }
    return $false
}
$userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
if (-not (Contains-Bin $userPath)) {
    $updated = if ([string]::IsNullOrEmpty($userPath)) { $bin } else { "$userPath;$bin" }
    [Environment]::SetEnvironmentVariable('Path', $updated, 'User')
}
if (-not (Contains-Bin $env:Path)) { $env:Path = "$env:Path;$bin" }
Write-Host "Installed: $(Join-Path $bin 'lazytodo.exe')"
$data = Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'LazyTODO'
Write-Host "Configuration: $(Join-Path $data 'config.json')"
Write-Host "Databases: $(Join-Path $data 'data\databases')"
Write-Host 'Launch: lazytodo'
