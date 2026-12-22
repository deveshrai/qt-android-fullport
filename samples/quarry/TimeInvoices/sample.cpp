// Sample data to explore the app with: three clients, their projects, three months of time,
// and invoices in every state. Settings › Delete all data starts fresh.
#include "store.h"

#include <QSqlDatabase>

#include <algorithm>
#include <iterator>

namespace Store {

void loadSample(const QDate &today)
{
    struct C { const char *name, *contact, *email, *address, *currency; qint64 rate; int terms, tax; };
    const C cs[] = {
        {"Northwind Traders", "Dana Reyes", "accounts@northwind.example", "12 Harbour Street\nSeattle, WA 98101", "USD", 9500, 14, 0},
        {"Acme Co", "Lee Park", "billing@acme.example", "200 Market St\nSan Francisco, CA 94105", "USD", 12000, 30, 850},
        {"Globex GmbH", "Jonas Weber", "buchhaltung@globex.example", "Friedrichstraße 12\n10117 Berlin", "EUR", 8500, 14, 1900},
    };
    struct P { int client; const char *name; qint64 rate; int budget; };
    const P ps[] = {{0, "Website redesign", -1, 40 * 60}, {0, "Maintenance", 8000, 0}, {1, "Brand refresh", -1, 30 * 60},
                    {2, "Shop app", -1, 120 * 60}, {2, "Workshops", 11000, 0}};
    const char *notes[] = {"Homepage layout", "Design review call", "Logo concepts", "Checkout flow", "Bug fixes",
                           "Content migration", "Accessibility pass", "Planning", "API integration", "Style guide",
                           "Prototype", "Client feedback", "Performance work", "Workshop prep"};

    if (setting(QStringLiteral("business_name")).isEmpty()) {
        setSetting(QStringLiteral("business_name"), QStringLiteral("Studio Example"));
        setSetting(QStringLiteral("business_address"), QStringLiteral("1 Example Lane\nPortland, OR 97201"));
        setSetting(QStringLiteral("business_email"), QStringLiteral("hello@studio.example"));
    }

    QList<Client> clientList;
    int i = 0;
    for (const C &c : cs) {
        Client x;
        x.name = QString::fromUtf8(c.name);
        x.contact = QString::fromUtf8(c.contact);
        x.email = QString::fromUtf8(c.email);
        x.address = QString::fromUtf8(c.address);
        x.currency = QString::fromUtf8(c.currency);
        x.rate = c.rate;
        x.terms = c.terms;
        x.tax = c.tax;
        x.color = colors.at((i++ * 3 + 1) % colors.size());
        x.id = saveClient(x);
        clientList << x;
    }
    QList<qint64> projectIds;
    i = 0;
    for (const P &p : ps) {
        Project x;
        x.clientId = clientList.at(p.client).id;
        x.name = QString::fromUtf8(p.name);
        x.color = colors.at(i++ % colors.size());
        x.rate = p.rate;
        x.budget = p.budget;
        projectIds << saveProject(x);
    }

    // Weekdays of the last three months, two or three entries a day (seeded: the same each time).
    quint64 seed = 7;
    auto next = [&seed](quint64 n) {
        seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
        return int((seed >> 33) % n);
    };
    QSqlDatabase::database().transaction();
    for (QDate d = today.addDays(-95); d <= today; d = d.addDays(1)) {
        if (d.dayOfWeek() >= 6)
            continue;
        const int n = 2 + next(2);
        for (int k = 0; k < n; ++k) {
            Entry e;
            e.projectId = projectIds.at(next(projectIds.size()));
            e.day = d;
            e.minutes = 30 + 15 * next(12);
            e.note = QString::fromUtf8(notes[next(std::size(notes))]);
            e.billable = next(10) != 0;
            saveEntry(e);
        }
    }
    QSqlDatabase::database().commit();

    // Invoices for the three months before this one: paid, then sent (one of them overdue).
    const QDate firstThis(today.year(), today.month(), 1);
    for (int m = 3; m >= 1; --m) {
        const QDate from = firstThis.addMonths(-m), to = firstThis.addMonths(-m + 1).addDays(-1), issued = to.addDays(1);
        for (int ci = 0; ci < clientList.size(); ++ci) {
            const qint64 id = createInvoice(clientList.at(ci), from, to, issued);
            if (!id)
                continue;
            if (m > 1 || ci == 2)
                setStatus(id, QStringLiteral("paid"), std::min(issued.addDays(6 + ci * 3), today));
            else
                setStatus(id, QStringLiteral("sent"));
        }
    }
}

} // namespace Store
