# VS needs matching, explicit paths in both files to assign nested C++ filters.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root 'XGStudio-cpp-UI-Pro.vcxproj'
$groups = [ordered]@{
    'Source Files\core'      = 'src\*.cpp'
    'Source Files\comp'      = 'src\components\*.cpp'
    'Source Files\d3d'       = 'src\d3d\*.cpp'
    'Source Files\Materials' = 'src\Materials\*.cpp', 'src\Materials\*\*.cpp'
    'Source Files\packs'     = 'packs\*\*.cpp'
    'Source Files\tools'     = 'tools\*.cpp', 'tools\*\*.cpp'
    'Header Files\core'      = 'include\xgui\*.h'
    'Header Files\comp'      = 'include\xgui\components\*.h', 'src\components\*.h'
    'Header Files\d3d'       = 'src\d3d\*.h'
    'Header Files\Materials' = 'include\xgui\Materials\*.h', 'include\xgui\Materials\*\*.h'
    'Header Files\packs'     = 'include\xgui\packs\*.h'
}

$items = @()
$filters = @()
foreach ($group in $groups.Keys) {
    $filters += "    <Filter Include=`"$group`" />"
    $paths = foreach ($pattern in $groups[$group]) { Join-Path $root $pattern }
    foreach ($file in Get-ChildItem -Path $paths -File | Sort-Object FullName) {
        $path = [System.Security.SecurityElement]::Escape($file.FullName.Substring($root.Length + 1))
        $kind = if ($file.Extension -eq '.cpp') { 'ClCompile' } else { 'ClInclude' }
        $items += "    <$kind Include=`"$path`" />"
        $filters += "    <$kind Include=`"$path`"><Filter>$group</Filter></$kind>"
    }
}

function Update-GroupedFiles($file, $lines) {
    $xml = [IO.File]::ReadAllText($file)
    $newline = if ($xml.Contains("`r`n")) { "`r`n" } else { "`n" }
    $block = [regex]'(?s)<ItemGroup Label="GroupedFiles">.*?</ItemGroup>'
    if ($block.Matches($xml).Count -ne 1) { throw "Missing or duplicate GroupedFiles in $file" }
    $replacement = @('<ItemGroup Label="GroupedFiles">') + $lines + '  </ItemGroup>'
    $updated = $block.Replace($xml, { $replacement -join $newline })
    if ($updated -cne $xml) { [IO.File]::WriteAllText($file, $updated) }
}

Update-GroupedFiles $project $items
Update-GroupedFiles "$project.filters" $filters
