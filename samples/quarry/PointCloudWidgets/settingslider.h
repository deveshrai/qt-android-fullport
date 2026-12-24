// A setting with its number: a label, a spin box to type in and a slider to drag. In a form
// it's a QWidget promoted to SettingSlider, with the properties below as dynamic ones.
#pragma once

#include <QWidget>

class ElideLabel;
class QDoubleSpinBox;
class QLabel;
class QSlider;

class SettingSlider : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString label READ label WRITE setLabel)
    Q_PROPERTY(QString unit READ unit WRITE setUnit)
    Q_PROPERTY(double minimum READ minimum WRITE setMinimum)
    Q_PROPERTY(double maximum READ maximum WRITE setMaximum)
    Q_PROPERTY(double step READ step WRITE setStep)
    Q_PROPERTY(double value READ value WRITE setValue NOTIFY valueChanged)

public:
    explicit SettingSlider(QWidget *parent = nullptr);
    QString label() const;
    void setLabel(const QString &label);
    QString unit() const;
    void setUnit(const QString &unit);
    double minimum() const;
    void setMinimum(double minimum);
    double maximum() const;
    void setMaximum(double maximum);
    double step() const;
    void setStep(double step); // the number shows as many decimals as the step has
    double value() const;
    void setValue(double value);

signals:
    void valueChanged(double value);

private:
    void fitSlider(); // its positions are whole steps from the minimum
    ElideLabel *m_label;
    QLabel *m_unit;
    QDoubleSpinBox *m_number;
    QSlider *m_slider;
};
