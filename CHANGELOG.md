# Quarry's changes

## 0.2.a1

- The code completion list stays open while you move through it with the arrow keys. A short list
  shrank to a thin line once it scrolled.
- The code editor should no longer turn gray while you work with the keyboard. Android's highlight for
  a focused field could cover it; it is switched off now, in apps you build too.

## 0.2.a0

**Dark mode**
- The form editor shows radio buttons, check boxes, input fields, frames, lists and group boxes
  again. In dark mode they were drawn in the background's color.
- Forms and their preview have the colors your app will have, and follow the system when it switches
  between light and dark.
- Apps you build are readable in dark mode: outlines you can see, selected text that isn't white on
  white, and disabled controls that look disabled. Build an app again to get this.

**Mouse, touchpad and pen**
- Right click works with a touchpad, by click or by tap with two fingers. It counted as a left click
  on Android 14 and later. Apps you build get this fix.
- An S Pen's side button is a right click.

**Fixed**
- Quarry could freeze when a tooltip appeared, and crash on coming back from another app.
- The preview of a large form opened with its title bar off the screen.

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
