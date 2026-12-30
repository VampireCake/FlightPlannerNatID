# Pravi Release verziju i MSI instalaciju za Windows.
# Pokretanje iz foldera projekta:  powershell -ExecutionPolicy Bypass -File setup\makeSetup.ps1
# natID.SDK i natID.Utils moraju biti u korisnickom folderu, kao sto trazi natID.
param(
    [string]$NatIdHome = $env:USERPROFILE,
    [switch]$SkipBuild      # Release je vec napravljen (poziv iz Visual Studija)
)
$ErrorActionPreference = 'Stop'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$sdk = Join-Path $NatIdHome 'natID.SDK'
$collector = Join-Path $NatIdHome 'natID.Utils\windows\SetupCollector.exe'
$gtk = Join-Path $sdk 'bin\GTK'
foreach ($path in @((Join-Path $sdk 'bin\natGUI.dll'), (Join-Path $sdk 'bin\dataProvider.dll'), (Join-Path $gtk 'gtk-4-1.dll'), $collector)) {
    if (-not (Test-Path -LiteralPath $path)) { throw "Nedostaje: $path" }
}

$build = Join-Path $project 'build'
if (-not $SkipBuild) {
    cmake -S $project -B $build "-DNATID_SDK_ROOT=$($sdk -replace '\\', '/')"
    if ($LASTEXITCODE -ne 0) { throw 'CMake konfiguracija nije uspjela.' }
    cmake --build $build --config Release --target appFlightPlanner
    if ($LASTEXITCODE -ne 0) { throw 'Kompajliranje nije uspjelo.' }
}
if (-not (Test-Path -LiteralPath (Join-Path $build 'Release\appFlightPlanner.exe'))) { throw 'Prvo napravi Release verziju.' }

# Lista datoteka koje SetupCollector dodaje uz program
function Write-Package([string]$name, [string]$type, [string]$path, [string[]]$files) {
    $lines = @('<?xml version="1.0" encoding="utf-8"?>', '<Package>', "`t<Group type=`"$type`" path=`"$path`">")
    $lines += $files | ForEach-Object { "`t`t<File name=`"$_`"/>" }
    $lines += @("`t</Group>", '</Package>')
    foreach ($folder in (Join-Path $output 'Packages'), (Join-Path $stageSdk 'DevEnv\SetupCollectors\Packages')) {
        [IO.File]::WriteAllLines((Join-Path $folder "$name.xml"), [string[]]$lines)
    }
}

$output = Join-Path $project 'setup-output'
if (Test-Path -LiteralPath $output) { Remove-Item -LiteralPath $output -Recurse -Force }
New-Item -ItemType Directory -Path $output -Force | Out-Null
$config = Join-Path $output 'FlightPlanner.xml'
# Objavljeni SetupCollector trazi promjenljive i pakete pored konfiguracije
$shared = Join-Path $sdk 'DevEnv\SetupCollectors'
# SDK nema Regionals za svedski i latvijski, a u njega se nista ne dodaje. Zato se kopiraju njegovi resursi
# i dopune nasim datotekama, a DLL-ovi se i dalje uzimaju iz pravog SDK-a.
$stage = Join-Path $output 'home'
$stageSdk = Join-Path $stage 'natID.SDK'
New-Item -ItemType Directory -Path (Join-Path $stageSdk 'DevEnv'), (Join-Path $stageSdk 'bin') -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $NatIdHome 'natID.Utils\windows\Install.exe') -Destination (Join-Path $stageSdk 'bin') -Force
Copy-Item -LiteralPath (Join-Path $sdk 'Common') -Destination $stageSdk -Recurse -Force
Copy-Item -LiteralPath $shared -Destination (Join-Path $stageSdk 'DevEnv') -Recurse -Force
Copy-Item -Path (Join-Path $PSScriptRoot 'Regionals\*.xml') -Destination (Join-Path $stageSdk 'Common\Regionals') -Force
$variables = [IO.File]::ReadAllText((Join-Path $shared 'EnvVariables.xml'))
[IO.File]::WriteAllText((Join-Path $output 'EnvVariables.xml'), $variables.Replace('$natIDSDKPath/bin', "$($sdk -replace '\\', '/')/bin"))
Copy-Item -LiteralPath (Join-Path $shared 'Packages') -Destination $output -Recurse -Force
# natID-ov GTK4.xml navodi DLL-ove starije verzije, pa se lista pravi od onih koji postoje
Write-Package 'GTK4' 'dynLib' '$MyBin/GTK' (Get-ChildItem -LiteralPath $gtk -Filter '*.dll' | ForEach-Object { $_.BaseName })
Write-Package 'Uninstall' 'other' "$($project -replace '\\', '/')/setup" @('Uninstall.cmd')
$template = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'FlightPlanner.template.xml'))
# UTF-8 bez BOM-a
[IO.File]::WriteAllText($config, $template.Replace('@PROJECT@', ($project -replace '\\', '/')))
$realHome = $env:USERPROFILE
$env:USERPROFILE = $stage
& $collector $config "-exec=$((Join-Path $build 'Release') -replace '\\', '/')"
$result = $LASTEXITCODE
$env:USERPROFILE = $realHome
Remove-Item -LiteralPath $stage -Recurse -Force
if ($result -ne 0) { throw "SetupCollector nije uspio, kod $result." }
& (Join-Path $PSScriptRoot 'styleSetup.ps1') -Msi (Join-Path $output 'Flight Planner.msi')
Write-Output "Instalacija je u folderu: $output"
