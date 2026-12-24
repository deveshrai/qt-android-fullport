// The window: a navigation rail on a wide screen, a bar along the bottom on a phone; the
// connection, always in view; a toast when an alert starts.
#pragma once

#include "kit.h"

class ExplorerPage;
class Hub;

class Window : public Shell
{
    Q_OBJECT
public:
    explicit Window(Hub *hub, QWidget *parent = nullptr);

protected:
    bool goBack() override;

private:
    ExplorerPage *m_explorer;
};
