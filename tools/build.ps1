param(
    [string]$ELangHome = '',
    [switch]$SkipManaged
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
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Visual Studio C++ build tools not found' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars32.bat'

# --- 1. patched SDK header -------------------------------------------------
# The shipped lib2.h uses default arguments in function-pointer typedefs, which
# modern MSVC rejects (C2383). Generate a local UTF-8 copy with those removed.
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
New-Item -ItemType Directory -Force $outFne | Out-Null

$srcs = (Get-ChildItem (Join-Path $root 'native\src') -Filter *.cpp |
         ForEach-Object { '"' + $_.FullName + '"' }) -join ' '

$fne = Join-Path $outFne 'ELanguageWPF.fne'
$res = Join-Path $outFne 'ELanguageWPF.res'

$rcCmd = '"{0}" >nul 2>&1 && cd /d "{1}" && rc /nologo /fo "{2}" "native\ELanguageWPF.rc"'
$rcCmd = $rcCmd -f $vcvars, $root, $res
cmd /c $rcCmd
if ($LASTEXITCODE -ne 0) { throw "resource build failed: $LASTEXITCODE" }

$cmd = '"{0}" >nul 2>&1 && cd /d "{1}" && cl /nologo /LD /MT /O2 /EHsc /W3 /wd4828 /wd4838 ' +
       '/source-charset:utf-8 /execution-charset:.936 /D_CRT_SECURE_NO_WARNINGS ' +
       '/I"{2}" /I"{3}" {4} /Fe:"{5}" /link "{6}" /DEF:native\ELanguageWPF.def ' +
       'user32.lib gdi32.lib ole32.lib oleaut32.lib mscoree.lib'
$cmd = $cmd -f $vcvars, $root, $sdkOut, $sdkInc, $srcs, $fne, $res

cmd /c $cmd
if ($LASTEXITCODE -ne 0) { throw "native build failed: $LASTEXITCODE" }
Write-Host "native  -> $fne"

# --- 3. managed bridge -----------------------------------------------------
if (-not $SkipManaged) {
    $csc = Join-Path $vs 'MSBuild\Current\Bin\Roslyn\csc.exe'
    $refs = 'C:\Program Files (x86)\Reference Assemblies\Microsoft\Framework\.NETFramework\v4.8'
    $outManaged = Join-Path $root 'build\managed'
    New-Item -ItemType Directory -Force $outManaged | Out-Null

    $dll = Join-Path $outManaged 'ELanguageWPF.Core.dll'
    & $csc /nologo /target:library /out:"$dll" /noconfig /nostdlib+ /langversion:7.3 `
        /r:"$refs\mscorlib.dll" /r:"$refs\System.dll" /r:"$refs\System.Core.dll" `
        /r:"$refs\WindowsBase.dll" /r:"$refs\PresentationCore.dll" `
        /r:"$refs\PresentationFramework.dll" /r:"$refs\System.Xaml.dll" `
        (Join-Path $root 'managed\src\Bridge.cs')
    if ($LASTEXITCODE -ne 0) { throw "managed build failed: $LASTEXITCODE" }

    Copy-Item $dll $outFne -Force
    Write-Host "managed -> $dll"
}

# --- 4. dev tools ----------------------------------------------------------
$outTools = Join-Path $root 'build\tools'
New-Item -ItemType Directory -Force $outTools | Out-Null

foreach ($cpp in Get-ChildItem (Join-Path $root 'tools') -Filter *.cpp) {
    $exe = Join-Path $outTools ($cpp.BaseName + '.exe')
    $cmd = '"{0}" >nul 2>&1 && cd /d "{1}" && cl /nologo /MT /O2 /EHsc /wd4828 ' +
           '/source-charset:utf-8 /execution-charset:.936 /I"{2}" /I"{3}" "{4}" ' +
           '/Fe:"{5}" /link user32.lib gdi32.lib'
    $cmd = $cmd -f $vcvars, $root, $sdkOut, $sdkInc, $cpp.FullName, $exe
    cmd /c $cmd | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "tool build failed: $($cpp.Name)" }
    Write-Host "tool    -> $exe"
}

# --- 5. release package ----------------------------------------------------
$dist = Join-Path $root 'build\dist'
$pkg = Join-Path $dist 'ELanguageWPF-0.1.0'
New-Item -ItemType Directory -Force $pkg | Out-Null
Copy-Item (Join-Path $outFne 'ELanguageWPF.fne') $pkg -Force
Copy-Item (Join-Path $outFne 'ELanguageWPF.Core.dll') $pkg -Force

$zip = Join-Path $dist 'ELanguageWPF-0.1.0.zip'
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path (Join-Path $pkg '*') -DestinationPath $zip
Write-Host "dist    -> $zip"

Write-Host 'done.'
