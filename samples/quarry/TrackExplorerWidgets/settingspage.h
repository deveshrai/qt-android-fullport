// Kilometers or miles, the maximum heart rate (for the zones), map tiles on or off.
#pragma once

#include <QWidget>

class Library;

namespace Ui {
class SettingsPage;
}

class SettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);
    ~SettingsPage() override;
    void setLibrary(Library *library);

private:
    Ui::SettingsPage *ui;
};
