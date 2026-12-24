# Licensing review

Written for release 0.2 (December 2026). It covers this repository and the APK built from it, says
which license applies to what, and explains why. It is a careful reading of the files, not legal
advice: get a lawyer's view before selling Quarry or signing anything that depends on this.

## In short

- **Quarry, the IDE, is GPL-3.0.** It's a changed Qt Creator, so it couldn't be anything else.
- **The samples are MIT or Apache-2.0**, whichever you prefer, so anyone can start an app from them,
  closed source included.
- **Apps made with Quarry belong to whoever makes them.** Quarry adds no conditions. Qt does: its
  libraries are in every app, under the LGPL.
- **The APK carries about 200 parts by others.** Each one's license, notice and source address is in
  the app under **Help › Licenses…**, and listed in [THIRD-PARTY.md](THIRD-PARTY.md).
- **One question is a judgement call:** passing on Google's `android.jar`. See
  [Google's SDK](#googles-sdk).

## What was wrong before 0.2

| Problem | Why it matters | Now |
|---|---|---|
| No license on the repository | Without one, nobody may reuse anything in it | `LICENSE`, `LICENSES/`, and `REUSE.toml`, which covers every file |
| The app had almost no notices | Nearly every license requires them: GPL, LGPL, Apache, MIT and BSD alike | Help › Licenses…, collected by a script from the parts themselves |
| The tools' license files were links to a folder we had left out | 37 of the 91 tool packages came without their license text | The texts are back in `usr/share/LICENSES` |
| No source for the GPL and LGPL programs | Whoever passes on the binaries has to make the source available | Each release has the source archives attached |
| Google's SDK license came marked as accepted | The SDK folder contained this Mac's record of having accepted it. Users have to do that themselves | Not shipped. The SDK manager asks when it downloads something |
| The app called itself Qt Creator, with its logo | The GPL covers code, not trademarks. A changed version should have its own name | It says Quarry, with its own icon, and says what it's made from |
| Four source files also offered The Qt Company's commercial license | It was copied from Qt's file header. Nobody here can offer that | GPL-3.0 with the Qt exception only |
| Lucide icons and a photo from Qt had no license text | ISC, MIT and BSD ask for it with every copy | `LICENSE-*.txt` beside them |
| *Contact…* sent people to Qt Creator's developers | They can't help with Quarry, and shouldn't have to | It points at Quarry's own issue tracker |

## Which license covers what

`REUSE.toml` is the authority, in the [REUSE](https://reuse.software) format. `reuse lint` checks that
no file is left out.

| Part | License |
|---|---|
| Scripts, Java code, documentation, branding | GPL-3.0-or-later |
| New files in Qt Creator (`patches/qtcreator`) | GPL-3.0-only with The Qt Company GPL Exception 1.0 |
| Changes to Qt Creator's own files | As the file they change: the same, with BSD for libarchive and QtKeychain |
| QR code generator in that patch | MIT (Project Nayuki) |
| Changes to Qt (`patches/qtbase`) | As the file they change: LGPL-3.0 or GPL for the libraries, GPL-3.0 with the exception for `androiddeployqt`, BSD-3-Clause for build files |
| Samples | MIT OR Apache-2.0 |
| llama.cpp and ggml, in two samples | MIT |
| Lucide icons, in several samples | ISC, and MIT for those that come from Feather |
| Fonts | SIL Open Font License 1.1 |

### Why these

**GPL-3.0 for the IDE.** Qt Creator is offered under the GPL version 3 or a commercial license from
The Qt Company. Quarry changes Qt Creator, so it is a derived work and has to carry the GPL. The files
that are compiled into it say *version 3 only*, like the ones around them. The scripts and Java code
stand on their own, so they say *or later*, which keeps them usable if a GPL version 4 appears.

**The Qt Company GPL Exception.** It says two things: what Qt's tools generate (moc and uic output,
for example) isn't covered by the GPL, and the GPL doesn't reach programs that merely work with the
tool. New files keep it, so that the whole IDE has the same terms.

**MIT or Apache-2.0 for the samples.** People copy samples, so the license has to stay out of the
way. MIT is short and works with everything. Apache-2.0 adds a patent grant that companies like. The
PeroxIDE samples they are ported from use the same pair.

**The license of the original for patches.** A patch is a change to someone's file. Giving it any
other license would only make the result harder to use, and harder to send back to Qt.

## The APK

Quarry's APK is a collection of separate programs, not one work. The IDE starts compilers, Git, a
shell and Java as their own processes. The GPL calls that an aggregate: each keeps its own license,
and none spreads to the others.

| Part | License | What it asks for | How that's met |
|---|---|---|---|
| Qt Creator with Quarry's changes | GPL-3.0 | Notices, the license text, complete source, no extra limits | About, Licenses, this repository, Qt Creator's source archive |
| Qt libraries | LGPL-3.0 | The same, and that users can replace the libraries | They're separate `.so` files, and the build scripts are here |
| Bash, coreutils, tar, make, Git, OpenJDK and other tools | GPL-2.0, GPL-3.0, LGPL | Source for exactly what is shipped | Source archives with every release |
| Clang, LLVM, CMake, Python, Ninja, curl and others | Apache-2.0, BSD, MIT, PSF | Notices | Licenses |
| NDK headers and libraries, R8, apksigner, sdkmanager | Apache-2.0, BSD, MIT | Notices | Google's own NOTICE files, in full |
| `android.jar` | See below | | |
| Qt's documentation | GFDL-1.3 | The license text | Licenses |
| Qt's examples | BSD-3-Clause | Notices | Licenses |

### Checked for conflicts

- **Git is GPL version 2 only**, which can't be combined with version 3 in one program. Quarry runs it
  as a separate program, so nothing is combined.
- **OpenSSL is Apache-2.0**, which can't be combined with GPL version 2 only. Quarry and Qt use it
  under version 3, which allows it.
- **OpenJDK has the Classpath exception**, so programs that run on it keep their own license.
- **Qt's GPL-only modules** (Charts, Graphs, Data Visualization, Virtual Keyboard and others) aren't
  in the APK. That is worth keeping in mind before adding one: every app that used it would have to
  be GPL.

### Google's SDK

Building an Android app needs `android.jar`: Android's public classes with nothing inside them, to
compile against. The APK has the one from Google's SDK, along with R8, apksigner and sdkmanager.

The SDK's terms forbid passing the SDK on (3.4). They also say that parts under an open source license
"are governed solely by the terms of that open source software license" (3.5).

- R8, apksigner and sdkmanager are clearly open source, and Google's notices say so.
- `android.jar` is built from the Android Open Source Project. Its source (`android-stubs-src.jar`)
  carries the Apache license on most files, and the GPL with the Classpath exception on the Java
  classes that come from OpenJDK. 261 of its 4,302 files name neither.

**My judgement: 3.5 covers it, so shipping it is reasonable.** The remaining risk is that Google could
read its terms more strictly for the finished file. The SDK also may not be used "to develop another
SDK" (3.2), and someone could try to call Quarry that.

**The alternative** is to leave `android.jar` out (about 40 MB) and have Quarry's SDK manager download
it on first launch, after showing Google's license. It costs one more step and a connection, which the
first build needs anyway, for Gradle. Do this before a store listing, before selling builds, or if
Google ever asks.

### Downloaded later, not in the APK

Gradle and the Android Gradle plugin (Apache-2.0) are downloaded from their publishers by the first
build. Models for the Assistant and Pop Stencil samples come from Hugging Face and GitHub when the
user asks for them. One of them, Qwen2.5 3B, is for research only, and the sample says so.

## Names and logos

- **"Qt" and "Qt Creator" are The Qt Company's trademarks.** Saying "made from Qt Creator 20.0.2" is
  a plain fact, and fine. Using either as Quarry's name wouldn't be.
- **The release tags** begin with `QT6.12+QTCreator20.0.2`. That tells versions apart, and the app
  itself never uses it as a name. For a store listing, call it just *Quarry*.
- **The package name `io.qtide`** contains "qt". Changing it would make Quarry a different app that
  can't update the installed one, so it stays. A store version would be the time to change it.
- **"Quarry" itself** hasn't been checked for other people's trademarks. Do that before putting money
  into the name.

## Growing

Written down now, because each of these is hard to change once others are involved.

**Contributions.** Contributors keep their copyright and offer their work under the license of the
part they change. They confirm that they may, with a `Signed-off-by` line (the
[Developer Certificate of Origin](https://developercertificate.org)). [CONTRIBUTING.md](../CONTRIBUTING.md)
says how. There is no contributor agreement, on purpose. PeroxIDE has one so that it can sell
commercial licenses, but Quarry can't do that anyway, because Qt Creator belongs to others.

**Money.** The GPL allows selling Quarry: signed builds, support, a paid store listing. It doesn't
allow a closed version, or stopping a buyer from passing it on. A closed product would need a
commercial agreement with The Qt Company for Qt Creator itself. Samples, templates and separate
services can have any terms.

**Google Play.** Licensing isn't the main obstacle. Quarry targets Android API 28 so that it can run
its own compilers, and Play requires a recent target. The `android.jar` question above would need
settling as well.

**F-Droid.** It builds everything from source and doesn't accept Google's SDK files inside an app.
Quarry's APK contains Termux's ready-made packages, so this would be a project of its own.

**Plugins.** A plugin loaded into Quarry runs as part of a GPL program, so if it is passed on it has
to be compatible with the GPL. The Qt exception doesn't change that. A separate program that Quarry
starts can have any license.

**Adding a part.** Before anything new goes into the APK:

1. Its license is one of those already here, or is checked against GPL-3.0 if it's linked into the IDE.
2. `scripts/collect-licenses.py` knows it. The packaging script runs this and stops if a text is missing.
3. If it's under the GPL, LGPL or MPL, its source goes into the release (`scripts/collect-sources.py`).
4. If apps built with Quarry will contain it, it's not GPL.

## Every release

1. `scripts/collect-licenses.py --table` updates THIRD-PARTY.md.
2. `reuse lint` passes.
3. `scripts/collect-sources.py --download <folder>` fetches the tools' sources and checks them.
4. These go on the release beside the APK: that folder as an archive, Qt's source, and Qt Creator's
   source. The changes are in this repository, at the release's tag.

Keep the sources up as long as the APK is, and for three years after the last download of it to be
safe with the GPL version 2 programs.

## Left for you to decide

1. **`android.jar`:** keep shipping it, as now, or download it on first launch.
2. **The pre-releases (0.1.a0 to 0.1.ay)** are still up. They have none of these notices. I would
   delete their APKs now that 0.2 replaces them, but haven't, because that can't be undone.
3. **The copyright line** says "Quarry contributors". A name or a company is easier to enforce.
4. **The signing key** is only on one Mac (`dist/keys/qtide.keystore`, not in Git). Without it no
   update can be installed over an existing Quarry. Keep a copy somewhere safe.
