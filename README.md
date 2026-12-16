# gh-pages: Alternum's download page

This branch holds only the website at **https://kutaycoskuner.github.io/alternum**. The app's code is on `main`; this branch shares no history with it, so forks of `main` don't carry the site.

## Files

- `index.html`: the page: download cards, features, shortcuts
- `style.css`: the app's dark theme (colours from `resources/styles/dark.qss` on `main`)
- `releases.js`: points the download buttons at the newest release's files, matched by the end of their names (`-win-x64-setup.exe`, `-macos-universal.dmg` ...)
- `icon.png`, `favicon.png`: copies of `resources/icons/app.png` and `app-small.png` from `main`
- `.nojekyll`: tells GitHub Pages to serve the files as they are

## Updating

A new release needs no change here: the page reads the newest one when it loads.

Edit the page when features, file names (`PLATFORM_TAGS` in `scripts/tasks.py`) or the icon change. In the main project, the branch is checked out in `.pages/` (a git worktree):

```powershell
git -C .pages add -A
git -C .pages commit -m "<what changed>"
git -C .pages push
```

GitHub Pages publishes each push within a minute (Settings > Pages: Deploy from a branch, `gh-pages`, `/ (root)`).
