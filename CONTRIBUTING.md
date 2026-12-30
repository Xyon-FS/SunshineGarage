# Contributing to SunshineGarage

SunshineGarage aims to make the garage feel like a natural part of the in-game phone. I welcome changes that make common tasks easier while preserving the game's own rules, prices and confirmation steps.

## Report a problem or suggest an idea

Search [existing issues](https://github.com/Xyon-FS/SunshineGarage/issues) first. If you find the same problem, add your reproduction steps there.

- [Report a bug](https://github.com/Xyon-FS/SunshineGarage/issues/new?template=bug_report.yml). Include the versions you tested, what you expected and what happened. For retrieval issues, mention whether the vehicles share a name and which ones were active, impounded or stored.
- [Suggest a feature](https://github.com/Xyon-FS/SunshineGarage/issues/new?template=feature_request.yml). Describe the situation in the game and how the change would help.

Issues and pull requests may become public. Remove account names, addresses, local paths and vehicle identifiers from screenshots and log excerpts. Never attach saves, full logs, crash dumps, game archives or credentials.

### Diagnostic files

GitHub attachments are public. Review the file before sharing. Drag a plain `.txt` file into the last field of the [bug report](https://github.com/Xyon-FS/SunshineGarage/issues/new?template=bug_report.yml) or paste a short excerpt. You can also add it in a comment.

- For garage, photos, retrieval or stats, use `/data/fruitbasket/apps/garagename/garagename.log`. If multiple vehicles share a garage position, include the line marked `[SG-POS-01]` when available (RC3 onward).
- For startup, phone or version checks, use `/data/fruitbasket/phoned/phoned.log`.

Copy only the lines around the first error into a new text file before restarting the game. Remove personal data, IDs, addresses and local paths. Include the approximate time, exact on-screen message, game build, Sunshine version and payload launch order. If no file is available, a description and a cropped screenshot are enough.

## Branches and releases

`main` is the default branch and contains one commit per stable release. Use `dev` for development, pull requests and release candidate testing. If you test a development build, include its commit ID or release candidate tag in your report.

## Submit a change

1. Discuss large changes to the runtime, photo storage or vehicle selection in an issue before starting.
2. Fork the repository and create a topic branch from the latest upstream `dev`. If your fork only contains `main`, fetch `dev` from the upstream repository first. Keep each pull request focused on one change.
3. Follow the style of the files you edit. Add a regression test when fixing a bug. Keep the final payment decision with the player and leave ambiguous vehicle selections to Scooter Bros.
4. Follow [BUILD.md](BUILD.md) for code changes. Run the relevant tests and describe what you could verify locally and on PS5. If you could not test on hardware, say so. For documentation changes, check links and examples.
5. Open a pull request with **Xyon-FS/SunshineGarage** as the base repository and **`dev`** as the base branch. Check the base before submitting. Link the issue if available. Include before-and-after screenshots for visual changes when possible.

## Code and assets

Submit only material you have the right to share. Keep game files, extracted assets, local builds and generated release binaries out of pull requests. Preserve existing license notices and document new dependencies in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Code contributions follow the project's [GNU GPL v3 license](LICENSE) and applicable file-specific notices. The maintainer reviews changes and makes the final merge and release decisions.
