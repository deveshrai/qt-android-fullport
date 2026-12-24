#include "settingslider.h"

#include "kit.h"

#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QSignalBlocker>
#include <QSlider>

using kit::em;

SettingSlider::SettingSlider(QWidget *parent)
    : QWidget(parent)
    , m_label(new ElideLabel)
    , m_unit(kit::label({}, kit::colors().muted, 0.85))
    , m_number(new QDoubleSpinBox)
    , m_slider(new QSlider(Qt::Horizontal))
{
    m_number->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_number->setAlignment(Qt::AlignRight);
    m_number->setFixedWidth(em(4.2));
    m_number->setKeyboardTracking(false); // not at every digit
    m_unit->hide();
    m_slider->setFocusPolicy(Qt::TabFocus);
    m_slider->setMinimumHeight(em(1.8)); // for a finger
    auto grid = new QGridLayout(this);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(em(0.3));
    grid->setColumnStretch(0, 1);
    grid->addWidget(m_label, 0, 0);
    grid->addWidget(m_number, 0, 1);
    grid->addWidget(m_unit, 0, 2);
    grid->addWidget(m_slider, 1, 0, 1, 3);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    connect(m_slider, &QSlider::valueChanged, this, [this](int position) { m_number->setValue(minimum() + position * step()); });
    connect(m_number, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        {
            const QSignalBlocker quiet(m_slider);
            m_slider->setValue(qRound((value - minimum()) / step()));
        }
        emit valueChanged(value);
    });
    setStep(1);
}

QString SettingSlider::label() const { return m_label->text(); }

void SettingSlider::setLabel(const QString &label)
{
    m_label->setText(label);
    m_slider->setAccessibleName(label);
    m_number->setAccessibleName(label);
}

QString SettingSlider::unit() const { return m_unit->text(); }

void SettingSlider::setUnit(const QString &unit)
{
    m_unit->setText(unit);
    m_unit->setVisible(!unit.isEmpty());
}

double SettingSlider::minimum() const { return m_number->minimum(); }

void SettingSlider::setMinimum(double minimum)
{
    m_number->setMinimum(minimum);
    fitSlider();
}

double SettingSlider::maximum() const { return m_number->maximum(); }

void SettingSlider::setMaximum(double maximum)
{
    m_number->setMaximum(maximum);
    fitSlider();
}

double SettingSlider::step() const { return m_number->singleStep(); }

void SettingSlider::setStep(double step)
{
    m_number->setSingleStep(step);
    m_number->setDecimals(step >= 1 ? 0 : step >= 0.1 ? 1 : 2);
    fitSlider();
}

double SettingSlider::value() const { return m_number->value(); }

void SettingSlider::setValue(double value) { m_number->setValue(value); }

void SettingSlider::fitSlider()
{
    const QSignalBlocker quiet(m_slider);
    m_slider->setRange(0, qRound((maximum() - minimum()) / step()));
    m_slider->setPageStep(qMax(1, m_slider->maximum() / 10));
    m_slider->setValue(qRound((value() - minimum()) / step()));
}
