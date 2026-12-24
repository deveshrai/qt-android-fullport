#include "viewer.h"
#include "ui_viewer.h"

#include "kit.h"
#include "library.h"

#include <QKeyEvent>
#include <QPainter>

using kit::em;

Viewer::Viewer(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Viewer)
{
    ui->setupUi(this);
    ui->row->setContentsMargins(0, 0, 0, 0);
    ui->row->setSpacing(0);
    ui->row->setStretch(0, 1);
    ui->stage->setSpacing(em(0.3));
    ui->bar->setContentsMargins(em(0.7), em(0.7), em(0.7), 0);
    ui->bar->setSpacing(em(0.4));
    ui->bar->setStretch(1, 1);
    ui->names->setSpacing(0);
    ui->detailsColumn->setContentsMargins(em(), em(), em(), em());
    ui->detailsColumn->setSpacing(em(0.1));
    ui->name->setElideMode(Qt::ElideMiddle);
    ui->name->setFont(kit::font(1, QFont::Bold));
    ui->detailsTitle->setFont(kit::font(1, QFont::Bold));
    for (QLabel *l : findChildren<QLabel *>())
        kit::setInk(l, Qt::white);
    for (QLabel *l : {static_cast<QLabel *>(ui->when), ui->position, ui->takenLabel, ui->cameraLabel, ui->exposureLabel, ui->sizeLabel, ui->placeLabel, ui->albumsLabel, ui->fileLabel}) {
        l->setFont(kit::font(0.8));
        kit::setInk(l, QColor(0xa1, 0xa1, 0xaa));
    }
    for (QLabel *l : {ui->taken, ui->camera, ui->exposure, ui->size, ui->place, ui->albums, ui->file})
        l->setContentsMargins(0, 0, 0, em(0.6));
    ui->position->setContentsMargins(0, 0, 0, em(0.6));
    auto flow = new FlowLayout(em(0.5), em(0.5));
    for (QPushButton *b : {ui->map, ui->reveal, ui->openWith})
        flow->addWidget(b);
    ui->detailButtons->setLayout(flow);
    kit::fingerScroll(ui->details);
    setFocusPolicy(Qt::StrongFocus);
    for (QPushButton *b : findChildren<QPushButton *>())
        b->setFocusPolicy(Qt::TabFocus); // the keys stay the viewer's

    connect(ui->close, &QPushButton::clicked, this, &Viewer::closed);
    connect(ui->previous, &QPushButton::clicked, this, [this] { step(-1); });
    connect(ui->next, &QPushButton::clicked, this, [this] { step(1); });
    connect(ui->photo, &PhotoView::stepped, this, &Viewer::step);
    connect(ui->info, &QPushButton::toggled, ui->details, &QWidget::setVisible);
    connect(ui->add, &QPushButton::clicked, this, [this] { emit albumWanted({m_id}); });
    connect(ui->remove, &QPushButton::clicked, this, &Viewer::removePhoto);
}

Viewer::~Viewer()
{
    delete ui;
}

void Viewer::setLibrary(Library *library)
{
    m_library = library;
    connect(ui->favorite, &QPushButton::clicked, library, [this] { m_library->toggleFavorite(m_id); });
    connect(ui->turn, &QPushButton::clicked, library, [this] { m_library->turn(m_id); });
    connect(ui->map, &QPushButton::clicked, library, [this] { m_library->openMap(m_id); });
    connect(ui->reveal, &QPushButton::clicked, library, [this] { m_library->reveal(m_id); });
    connect(ui->openWith, &QPushButton::clicked, library, [this] { m_library->openExternal(m_id); });
    connect(library, &Library::revisionChanged, this, &Viewer::refresh);
}

void Viewer::showPhoto(int id, bool details)
{
    m_id = id;
    ui->info->setChecked(details);
    ui->details->setVisible(details);
    refresh();
    setFocus();
}

void Viewer::refresh()
{
    if (m_id < 0)
        return;
    arm(false);
    const QVariantMap info = m_library->info(m_id);
    const QUrl url = m_library->url(m_id);
    ui->photo->setPhoto(url.isLocalFile() ? url.toLocalFile() : url.toString(), m_library->thumb(m_id), m_library->turns(m_id));
    ui->favorite->setIcon(QIcon(m_library->isFavorite(m_id) ? QStringLiteral(":/icons/heart-rose.svg") : QStringLiteral(":/icons/heart-white.svg")));
    ui->name->setText(info.value(QStringLiteral("name")).toString());
    ui->when->setText(info.value(QStringLiteral("taken")).toString());
    const int at = m_library->positionOf(m_id);
    ui->position->setText(tr("%1 of %2").arg(at + 1).arg(m_library->scopeCount()));
    ui->previous->setVisible(m_library->idAt(at - 1) >= 0);
    ui->next->setVisible(m_library->idAt(at + 1) >= 0);
    const std::pair<QLabel *, QLabel *> lines[] = {{ui->takenLabel, ui->taken}, {ui->cameraLabel, ui->camera}, {ui->exposureLabel, ui->exposure}, {ui->sizeLabel, ui->size},
                                                   {ui->placeLabel, ui->place}, {ui->albumsLabel, ui->albums}, {ui->fileLabel, ui->file}};
    for (const auto &[label, value] : lines) {
        const QString text = info.value(value->objectName()).toString();
        value->setText(text);
        label->setVisible(!text.isEmpty());
        value->setVisible(!text.isEmpty());
    }
    ui->map->setVisible(!ui->place->text().isEmpty());
    ui->reveal->setVisible(m_library->canReveal());
}

void Viewer::step(int by)
{
    const int next = m_library->idAt(m_library->positionOf(m_id) + by);
    if (next < 0)
        return;
    m_id = next;
    refresh();
}

void Viewer::arm(bool armed)
{
    m_armed = armed;
    ui->remove->setText(armed ? tr("Again") : QString());
    ui->remove->setProperty("danger", armed);
    ui->remove->setStyleSheet(armed ? QStringLiteral("background: #dc2626;") : QString());
}

void Viewer::removePhoto()
{
    if (!m_armed) {
        arm(true);
        return;
    }
    const int at = m_library->positionOf(m_id);
    m_library->trash({m_id});
    emit toast(tr("Moved to the trash"));
    m_id = m_library->idAt(qMin(at, m_library->scopeCount() - 1));
    if (m_id < 0)
        emit closed();
    else
        refresh();
}

void Viewer::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape: emit closed(); break;
    case Qt::Key_Right: step(1); break;
    case Qt::Key_Left: step(-1); break;
    case Qt::Key_F: m_library->toggleFavorite(m_id); break;
    case Qt::Key_I: ui->info->toggle(); break;
    default: QWidget::keyPressEvent(event);
    }
}

void Viewer::setWide(bool wide)
{
    ui->row->setDirection(wide ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    ui->details->setMinimumWidth(wide ? em(18) : 0);
    ui->details->setMaximumWidth(wide ? em(18) : QWIDGETSIZE_MAX);
    ui->row->setStretch(0, 3);
    ui->row->setStretch(1, wide ? 0 : 2);
}

void Viewer::paintEvent(QPaintEvent *) { QPainter(this).fillRect(rect(), Qt::black); }
