# Run from a Windows PowerShell prompt (1.0 or later):
# .\check\Test-Unimal.ps1 .\Release\Unimal.exe
param([string]$Executable)

$ErrorActionPreference = 'Stop'
if (-not $Executable) { throw 'Usage: .\Test-Unimal.ps1 path-to-unimal.exe' }
$exe = (Get-Item -LiteralPath $Executable).FullName
$root = Join-Path ([IO.Path]::GetTempPath()) ('Unimal smoke ' + [guid]::NewGuid().ToString('N'))
$ascii = [Text.Encoding]::ASCII

function Write-Fixture([string]$Name, [string]$Text) {
    [IO.File]::WriteAllText((Join-Path $root $Name), $Text, $ascii)
}

# All switches and filenames passed here are fixed, space-free arguments.
# FileName and WorkingDirectory are passed separately, so both may contain spaces.
function Invoke-Case([string]$Label, [string]$Arguments, [string]$Expected, [string]$Diagnostic) {
    $proc = New-Object System.Diagnostics.Process
    trap { $proc.Dispose(); break }
    $proc.StartInfo.FileName = $exe
    $proc.StartInfo.Arguments = $Arguments
    $proc.StartInfo.WorkingDirectory = $root
    $proc.StartInfo.UseShellExecute = $false
    $proc.StartInfo.RedirectStandardOutput = $true
    $proc.StartInfo.RedirectStandardError = $true
    [void]$proc.Start()
    # Expected output from these fixtures fits in each pipe. If a broken
    # executable floods a pipe, the deadline still ends the test.
    if (-not $proc.WaitForExit(15000)) {
        $proc.Kill()
        $proc.WaitForExit()
        throw "$Label timed out."
    }
    $stdout = $proc.StandardOutput.ReadToEnd().Replace("`r`n", "`n")
    $stderr = $proc.StandardError.ReadToEnd()
    if ($Diagnostic) {
        $ok = $proc.ExitCode -ne 0 -and $stdout.Contains($Diagnostic)
    } else {
        $ok = $proc.ExitCode -eq 0 -and [string]::Equals($Expected, $stdout, [StringComparison]::Ordinal)
    }
    if (-not $ok) {
        throw "$Label failed (exit $($proc.ExitCode)).`nExpected: $Expected$Diagnostic`nstdout: $stdout`nstderr: $stderr"
    }
    $proc.Dispose()
}

function Remove-Fixtures {
    if ([IO.Directory]::Exists($root)) { [IO.Directory]::Delete($root, $true) }
}

trap { Remove-Fixtures; break }

[void][IO.Directory]::CreateDirectory($root)
$main = @('#MP Include "defs.inc"', '#MP For i=1, 2', 'L#mp%di line=#mp%duAutoLine',
          '#MP Expand Stamp()', 'R#mp%di line=#mp%duAutoLine', '#MP Endfor', 'Z line=#mp%duAutoLine')
$defs = @('#MP Macro Stamp', 'M line=#mp%duAutoLine', '#MP Endm')
$expected = "L1 line=3`nM line=2`nR1 line=5`nL2 line=3`nM line=2`nR2 line=5`nZ line=7`n"
foreach ($eol in @("`n", "`r`n")) {
    foreach ($mainEnd in @('', $eol)) {
        foreach ($includeEnd in @('', $eol)) {
            Write-Fixture 'resume.u' (([string]::Join($eol, [string[]]$main)) + $mainEnd)
            Write-Fixture 'defs.inc' (([string]::Join($eol, [string[]]$defs)) + $includeEnd)
            Invoke-Case "Resume (EOL length $($eol.Length), final EOL lengths $($mainEnd.Length)/$($includeEnd.Length))" 'resume.u' $expected
        }
    }
}

foreach ($switch in @('d', 'D')) {
    $listName = 'native-list.txt'
    if ($switch -ceq 'D') { $listName = 'slash-list.txt' }
    $dep = Join-Path $root $listName
    Invoke-Case "Dependency -$switch" "-${switch}$listName resume.u" $expected
    $path = Join-Path $root 'defs.inc'
    if ($switch -ceq 'D') { $path = ($path -replace '^[A-Za-z]:', '').Replace('\', '/') }
    $actual = [IO.File]::ReadAllText($dep, [Text.Encoding]::Default).Replace("`r`n", "`n")
    if ($actual -cne "$path`n") { throw "Dependency -$switch expected '$path', got '$actual'." }
}

Write-Fixture 'options.u' "bar=#mp%dbar`n"
Write-Fixture 'outer.opt' "-fmiddle.opt`n"
Write-Fixture 'middle.opt' "-finner.opt`n"
Write-Fixture 'inner.opt' "-Nbar=-2147483648`n"
Invoke-Case 'Nested options and signed minimum' '-fouter.opt options.u' "bar=-2147483648`n"
Invoke-Case 'Out-of-range numeric option' '-Nbar=2147483648 options.u' '' 'F0111'

Write-Fixture 'formal.u' (([string]::Join("`n", [string[]]@('#MP Macro Show', '#MP Set n=#01#', 'n=#mp%dn', '#MP Endm', '#MP Show(42)'))) + "`n")
Invoke-Case 'Numeric formal argument' 'formal.u' "n=42`n"
Write-Fixture 'bad.u' (([string]::Join("`n", [string[]]@('#MP Macro Bad', '#MP Set n=#0001#', '#MP Endm', '#MP Bad(1)'))) + "`n")
Invoke-Case 'Malformed numeric formal argument' 'bad.u' '' 'L4000'
Write-Output 'Unimal smoke test passed (14 cases).'
Remove-Fixtures
