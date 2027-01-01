param([string]$MsysRoot = "C:\msys64", [switch]$SkipVisualStudio)
$ErrorActionPreference = "Stop"
if ($env:OS -ne "Windows_NT" -or [Runtime.InteropServices.RuntimeInformation]::OSArchitecture -ne [Runtime.InteropServices.Architecture]::X64) {
    throw "Windows x64 required."
}
$root = (Resolve-Path (Join-Path $PSScriptRoot "../..")).Path
$build = Join-Path $root "build/development"
New-Item -ItemType Directory -Force -Path $build | Out-Null
Start-Transcript -Path (Join-Path $build "setup-windows.log") -Force
try {
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    if (!(Test-Path "$MsysRoot\usr\bin\bash.exe")) {
        # Use the official stable release directly, also on systems without winget.
        # Stable release explicitly listed on the official MSYS2 download page.
        $name = "msys2-x86_64-20261120.exe"
        $base = "https://github.com/msys2/msys2-installer/releases/download/2026-11-20"
        $asset = @{name=$name; browser_download_url="$base/$name"}
        $checksum = @{name="$name.sha256"; browser_download_url="$base/$name.sha256"}
        $temp = Join-Path ([IO.Path]::GetTempPath()) ([Guid]::NewGuid().ToString())
        New-Item -ItemType Directory -Path $temp | Out-Null
        try {
            $installer = Join-Path $temp $asset.name
            $hashfile = Join-Path $temp $checksum.name
            Write-Host "Downloading official MSYS2 installer..."
            Invoke-WebRequest -UseBasicParsing -Uri $asset.browser_download_url -OutFile $installer
            Invoke-WebRequest -UseBasicParsing -Uri $checksum.browser_download_url -OutFile $hashfile
            $expected = [regex]::Match((Get-Content $hashfile -Raw), '(?i)\b[a-f0-9]{64}\b').Value
            if (!$expected -or (Get-FileHash -Algorithm SHA256 $installer).Hash -ne $expected) { throw "MSYS2 installer checksum mismatch." }
            $target = $MsysRoot.Replace('\','/')
            $process = Start-Process -FilePath $installer -ArgumentList @('in','--confirm-command','--accept-messages','--root',('"' + $target + '"')) -Wait -PassThru
            if ($process.ExitCode -ne 0) { throw "MSYS2 installation failed: $($process.ExitCode)" }
        } finally {
            Remove-Item -LiteralPath $temp -Recurse -Force
        }
    }
    $bash = "$MsysRoot\usr\bin\bash.exe"
    if (!(Test-Path $bash)) { throw "MSYS2 not found at $MsysRoot" }
    $env:MSYSTEM = "UCRT64"
    $env:CHERE_INVOKING = "1"
    & $bash -lc 'pacman -Syu --noconfirm'
    if ($LASTEXITCODE -ne 0) { throw "MSYS2 update interrupted; rerun this script." }
    & $bash -lc 'pacman -Syu --noconfirm'
    if ($LASTEXITCODE -ne 0) { throw "MSYS2 update failed; rerun this script." }
    $packages = Get-Content -LiteralPath (Join-Path $PSScriptRoot "windows-packages.txt")
    & $bash -lc 'pacman -S --needed --noconfirm "$@"' -- @packages
    if ($LASTEXITCODE -ne 0) { throw "Dependency installation failed." }
    $wgpuDir = Join-Path $build "wgpu"
    $wgpuLibrary = Join-Path $wgpuDir "libwgpu_native.a"
    if (!(Test-Path -LiteralPath $wgpuLibrary -PathType Leaf)) {
        $temporary = Join-Path ([IO.Path]::GetTempPath()) ([Guid]::NewGuid().ToString())
        New-Item -ItemType Directory -Path $temporary | Out-Null
        try {
            $zip = Join-Path $temporary "wgpu.zip"
            $release = "https://github.com/gfx-rs/wgpu-native/releases/download/v22.1.0.5/wgpu-windows-x86_64-gnu-release.zip"
            Invoke-WebRequest -UseBasicParsing -Uri $release -OutFile $zip
            $expected = "7225484625688b3c608644123191e21622aca2606b77c500076108de2364b387"
            if ((Get-FileHash -Algorithm SHA256 $zip).Hash -ne $expected) {
                throw "wgpu-native archive checksum mismatch."
            }
            Expand-Archive -LiteralPath $zip -DestinationPath $temporary
            New-Item -ItemType Directory -Force -Path $wgpuDir | Out-Null
            Move-Item -LiteralPath (Join-Path $temporary "lib/libwgpu_native.a") -Destination $wgpuLibrary
        } finally {
            Remove-Item -LiteralPath $temporary -Recurse -Force
        }
    }

    if (!$SkipVisualStudio) {
        $v142 = "Microsoft.VisualStudio.Component.VC.14.29.16.11.x86.x64"
        $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio/Installer/vswhere.exe"
        $msbuild = if (Test-Path -LiteralPath $vswhere) {
            & $vswhere -latest -products '*' -requires $v142 -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
        }
        if (!$msbuild) {
            $temporary = Join-Path ([IO.Path]::GetTempPath()) ([Guid]::NewGuid().ToString())
            New-Item -ItemType Directory -Path $temporary | Out-Null
            try {
                $installer = Join-Path $temporary "vs_BuildTools.exe"
                Invoke-WebRequest -UseBasicParsing -Uri "https://aka.ms/vs/17/release/vs_BuildTools.exe" -OutFile $installer
                $signature = Get-AuthenticodeSignature -FilePath $installer
                if ($signature.Status -ne "Valid" -or $signature.SignerCertificate.Subject -notmatch '(^|, )CN=Microsoft Corporation(,|$)') {
                    throw "Visual Studio Build Tools signature verification failed."
                }
                $options = @("--wait", "--passive", "--norestart", "--add", "Microsoft.VisualStudio.Workload.VCTools",
                    "--includeRecommended", "--add", $v142)
                $process = Start-Process -FilePath $installer -ArgumentList $options -Wait -PassThru
                if ($process.ExitCode -eq 3010) {
                    Write-Host "Restart Windows before building."
                } elseif ($process.ExitCode -ne 0) {
                    throw "Visual Studio Build Tools installation failed: $($process.ExitCode)"
                }
            } finally {
                Remove-Item -LiteralPath $temporary -Recurse -Force
            }
        }
    }
    Write-Host "Dependencies installed. Run build-and-test.ps1 next."
} finally { Stop-Transcript }
