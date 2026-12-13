param(
    [string]$ELangHome = '',
    [switch]$SkipManaged,
    [switch]$SkipTools,
    [switch]$Install
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

if (-not $ELangHome) {
    if ($env:E_LANG_HOME) { $ELangHome = $env:E_LANG_HOME } else { $ELangHome = 'D:\Language-E' }
}

$sdkInc = Join-Path $ELangHome 'sdk\cpp\elib'
if (-not (Test-Path (Join-Path $sdkInc 'lib2.h'))) {
    throw "E-language SDK not found: $sdkInc (use -ELangHome)"
}

$vswhere = 'C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) { throw 'vswhere.exe not found' }
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Visual Studio C++ build tools not found' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars32.bat'

# --- 1. patched SDK header -------------------------------------------------
# lib2.h is GBK; modern MSVC rejects default args in function-pointer typedefs.
$sdkOut = Join-Path $root 'build\sdk'
New-Item -ItemType Directory -Force $sdkOut | Out-Null

$enc = [Text.Encoding]::GetEncoding(936)
$utf8 = New-Object Text.UTF8Encoding($false)
$t = [IO.File]::ReadAllText((Join-Path $sdkInc 'lib2.h'), $enc)
$pairs = @(
    @('HWND hDesignWnd = 0, BOOL blInDesignMode = FALSE', 'HWND hDesignWnd, BOOL blInDesignMode'),
    @('BOOL* pblModified = NULL, LPVOID pResultExtraData = NULL', 'BOOL* pblModified, LPVOID pResultExtraData'),
    @('PUNIT_PROPERTY_VALUE pPropertyVaule, LPTSTR* ppszTipText = NULL', 'PUNIT_PROPERTY_VALUE pPropertyVaule, LPTSTR* ppszTipText'),
    @('DWORD dwParam1 = 0, DWORD dwParam2 = 0', 'DWORD dwParam1, DWORD dwParam2')
)
foreach ($p in $pairs) { $t = $t.Replace($p[0], $p[1]) }
[IO.File]::WriteAllText((Join-Path $sdkOut 'lib2.h'), $t, $utf8)

# --- 2. native support library ---------------------------------------------
$outFne = Join-Path $root 'build\fne'
$outNative = Join-Path $root 'build\native'
New-Item -ItemType Directory -Force $outFne, $outNative | Out-Null

$srcs = (Get-ChildItem (Join-Path $root 'native\src') -Filter *.cpp |
         ForEach-Object { '"' + $_.FullName + '"' }) -join ' '

$fne = Join-Path $outFne 'ELanguageWPF.fne'
$res = Join-Path $outNative 'ELanguageWPF.res'

$rcCmd = '"{0}" >nul 2>&1 && cd /d "{1}" && rc /nologo /fo "{2}" "native\ELanguageWPF.rc"'
$rcCmd = $rcCmd -f $vcvars, $root, $res
cmd /c $rcCmd
if ($LASTEXITCODE -ne 0) { throw "resource build failed: $LASTEXITCODE" }

$cmd = '"{0}" >nul 2>&1 && cd /d "{1}" && cl /nologo /LD /MT /O2 /EHsc /W3 /wd4828 /wd4838 ' +
       '/source-charset:utf-8 /execution-charset:.936 /D_CRT_SECURE_NO_WARNINGS ' +
       '/I"{2}" /I"{3}" {4} /Fo"{5}\\" /Fe:"{6}" /link "{7}" /DEF:native\ELanguageWPF.def ' +
       'user32.lib gdi32.lib ole32.lib oleaut32.lib comdlg32.lib shell32.lib mscoree.lib'
$cmd = $cmd -f $vcvars, $root, $sdkOut, $sdkInc, $srcs, $outNative, $fne, $res

cmd /c $cmd
if ($LASTEXITCODE -ne 0) { throw "native build failed: $LASTEXITCODE" }
Write-Host "native  -> $fne"

# --- 3. managed bridge -----------------------------------------------------
$managedSrc = Join-Path $root 'managed\src'
$managedFiles = @(Get-ChildItem $managedSrc -Filter *.cs -ErrorAction SilentlyContinue)
if (-not $SkipManaged -and $managedFiles.Count -gt 0) {
    $csc = Join-Path $vs 'MSBuild\Current\Bin\Roslyn\csc.exe'
    $refs = 'C:\Program Files (x86)\Reference Assemblies\Microsoft\Framework\.NETFramework\v4.8'
    $outManaged = Join-Path $root 'build\managed'
    New-Item -ItemType Directory -Force $outManaged | Out-Null

    $dll = Join-Path $outManaged 'ELanguageWPF.Core.dll'
    $files = ($managedFiles | ForEach-Object { '"' + $_.FullName + '"' }) -join ' '
    $cmd = '"' + $csc + '" /nologo /target:library /platform:x86 /optimize+ /out:"' + $dll + '" ' +
           '/noconfig /nostdlib+ /langversion:7.3 ' +
           '/r:"' + $refs + '\mscorlib.dll" /r:"' + $refs + '\System.dll" /r:"' + $refs + '\System.Core.dll" ' +
           '/r:"' + $refs + '\WindowsBase.dll" /r:"' + $refs + '\PresentationCore.dll" ' +
           '/r:"' + $refs + '\PresentationFramework.dll" /r:"' + $refs + '\System.Xaml.dll" ' +
          '/r:"' + $refs + '\System.Drawing.dll" /r:"' + $refs + '\System.Windows.Forms.dll" ' +
          '/r:"' + $refs + '\WindowsFormsIntegration.dll" /r:"' + $refs + '\System.IO.Compression.dll" ' +
          '/r:"' + (Join-Path $root 'managed\lib\Microsoft.Web.WebView2.Core.dll') + '" ' +
          '/r:"' + (Join-Path $root 'managed\lib\Microsoft.Web.WebView2.Wpf.dll') + '" ' + $files
    cmd /c $cmd
    if ($LASTEXITCODE -ne 0) { throw "managed build failed: $LASTEXITCODE" }

    Copy-Item $dll $outFne -Force
    Copy-Item (Join-Path $root 'managed\lib\*.dll') $outFne -Force
    Write-Host "managed -> $dll"
}

# --- 3b. bundled Ruffle runtime (Flash browser) ----------------------------
$ruffleSrc = Join-Path $root 'third_party\ruffle'
if (Test-Path (Join-Path $ruffleSrc 'ruffle.js')) {
    $ruffleOut = Join-Path $outFne 'ruffle'
    if (Test-Path $ruffleOut) { Remove-Item $ruffleOut -Recurse -Force }
    Copy-Item $ruffleSrc $ruffleOut -Recurse -Force
    Write-Host "ruffle  -> $ruffleOut"
}

# --- 4. dev tools ----------------------------------------------------------
if (-not $SkipTools) {
    $outTools = Join-Path $root 'build\tools'
    $outObj = Join-Path $outTools 'obj'
    New-Item -ItemType Directory -Force $outTools, $outObj | Out-Null

    foreach ($cpp in Get-ChildItem (Join-Path $root 'tools') -Filter *.cpp) {
        $exe = Join-Path $outTools ($cpp.BaseName + '.exe')
        $cmd = '"{0}" >nul 2>&1 && cd /d "{1}" && cl /nologo /MT /O2 /EHsc /wd4828 ' +
               '/source-charset:utf-8 /execution-charset:.936 /I"{2}" /I"{3}" "{4}" ' +
               '/Fo"{6}\\" /Fe:"{5}" /link user32.lib gdi32.lib'
        $cmd = $cmd -f $vcvars, $root, $sdkOut, $sdkInc, $cpp.FullName, $exe, $outObj
        cmd /c $cmd | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "tool build failed: $($cpp.Name)" }
        Write-Host "tool    -> $exe"
    }
}

# --- 5. release package ----------------------------------------------------
$dist = Join-Path $root 'build\dist'
$pkg = Join-Path $dist 'ELanguageWPF-1.0.0'
if (Test-Path $pkg) { Remove-Item $pkg -Recurse -Force }
New-Item -ItemType Directory -Force $pkg | Out-Null
Copy-Item (Join-Path $outFne 'ELanguageWPF.fne') $pkg -Force
if (Test-Path (Join-Path $outFne 'ELanguageWPF.Core.dll')) {
    Copy-Item (Join-Path $outFne 'ELanguageWPF.Core.dll') $pkg -Force
}
Copy-Item (Join-Path $outFne 'Microsoft.Web.WebView2.Core.dll') $pkg -Force -ErrorAction SilentlyContinue
Copy-Item (Join-Path $outFne 'Microsoft.Web.WebView2.Wpf.dll') $pkg -Force -ErrorAction SilentlyContinue
Copy-Item (Join-Path $outFne 'WebView2Loader.dll') $pkg -Force -ErrorAction SilentlyContinue
if (Test-Path (Join-Path $outFne 'ruffle')) {
    Copy-Item (Join-Path $outFne 'ruffle') (Join-Path $pkg 'ruffle') -Recurse -Force
}

$zip = Join-Path $dist 'ELanguageWPF-1.0.0.zip'
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path (Join-Path $pkg '*') -DestinationPath $zip
Write-Host "dist    -> $zip"

if ($Install) {
    $lib = Join-Path $ELangHome 'lib'
    if (-not (Test-Path $lib)) { throw "E-language lib dir not found: $lib" }
    Copy-Item (Join-Path $outFne 'ELanguageWPF.fne') $lib -Force
    if (Test-Path (Join-Path $outFne 'ELanguageWPF.Core.dll')) {
        Copy-Item (Join-Path $outFne 'ELanguageWPF.Core.dll') $lib -Force
    }
    Copy-Item (Join-Path $outFne 'Microsoft.Web.WebView2.Core.dll') $lib -Force -ErrorAction SilentlyContinue
    Copy-Item (Join-Path $outFne 'Microsoft.Web.WebView2.Wpf.dll') $lib -Force -ErrorAction SilentlyContinue
    Copy-Item (Join-Path $outFne 'WebView2Loader.dll') $lib -Force -ErrorAction SilentlyContinue
    if (Test-Path (Join-Path $outFne 'ruffle')) {
        $libRuffle = Join-Path $lib 'ruffle'
        if (Test-Path $libRuffle) { Remove-Item $libRuffle -Recurse -Force }
        Copy-Item (Join-Path $outFne 'ruffle') $libRuffle -Recurse -Force
    }
    Write-Host "installed -> $lib"
}

Write-Host 'done.'
