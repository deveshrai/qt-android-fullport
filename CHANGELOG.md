# Quarry's changes

## 0.2

The first full release. Every menu item and toolbar button was tried for it. Compared with 0.1.ay:

**Licenses**
- *Help › Licenses…* lists everything Quarry is made of, with license texts and links to the source.
- *Help › About Quarry* says what Quarry is, what it's made from, and which license it has.
- The samples are free to use in your own apps, under the MIT or Apache-2.0 license.
- Google's SDK license isn't marked as accepted any more. The SDK manager asks you when it downloads
  something.

**Building and debugging**
- Builds, Git downloads and debug sessions keep going when you switch to another app. Android froze
  Quarry after about ten seconds.
- Breakpoints work from the very start of an app, and so does *Debug › Start and Break on Main*. The
  app used to start before the debugger was ready.

**Fixed**
- Closing a question with the ✕ in its title bar now means *No* or *Cancel*. It could count as *Yes*:
  Git's "Do you want to revert it?" threw the changes away.
- Lists to pick from open with one tap. They often closed again at once. Apps you build get this fix.
- *Preferences › SDKs* offered to replace Quarry's tools with desktop ones that can't run on Android.
- An update keeps the Android platforms you installed with the SDK manager.
- *Help* opens on Qt's documentation instead of an empty page.
- *Window › Open in New Window* and the form editor's preview have a title bar with a close button.
- *File › Print…* suggests a file name.
- *Tools › Git › Local Repository › Log* showed too little after *Log of Selection*.
- Canceling *Tools › Git › Create Repository…* no longer writes a file.
- *Tools › QML/JS › Run Checks* works in projects without a QML module.
- *Help › Report Bug…* and *Contact…* go to Quarry's own issue tracker.

**Removed**, because they can't work on Android: Gitk, Git Gui and Subversion, a few ways to attach the
debugger, vi and the QML viewer under *Tools › External*, and The Qt Company's *Technical Support*.
