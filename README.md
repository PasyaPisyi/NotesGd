# NEON NOTES — Android cloud-build source

This repository contains the initial source project and GitHub Actions workflow for a Geometry Dash Geode mod.

## Upload to GitHub from Android
1. Extract this ZIP on your phone.
2. Upload the **contents** of the `NeonNotes-Geode-Source` folder to the root of your GitHub repository. Do not upload the ZIP as a mod.
3. Preserve `.github/workflows/android-build.yml` and its folder structure.
4. Open the repository's **Actions** tab. A push to `main` should start the workflow. You can also choose **Build NEON NOTES for Android** and tap **Run workflow**.
5. Open the completed workflow run and download the `NEON-NOTES-Android64` artifact.
6. Extract the artifact. If the build succeeds, it contains the `.geode` package to install through Geode.

## Target
- Geode SDK version: `v6.0.0` (selected by `mod.json`)
- Geometry Dash Android target: `2.2091`
- ABI: Android64 / arm64-v8a

## Important status
This is source code, **not** a ready-to-install `.geode` package. The first cloud build may reveal C++ SDK/API issues that must be fixed before installation. It has not been compiled or tested on a phone. If your game reports `2.209` rather than `2.2091`, verify compatibility before installing.
