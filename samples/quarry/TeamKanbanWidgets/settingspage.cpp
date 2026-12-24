#include "settingspage.h"

#include "store.h"

#include <QFileDialog>
#include <QUrl>

using kit::em;

SettingsPage::SettingsPage(Store *store, QWidget *parent)
    : ScrollPage(36, parent), m_store(store)
{
    column()->addWidget(kit::label(tr("Settings"), {}, 1.6, QFont::Bold));
    auto form = new QWidget;
    m_form.setupUi(form);
    m_form.column->setContentsMargins(0, 0, 0, 0);
    m_form.column->setSpacing(em(0.6));
    for (QLabel *l : {m_form.nameLabel, m_form.folderLabel, m_form.exportLabel})
        l->setFont(kit::font(1, QFont::Bold));
    for (QLabel *l : {m_form.folderLabel, m_form.exportLabel, m_form.about})
        l->setContentsMargins(0, em(0.6), 0, 0);
    for (QLabel *l : {m_form.folder, m_form.folderHelp, m_form.about})
        kit::setInk(l, kit::colors().muted);
    column()->addWidget(form);

    auto show = [this] {
        m_form.name->setText(m_store->me());
        // Zero-width spaces: a long path can break after any slash.
        m_form.folder->setText(m_store->folder().replace(QLatin1Char('/'), QStringLiteral("/​")));
    };
    show();
    connect(store, &Store::settingsChanged, this, show);
    connect(m_form.name, &QLineEdit::editingFinished, this, [this] { m_store->setMe(m_form.name->text()); });
    connect(m_form.chooseFolder, &QPushButton::clicked, this, [this] {
        const QUrl dir = QFileDialog::getExistingDirectoryUrl(window(), tr("Boards folder"));
        if (dir.isEmpty())
            return;
        m_store->chooseFolder(dir);
        emit toast(tr("Boards are now in %1").arg(m_store->folder()));
    });
    connect(m_form.exportBoard, &QPushButton::clicked, this, [this] {
        const QString file = m_store->exportMarkdown(m_boardId);
        emit toast(file.isEmpty() ? tr("Couldn't export the board.") : tr("Saved %1").arg(file));
    });
    setBoard({});
}

void SettingsPage::setBoard(const QString &id)
{
    m_boardId = id;
    m_form.exportBoard->setEnabled(!id.isEmpty());
}
