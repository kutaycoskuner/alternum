// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-16
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// releases.js -- points the download buttons at the newest release's files.
//
// Asks GitHub's API for the latest release, then gives every link with a data-suffix the
// file whose name ends with it (e.g. "-win-x64-setup.exe", from PLATFORM_TAGS in
// scripts/tasks.py on main) and shows its size; the version line links to the release.
// Without an answer (offline, rate limit, private repository) the links stay on the
// releases page, so every button still leads somewhere.

const REPOSITORY = "kutaycoskuner/alternum";
const LATEST_URL = `https://api.github.com/repos/${REPOSITORY}/releases/latest`;

/** "24 MB" from a size in bytes. */
function formatSize(bytes) {
    return `${Math.round(bytes / 1e6)} MB`;
}

async function showLatestRelease() {
    const response = await fetch(LATEST_URL, { headers: { Accept: "application/vnd.github+json" } });
    if (!response.ok)
        return;  // the links keep pointing at the releases page
    const release = await response.json();

    for (const link of document.querySelectorAll("a[data-suffix]")) {
        const asset = release.assets.find(a => a.name.endsWith(link.dataset.suffix));
        if (!asset)
            continue;
        link.href = asset.browser_download_url;
        link.querySelector(".size").textContent = formatSize(asset.size);
    }

    const version = document.getElementById("version");
    version.textContent = "";
    const link = document.createElement("a");
    link.href = release.html_url;
    link.textContent = `Version ${release.tag_name.replace(/^v/, "")}`;
    version.append(link);
}

showLatestRelease().catch(() => { /* network error: the fallback links stay */ });
