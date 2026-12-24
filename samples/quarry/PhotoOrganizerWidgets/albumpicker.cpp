#include "albumpicker.h"
#include "ui_albumpicker.h"

#include "kit.h"
#include "library.h"

using kit::em;

AlbumPicker::AlbumPicker(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AlbumPicker)
{
    ui->setupUi(this);
    ui->column->setContentsMargins(em(), em(), em(), em());
    ui->column->setSpacing(em(0.5));
    ui->title->setFont(kit::font(1.15, QFont::Bold));
    ui->orNew->setFont(kit::font(0.8));
    kit::setInk(ui->orNew, kit::colors().muted);
    kit::fingerScroll(ui->albums);
    ui->make->setEnabled(false);
    connect(ui->name, &QLineEdit::textChanged, this, [this](const QString &text) { ui->make->setEnabled(!text.trimmed().isEmpty()); });
    connect(ui->make, &QPushButton::clicked, this, [this] { add(ui->name->text().trimmed()); });
    connect(ui->albums, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) { add(item->data(Qt::UserRole).toString()); });
    connect(ui->cancel, &QPushButton::clicked, this, &QDialog::reject);
}

AlbumPicker::~AlbumPicker()
{
    delete ui;
}

void AlbumPicker::ask(Library *library, const QVariantList &ids)
{
    m_library = library;
    m_ids = ids;
    ui->name->clear();
    ui->albums->clear();
    const QVariantList albums = library->albums().mid(1); // not the favorites: that's the heart
    for (const QVariant &v : albums) {
        const QVariantMap album = v.toMap();
        const QString name = album.value(QStringLiteral("name")).toString();
        auto item = new QListWidgetItem(name + QStringLiteral("  ·  ") + album.value(QStringLiteral("note")).toString(), ui->albums);
        item->setData(Qt::UserRole, name);
        item->setSizeHint({em(10), em(2.6)});
    }
    ui->albums->setVisible(!albums.isEmpty());
    ui->orNew->setText(albums.isEmpty() ? tr("A new album") : tr("Or a new album"));
    ui->albums->setFixedHeight(qMin(em(2.6) * int(albums.size()) + 4, em(13)));
    setFixedWidth(qMin(parentWidget()->width() - em(2), em(24)));
    adjustSize();
    open();
}

void AlbumPicker::add(const QString &album)
{
    if (album.isEmpty())
        return;
    const int n = m_library->addToAlbum(album, m_ids);
    emit added(n == 0 ? tr("Already in %1").arg(album) : tr("Added %1 to %2").arg(Library::photoCount(n), album));
    m_library->stopPicking();
    accept();
}
