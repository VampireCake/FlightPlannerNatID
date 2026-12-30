# Uredjuje gotov MSI: izgled prozora, izbor jezika, tekstovi iz setupTexts.txt i ime programa.
# MSI je mala baza podataka, pa se mijenja SQL naredbama preko Windows Installera.
# Svaki tekst u prozorima je promjenljiva, npr. [T_WelcomeDlg_Next]. Dugme jezika im upise vrijednosti.
param([Parameter(Mandatory = $true)][string]$Msi)
$ErrorActionPreference = 'Stop'

function Invoke-Com($object, [string]$name, [string]$kind, [object[]]$values) {
    $object.GetType().InvokeMember($name, $kind, $null, $object, $values)
}
$installer = New-Object -ComObject WindowsInstaller.Installer
$database = Invoke-Com $installer 'OpenDatabase' 'InvokeMethod' @($Msi, 1)      # 1 = izmjene vrijede tek poslije Commit

# Izvrsava SQL naredbu; vrijednosti idu redom na mjesta oznacena sa ?
function Invoke-Sql([string]$sql, [object[]]$values = @()) {
    $view = Invoke-Com $database 'OpenView' 'InvokeMethod' @($sql)
    $record = Invoke-Com $installer 'CreateRecord' 'InvokeMethod' @([Math]::Max($values.Count, 1))
    for ($i = 0; $i -lt $values.Count; $i++) {
        $property = if ($values[$i] -is [int]) { 'IntegerData' } else { 'StringData' }
        [void](Invoke-Com $record $property 'SetProperty' @(($i + 1), $values[$i]))
    }
    [void](Invoke-Com $view 'Execute' 'InvokeMethod' @($record))
    [void](Invoke-Com $view 'Close' 'InvokeMethod' @())
}
function Add-Control([string]$dialog, [string]$name, [string]$type, [int[]]$box, [int]$attributes, [string]$text, [string]$next) {
    Invoke-Sql ('INSERT INTO `Control` (`Dialog_`,`Control`,`Type`,`X`,`Y`,`Width`,`Height`,`Attributes`,`Text`,`Control_Next`) ' +
                'VALUES (?,?,?,?,?,?,?,?,?,?)') @($dialog, $name, $type, $box[0], $box[1], $box[2], $box[3], $attributes, $text, $next)
}
function Move-Control([string]$dialog, [string]$name, [int[]]$box, [string]$next) {
    Invoke-Sql 'UPDATE `Control` SET `X`=?, `Y`=?, `Width`=?, `Height`=?, `Control_Next`=? WHERE `Dialog_`=? AND `Control`=?' `
        @($box[0], $box[1], $box[2], $box[3], $next, $dialog, $name)
}
function Add-Event([string]$control, [string]$name, [string]$argument, [int]$order) {
    Invoke-Sql ('INSERT INTO `ControlEvent` (`Dialog_`,`Control_`,`Event`,`Argument`,`Condition`,`Ordering`) VALUES (?,?,?,?,?,?)') `
        @('LanguageDlg', $control, $name, $argument, '1', $order)
}

# Slika i stil naslova (boja je zapisana kao BBGGRR)
$view = Invoke-Com $database 'OpenView' 'InvokeMethod' @('INSERT INTO `Binary` (`Name`,`Data`) VALUES (?,?)')
$record = Invoke-Com $installer 'CreateRecord' 'InvokeMethod' @(2)
[void](Invoke-Com $record 'StringData' 'SetProperty' @(1, 'Picture'))
[void](Invoke-Com $record 'SetStream' 'InvokeMethod' @(2, "$PSScriptRoot\picture.bmp"))
[void](Invoke-Com $view 'Execute' 'InvokeMethod' @($record))
[void](Invoke-Com $view 'Close' 'InvokeMethod' @())
Invoke-Sql 'INSERT INTO `TextStyle` (`TextStyle`,`FaceName`,`Size`,`Color`,`StyleBits`) VALUES (?,?,?,?,?)' @('Heading', 'Segoe UI', 15, 0x833561, 1)
# Bez ovoga Windows Installer koristi stari sistemski font
Invoke-Sql 'INSERT INTO `Property` (`Property`,`Value`) VALUES (?,?)' @('DefaultUIFont', 'Default')

# Svi prozori su iste velicine: slika lijevo, naslov desno, dugmad dole
Invoke-Sql ('INSERT INTO `Dialog` (`Dialog`,`HCentering`,`VCentering`,`Width`,`Height`,`Attributes`,`Title`,`Control_First`,`Control_Default`,`Control_Cancel`) ' +
            'VALUES (?,?,?,?,?,?,?,?,?,?)') @('LanguageDlg', 50, 50, 450, 290, 3, '[ProductName]', 'BA', 'BA', 'Cancel')
Invoke-Sql 'UPDATE `Dialog` SET `Width`=450, `Height`=290, `Title`=?' @('[ProductName]')
foreach ($name in 'HeaderRect', 'AppIconCtrl', 'AppIcon', 'LineFoot', 'Title', 'ActionLabel') {
    Invoke-Sql 'DELETE FROM `Control` WHERE `Control`=?' @($name)
}
foreach ($dialog in 'LanguageDlg', 'WelcomeDlg', 'ProgressDlg', 'SuccessDialog', 'AlreadyInstalledDlg') {
    Add-Control $dialog 'Picture' 'Bitmap' @(0, 0, 150, 290) 1 'Picture' ''
    Add-Control $dialog 'Heading' 'Text' @(168, 16, 268, 24) 65539 '{\Heading}[ProductName] [ProductVersion]' ''
}
Add-Control 'WelcomeDlg' 'Subtitle' 'Text' @(168, 42, 268, 14) 65539 '' ''
Move-Control 'WelcomeDlg' 'FolderLabel' @(168, 66, 264, 12) ''
Move-Control 'WelcomeDlg' 'FolderEdit' @(168, 79, 264, 16) 'ShortcutCheck'
Move-Control 'WelcomeDlg' 'ShortcutCheck' @(168, 101, 264, 14) 'LicenseText'
Move-Control 'WelcomeDlg' 'LicenseLabel' @(168, 124, 264, 12) ''
Move-Control 'WelcomeDlg' 'LicenseText' @(168, 137, 264, 90) 'LicenseAccept'
Move-Control 'WelcomeDlg' 'LicenseAccept' @(168, 234, 264, 14) 'Next'
Move-Control 'WelcomeDlg' 'Next' @(284, 260, 70, 18) 'Cancel'
Move-Control 'WelcomeDlg' 'Cancel' @(362, 260, 70, 18) 'FolderEdit'
Move-Control 'ProgressDlg' 'StatusText' @(168, 50, 264, 24) ''
Move-Control 'ProgressDlg' 'ProgressBar' @(168, 84, 264, 12) ''
Move-Control 'ProgressDlg' 'Cancel' @(362, 260, 70, 18) ''
foreach ($dialog in 'SuccessDialog', 'AlreadyInstalledDlg') {
    Move-Control $dialog 'Message' @(168, 50, 264, 48) ''
    Move-Control $dialog 'OK' @(362, 260, 70, 18) ''
}

# Izbor jezika: po jedno dugme za svaki jezik
$languages = @('BA', 'EN', 'DE', 'FR', 'SE', 'LV')
$names = @('Bosanski', 'English', 'Deutsch', ('Fran' + [char]0xE7 + 'ais'), 'Svenska', ('Latvie' + [char]0x161 + 'u'))
Add-Control 'LanguageDlg' 'Subtitle' 'Text' @(168, 42, 268, 14) 65539 'Izaberi jezik / Choose a language' ''
for ($i = 0; $i -lt 6; $i++) {
    $box = @((168 + 136 * ($i % 2)), (76 + 34 * [Math]::Floor($i / 2)), 128, 26)
    $next = if ($i -lt 5) { $languages[$i + 1] } else { 'Cancel' }
    Add-Control 'LanguageDlg' $languages[$i] 'PushButton' $box 3 $names[$i] $next
}
Add-Control 'LanguageDlg' 'Cancel' 'PushButton' @(362, 260, 70, 18) 3 'Cancel' 'BA'
Add-Event 'Cancel' 'EndDialog' 'Exit' 1
Invoke-Sql 'INSERT INTO `InstallUISequence` (`Action`,`Sequence`) VALUES (?,?)' @('LanguageDlg', 1090)

$order = 1
foreach ($line in [IO.File]::ReadAllLines((Join-Path $PSScriptRoot 'setupTexts.txt'))) {
    if (-not $line -or $line.StartsWith('#')) { continue }
    $fields = $line.Split('|')
    if ($fields.Count -ne 8) { throw "Neispravan red u setupTexts.txt: $line" }
    $property = "T_$($fields[0])_$($fields[1])"
    $style = if ($fields[1] -eq 'Heading') { '{\Heading}' } else { '' }
    Invoke-Sql 'UPDATE `Control` SET `Text`=? WHERE `Dialog_`=? AND `Control`=?' @("$style[$property]", $fields[0], $fields[1])
    Invoke-Sql 'INSERT INTO `Property` (`Property`,`Value`) VALUES (?,?)' @($property, $fields[2])
    for ($i = 0; $i -lt 6; $i++) { Add-Event $languages[$i] "[$property]" $fields[$i + 2] $order }
    $order++
}
foreach ($language in $languages) { Add-Event $language 'EndDialog' 'Return' $order }
Invoke-Sql 'DELETE FROM `EventMapping` WHERE `Control_`=?' @('StatusText')      # inace bi tekst zamijenili nazivi internih radnji

# Instalirani program se zove Flight Planner.exe (oblik "kratko|dugo ime"), a u projektu ostaje appFlightPlanner.exe
Invoke-Sql 'UPDATE `File` SET `FileName`=? WHERE `FileName`=?' @('FLIGHTPL.EXE|Flight Planner.exe', 'appFlightPlanner.exe')
Invoke-Sql 'UPDATE `Shortcut` SET `Target`=?' @('[INSTALLDIR]Flight Planner.exe')
Invoke-Sql 'UPDATE `Property` SET `Value`=? WHERE `Property`=?' @('[INSTALLDIR]Flight Planner.exe,0', 'ARPDISPLAYICON')

# SetupCollector pravi folder firme i u njemu folder programa. Ovdje je dovoljan jedan, a precica ide pravo u Start meni.
Invoke-Sql 'UPDATE `Directory` SET `Directory_Parent`=? WHERE `Directory`=?' @('ProgramFiles64Folder', 'INSTALLDIR')
Invoke-Sql 'UPDATE `Shortcut` SET `Directory_`=? WHERE `Directory_`=?' @('ProgramMenuFolder', 'AppMenuFolder')
Invoke-Sql 'DELETE FROM `CreateFolder` WHERE `Directory_`=?' @('AppMenuFolder')
Invoke-Sql 'DELETE FROM `RemoveFile` WHERE `DirProperty`=?' @('AppMenuFolder')

# Novi setup sam ukloni staru instalaciju: ima svoju oznaku, a uklanjanje ide prije kopiranja
Invoke-Sql 'UPDATE `Property` SET `Value`=? WHERE `Property`=?' @([guid]::NewGuid().ToString('B').ToUpper(), 'ProductCode')
Invoke-Sql 'UPDATE `InstallExecuteSequence` SET `Sequence`=? WHERE `Action`=?' @(1450, 'RemoveExistingProducts')

[void](Invoke-Com $database 'Commit' 'InvokeMethod' @())
[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($database)
[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($installer)
Write-Output 'Instalacija je uredjena i prevedena na 6 jezika.'
