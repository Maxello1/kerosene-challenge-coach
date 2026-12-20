param([string] $WorkshopTool = $env:KWS)
$ErrorActionPreference = 'Stop'
Push-Location -LiteralPath $PSScriptRoot
try {
    $meta = Get-Content -Raw -LiteralPath 'workshop/workshop.json' | ConvertFrom-Json
    $version = $meta.version
    if ($version -notmatch '^\d+\.\d+\.\d+$' -or
        !(Select-String -Quiet -SimpleMatch -LiteralPath 'src/main.cpp' -Pattern ('#define COACH_VERSION "' + $version + '"'))) {
        throw 'Workshop version does not match the ASI'
    }
    & .\build.cmd test
    if ($LASTEXITCODE) { throw 'Build or simulation checks failed' }
    if (!$WorkshopTool) {
        $sdk = if ($env:KEROSENE_SDK) { $env:KEROSENE_SDK } else { '..\Kerosene' }
        $WorkshopTool = Join-Path $sdk 'tools\workshop\kws.mjs'
    }
    if (!(Test-Path -LiteralPath $WorkshopTool -PathType Leaf)) { throw 'Pass -WorkshopTool with the path to Kerosene tools/workshop/kws.mjs' }
    $run = Join-Path 'build' ('check-' + [guid]::NewGuid().ToString('N'))
    $stage = New-Item -ItemType Directory -Path "$run\item" -Force
    Copy-Item -LiteralPath 'build/ChallengeCoach.asi','workshop/workshop.json','workshop/thumbnail.png' -Destination $stage.FullName
    & node $WorkshopTool inspect 'build/ChallengeCoach.asi'
    if ($LASTEXITCODE) { throw 'Workshop inspection failed' }
    & node $WorkshopTool init "$run\store"
    if ($LASTEXITCODE) { throw 'Could not initialize the local Workshop check' }
    & node $WorkshopTool add "$run\store" $stage.FullName
    if ($LASTEXITCODE) { throw 'Workshop rejected the local listing' }
    $files = [ordered]@{
        'mods/ChallengeCoach.asi' = 'build/ChallengeCoach.asi'
        'README.md' = 'README.md'
        'docs/thumbnail.png' = 'workshop/thumbnail.png'
        'licenses/Kerosene-LICENSE.txt' = 'notices/Kerosene-LICENSE.txt'
        'licenses/ViceHook-LICENSE.txt' = 'notices/ViceHook-LICENSE.txt'
        'licenses/ViceHook-NOTICE.md' = 'notices/ViceHook-NOTICE.md'
        'licenses/Landmarks.md' = 'notices/Landmarks.md'
    }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $dest = New-Item -ItemType Directory -Force -Path 'dist'
    $name = "ChallengeCoach-v$version.zip"
    $zip = Join-Path $dest.FullName $name
    $temp = Join-Path $stage.Parent.FullName $name
    $hashes = @{}
    $archive = [System.IO.Compression.ZipFile]::Open($temp, 'Create')
    try {
        foreach ($file in $files.GetEnumerator()) {
            $entry = $archive.CreateEntry($file.Key)
            $entry.LastWriteTime = [DateTimeOffset]::new(2026,12,20,0,0,0,[TimeSpan]::Zero)
            $stream = $entry.Open()
            try {
                if ($file.Key -eq 'README.md') {
                    $readme = (Get-Content -Raw -Encoding UTF8 -LiteralPath $file.Value).Replace('workshop/thumbnail.png','docs/thumbnail.png').Replace('notices/','licenses/')
                    $bytes = [Text.Encoding]::UTF8.GetBytes($readme)
                } else { $bytes = [IO.File]::ReadAllBytes((Join-Path $PSScriptRoot $file.Value)) }
                $stream.Write($bytes,0,$bytes.Length)
                $digest = [IO.MemoryStream]::new($bytes)
                try { $fileHash = (Get-FileHash -InputStream $digest -Algorithm SHA256).Hash }
                finally { $digest.Dispose() }
                $hashes[$file.Key] = $fileHash
            } finally { $stream.Dispose() }
        }
    } finally { $archive.Dispose() }
    $archive = [System.IO.Compression.ZipFile]::OpenRead($temp)
    try {
        foreach ($entry in $archive.Entries) {
            $stream = $entry.Open()
            try { $actual = (Get-FileHash -InputStream $stream -Algorithm SHA256).Hash }
            finally { $stream.Dispose() }
            if ($hashes[$entry.FullName] -ne $actual) { throw "Unexpected or damaged entry $($entry.FullName)" }
            $hashes.Remove($entry.FullName)
        }
        if ($hashes.Count) { throw 'Missing ZIP entries' }
    } finally { $archive.Dispose() }
    Copy-Item -LiteralPath $temp -Destination $zip -Force
    $hash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($hash -ne (Get-FileHash -LiteralPath $temp -Algorithm SHA256).Hash) { throw 'ZIP copy failed verification' }
    Set-Content -LiteralPath "$zip.sha256" -Value "$hash  $name" -Encoding ascii
    Write-Output "Verified $zip ($hash)"
} finally { Pop-Location }
