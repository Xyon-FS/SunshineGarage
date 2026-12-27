# After publishing main and making the repository public, run with -Enable.
# Without that switch this is a read-only preflight.
[CmdletBinding()]
param([switch]$Enable)
$ErrorActionPreference = 'Stop'
$repo = 'repos/Xyon-FS/SunshineGarage'
$branch = 'main'
$site = 'https://xyon-fs.github.io/SunshineGarage/'

function Read-SunshineApi([string]$Endpoint) {
    $result = gh api $Endpoint
    if ($LASTEXITCODE -ne 0) { throw "GitHub query failed for $Endpoint" }
    return ($result | ConvertFrom-Json)
}

$info = Read-SunshineApi $repo
if ($info.visibility -ne 'public') {
    Write-Output 'Pages activation skipped. The repository is not public.'
    return
}
if ($info.has_pages) {
    $existing = Read-SunshineApi "$repo/pages"
    if ($existing.source.branch -ne $branch -or $existing.source.path -ne '/docs' -or
        $existing.build_type -ne 'legacy') {
        throw 'Pages already exists with a different source. No changes made.'
    }
    Write-Output "Pages already configured at $($existing.html_url)"
    return
}

$tree = Read-SunshineApi "$repo/git/trees/${branch}?recursive=1"
if ($tree.truncated) { throw 'Incomplete remote file list.' }
$files = @($tree.tree | Where-Object { $_.path -like 'docs/*' -and $_.type -ne 'tree' })
foreach ($required in 'docs/index.html','docs/.nojekyll','docs/buttons/try.svg') {
    if ($files.path -cnotcontains $required) { throw "Missing $required on remote main." }
}
foreach ($file in $files) {
    if ($file.mode -ne '100644' -or $file.path -cnotmatch '^docs/(index\.html|\.nojekyll|buttons/[a-z]+\.svg|screenshots/[a-z]+\.jpg|sunshine\.(gif|svg)|SunshineGarage\.mp4)$') {
        throw "Review unexpected Pages file before publishing: $($file.path)"
    }
}
$localIndex = Join-Path $PSScriptRoot '../docs/index.html'
$indexHash = git -C (Join-Path $PSScriptRoot '..') hash-object --path=docs/index.html -- $localIndex
if ($LASTEXITCODE -ne 0 -or $indexHash -ne ($files | Where-Object path -eq 'docs/index.html').sha) {
    throw 'The demo on remote main differs from the local demo.'
}
if (!$Enable) {
    Write-Output "Ready for $site. Run with -Enable to activate Pages."
    return
}
$body = @{build_type='legacy';source=@{branch=$branch;path='/docs'}} | ConvertTo-Json -Compress
$body | gh api "$repo/pages" --method POST --input - --silent
if ($LASTEXITCODE -ne 0) { throw 'GitHub could not enable Pages.' }
Write-Output "Pages configured. Allow time for the first deployment at $site"
