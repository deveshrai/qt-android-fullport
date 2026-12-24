# Manual Samples

A Qt Widgets port of PeroxIDE's manual-samples: every sample in the PeroxIDE manual,
done in plain Qt, in one app. Each topic's page shows the samples' code beside a button
that runs it:

| Topic | Qt |
|---|---|
| A window | widgets in layouts, signals to lambdas, QLocale for money |
| Background work | Qt's thread pool, progress through queued calls, a Stop flag |
| Drawing | QPainter in paintEvent; a QImage made pixel by pixel |
| Tables and SQLite | QStandardItemModel in a QTableView; Qt SQL's SQLite and QSqlQueryModel |
| Dialogs | QMessageBox::about; a QDialog of your own, opened without blocking |
| Documents | Save / Save As; asking about unsaved changes in closeEvent |
| Files and folders | QFileDialog (on Android, the system's document picker) |
| Lists, pictures, languages | QStringListModel; QImageReader; QTranslator |
| Message boxes | QMessageBox's one-liners and custom buttons |
| Files in the app | the resource system (":/"), QStandardPaths |
| Snapshot | QWidget::grab |

As in the original, what you read is what runs: the code on each page is cut out of
`samples.cpp` (compiled into the app as a resource) between `// ANCHOR: name` and
`// ANCHOR_END: name`.

Wide, the topics sit in a list beside the page; on a phone the list is a page of its own
and a topic opens over it with a back arrow.

    --topic N    open on the Nth topic

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
