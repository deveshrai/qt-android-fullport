# Contributing to Quarry

Bug reports, ideas and changes are welcome at
https://github.com/deveshrai/qt-android-fullport/issues. For a bug, say which device it is and paste
what **Help › About Quarry › Copy to Clipboard** gives.

## Changes

- Changes to Qt and Qt Creator are patches in `patches/`. Edit the sources that
  `scripts/fetch-sources.sh` unpacks, then update the patch.
- Try it on a device or an emulator. `scripts/uitest.py` opens every menu item in a test build.
- Keep interface text short and plain.

## License

You keep your copyright. Your change is offered under the license of the part it's in:
GPL-3.0 for the IDE and scripts, MIT OR Apache-2.0 for the samples, and the original's license for
patches. `REUSE.toml` has the details, and [docs/LICENSING.md](docs/LICENSING.md) the reasons.

Sign your commits off with `git commit -s`. The `Signed-off-by` line it adds means you agree to the
[Developer Certificate of Origin](https://developercertificate.org): you wrote the change, or may
pass it on under this license.

New files need a license: put them where `REUSE.toml` covers them, or add an SPDX line. Anything by
someone else needs its license text too. `reuse lint` tells you if something is missing.
