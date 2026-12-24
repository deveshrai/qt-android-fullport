#include "settingspage.h"
#include "ui_settingspage.h"

#include "kit.h"
#include "library.h"

using kit::em;

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::SettingsPage)
{
    ui->setupUi(this);
    setMaximumWidth(em(40));
    ui->column->setContentsMargins(em(), em(), em(), em());
    ui->column->setSpacing(em());
    ui->form->setHorizontalSpacing(em(1.5));
    ui->form->setVerticalSpacing(em());
    ui->form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    ui->title->setFont(kit::font(1.7, QFont::Bold));
    kit::setInk(ui->about, kit::colors().muted);
}

SettingsPage::~SettingsPage()
{
    delete ui;
}

void SettingsPage::setLibrary(Library *library)
{
    (library->miles() ? ui->miles : ui->kilometers)->setChecked(true);
    ui->maxHr->setValue(library->maxHr());
    ui->tiles->setChecked(library->tiles());
    connect(ui->miles, &QRadioButton::toggled, library, &Library::setMiles);
    connect(ui->maxHr, &QSpinBox::valueChanged, library, &Library::setMaxHr);
    connect(ui->tiles, &Switch::toggled, library, &Library::setTiles);
}
