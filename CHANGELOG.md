# Quarry's changes

## 0.2.a7

**Editor**
- A list of completions that comes late no longer takes the keyboard away from where you've gone in the
  meantime, such as *Go to Line* or a search field.
- *Escape* cancels a list that is about to come or is just opening. It opened all the same.

**The Nozzle Designer samples, Qt Quick and Widgets**
- STEP files open in CAD programs as solids with true curved surfaces, one for each engine. They opened
  empty in those built on Open CASCADE, such as FreeCAD, and are now a few kilobytes instead of five
  megabytes.
- The Qt Quick one's Profile and Flow drawings follow the sliders. They stayed as they were until the
  window changed size. On phones its header keeps clear of the status bar and the camera.
- The air's pressure above 20 km is the US Standard Atmosphere's. It was up to about 18% off, so the
  best expansion for high altitudes differs a little.
- The chamber's wall no longer has a small step at contraction ratios below 1.7.
- After an export, the message has the file's name. It could be a number.
- There's an app of its own too, for Mac and Android:
  [Rocket Nozzle Designer](https://github.com/deveshrai/Rocket-Nozzle-Designer-v1).

## 0.2.a6

**Much faster: change, run, look**
- After a change in one file, only that file is compiled again. In projects with forms *every* file with
  a form was: CMake makes it so on computers too, where it's less noticed. For an app with 47 forms,
  from tapping *Run* to seeing it took 170 seconds, and now takes 18 (on an emulator).

**No more freezes**
- Creating or opening the first project no longer stops everything for ten seconds and more. Quarry
  asked Google's SDK manager which platform is installed, and that asks a server first. The SDK
  Manager dialog opens at once as well, and lists what can be installed when that has arrived.
- A device that sleeps or is out of reach no longer keeps Quarry waiting.
- Starting is quicker, and so is opening projects.
- Qt is compiled for speed. Its default for Android is the smallest size.

**Windows: DeX, pop-up view, split screen**
- Apps you make are no longer cut off at the bottom by as much as the window's title bar is high. It
  happened to windows that draw behind the system bars (`Qt::ExpandedClientAreaHint`), and to full
  screen ones.
- Quarry itself is no longer cut off at the right when it starts in a small window.
- Long menus scroll. They used to get a second column that was cut off, *Save* included.
- Menus that don't fit the menu bar are behind a » at its end.

**Nothing gets lost**
- What you type is backed up every 20 seconds, and when you leave Quarry. It was every 5 minutes. If
  Android stops Quarry, the text is back the next time.
- The open project and files come back after that too, also when Quarry was stopped while it was in
  front, or was left while it was starting.

**Forms made of forms**
- *New Component...* (in *File*, a project's menu, and the form editor's toolbar) asks for a name and
  makes a form with its class, in one step.
- Your project's own forms are in the widget box, under *My Components*. Drag them into other forms,
  where they look like what they are. Double-click one to open its form.
- If a form needs something in `CMakeLists.txt`, to find those classes or to show SVG icons, Quarry
  says so and adds it for you.
- The *...* beside an icon opens your project's graphics.
- What you drop beside or below a narrow widget goes there. It could end up above it.
- One click on a property's check box changes it. It took two.
- In the Object Inspector, the filter shows what it finds instead of the closed branches it's in, and an
  object you click there is the one that's edited. Before, it could be the one selected earlier.
  *Delete* works there too.
- More room for the form and for the values of properties.

**Easier to see and to hit**
- Quarry has the size you set in Android's display settings. It rounded the scale, so at 1.4 it was
  almost a third too small, and at 1.5 a third too large.
- File, color, font and other dialogs, menus and lists have the same text size as the rest of Quarry.
  Theirs was a fifth larger, which made dialogs crowded.
- Progress dialogs show what they're doing. The text was behind the title bar.
- Check boxes, radio buttons, arrows, scroll bars and margins have their full size, in Quarry and in
  your Widgets apps. They were a quarter smaller than intended.
- Icons are no longer half their size at some display scales.
- Dialogs open in their place instead of jumping there.
- Lists coast smoothly on screens with 90 or 120 pictures a second.
- The on-screen keyboard no longer shows for a moment while you type on a real one.
- New projects use CMake for Qt 6 unless you choose otherwise.

## 0.2.a5

**Pull the latest version**
- Right-click a project that comes from Git (or hold a finger on it) and choose *Pull Latest Version*.
  Quarry gets the server's new commits and lists them, and *Show Changes* shows what they changed.
- What you've changed stays, committed or not, and so do files that aren't in Git yet.
- If you and the server changed the same lines, *Resolve Conflicts* opens: your text in green, the
  server's in blue. Tap *Keep Mine*, *Keep Server's* or *Keep Both* for each place, or edit the text. For
  images, and files one side deleted, you choose a version.
- *Undo the Pull* puts everything back exactly as it was. *Later* leaves the conflicts marked in the
  files. The menu then says *Resolve Conflicts...*, also after Quarry was closed.
- Private repositories ask you to sign in, once if you choose *Stay signed in*.
- *Tools › Git › Remote Repository › Pull* does the same. It used to fail when both sides had new commits.
- Conflicts of other Git commands (merge, rebase, cherry-pick, a popped stash) open there too. Qt Creator
  needs another program for them, and there's none for Android.

**Fixed**
- *Open from Git Link*: the explanation above the sign-in is no longer cut off.

## 0.2.a4

**Every sample in Qt Widgets**
- Nine more twins: *Graphing Calculator*, *Stock Dashboard*, *Track Explorer*, *Point Cloud Studio*,
  *Nozzle Designer*, *Music Player*, *Photo Organizer*, *Pop Stencil* and *Assistant*. With the five
  from 0.2.a3 and the seven that were Widgets apps already, all 21 samples now have a Widgets version.
  The Qt Quick versions stay.
- Every Widgets sample has a `CMakeLists.txt` and a `.pro` side by side. Open either.
- They have the files Qt Creator's own templates make: `main.cpp`, and `mainwindow.h`, `.cpp` and
  `.ui`. The five twins from 0.2.a3 were changed to that as well, and so were *Manual Samples*,
  *Notes Vault*, *Stock Viewer* and *Time and Invoices*, whose windows were built in code.
- Every sample has its own icon and name on the device.
- [How the two versions compare](docs/WIDGETS-TWINS.md), app by app.

**A fresh copy of any sample**
- *File › Fresh Copy of a Sample…* copies a sample into a new folder and opens it. Use it to get the
  current version of a sample you've changed, moved or deleted.

**Smoother 3D**
- *Graphing Calculator* has PeroxIDE's lighting, and *Track Explorer* draws its ground with the graphics
  chip instead of tile by tile. While you turn them, and *Point Cloud Studio* and *Nozzle Designer*,
  smooth edges wait until you stop, which keeps large screens fluid.
- *Graphing Calculator* has a *DEL* key.

**Fixed in apps you build** (build them again to get this)
- Apps built from a `.pro` file can use HTTPS. Only CMake projects could.
- No empty strip stays at the top after the screen keyboard closes. It could when the text field was
  near the bottom.
- 3D views in Widgets apps (`QRhiWidget`, `QOpenGLWidget`) show as soon as they appear. They stayed
  black until something else in the window changed.
- An app closed while it's starting really closes. It stayed behind without a window, and came up
  empty the next time.

**Fixed**
- Quarry starts again after you close it while it's starting, or open it the moment an update is
  installed. It came up empty and stopped responding. It also no longer blames the *Android* plugin
  and offers to turn it off, unless the same plugin fails three times in a row.
- *Run* pressed during a build waits until the app is installed. It started too early, which gave an
  error or the app's previous version.
- Opening a project for the first time no longer brings up the screen keyboard, which covered part of the
  *Configure Project* page.
- *Run* on a device that hasn't allowed debugging from Quarry says so and opens *Devices…*. It used to
  say that the device didn't support the architecture.
- *Stock Dashboard* and *Stock Viewer* always show the sector and industry. Some of Yahoo's answers lack
  the names they looked for.
- *Notes Vault*: going back from a note to the list doesn't bring up the screen keyboard.
- *Photo Organizer* says "1 copy", not "1 copies".
- *Track Explorer* (Qt Quick) no longer shows the list of activities twice when you unfold the device with the
  list open. Both versions keep imported activities if the device loses power right after.

## 0.2.a3

**Five samples in Qt Widgets**
- *Barista*, *Team Kanban*, *Weather*, *Nutrition* and *IoT Dashboard* each have a twin made with Qt
  Widgets, with the same features and design: *BaristaWidgets* and so on, in your projects folder.
- [How they compare](docs/WIDGETS-TWINS.md): what Qt provides, what had to be added, and how each was
  made.

**Fixed**
- Widgets apps you build: Android's Back closes an open dialog, menu or list. It used to leave the
  app. Build your app again to get this.
- *Nutrition*: "a glass of red" is wine, not an onion.

## 0.2.a2

**Forms in light and dark mode**
- See a form in either mode before you build anything. The half-filled circle in the form editor's
  toolbar switches the form you're editing. *Tools › Form Editor › Preview in Light Mode* and *Preview
  in Dark Mode* open a preview.
- Forms and previews use this device's own Android colors and text size, so they match the app that
  gets built.

**Devices with 16 KB memory pages**
- Quarry can build on them now. Until this version CMake, Ninja and Java didn't start there.

**Git over SSH**
- Quarry has an SSH client. *Open from Git Link* takes `git@…` links as they are if you have a key in
  `~/.ssh`, and *Tools › Git* and the terminal can push with it. Make a key in the terminal with
  `ssh-keygen`.

**Light and dark**
- When Android switches between light and dark, Quarry offers to restart in the matching theme. It
  doesn't if you chose a theme yourself.
- The status bar's clock and icons can be read on either theme.
- Names of properties you can't change are readable in the form editor's dark mode.

**Files**
- An SD card or USB drive shows up in the sidebar of file dialogs. Projects on it build.
- Typing or pasting a folder's path into a file dialog no longer shows an empty list.

**Fixed**
- *Restart Now* restarts Quarry. It only closed it.
- The line you tap stays visible when the on-screen keyboard opens.
- On a tablet held upright, *Configure Project* is no longer covered when you open a new project.
- Apps you build:
  - An app that is always light, or always dark, got larger text when the device was in the other
    mode.
  - An app closed during its first start could lose Android's look for good.
  - Check boxes on a light window had no outline in dark mode.
- Samples: *JS Pad* zooms in steps again, and *Track Explorer* loads its map without warnings.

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
