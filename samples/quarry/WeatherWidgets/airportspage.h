// Airports: METARs from aviationweather.gov, decoded, with the raw report and the TAF.
#pragma once

#include "kit.h"

#include <QHash>
#include <QJsonArray>

class QLineEdit;
class Service;

class AirportsPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit AirportsPage(Service *service, QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void load();
    void refresh();
    Service *m_service;
    QLineEdit *m_ids;
    QLabel *m_note;
    QVBoxLayout *m_reports;
    QJsonArray m_metars;
    QHash<QString, QString> m_tafs;
    bool m_loaded = false;
};
