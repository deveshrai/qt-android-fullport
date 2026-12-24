#include "watchlist.h"

#include "kit.h"

#include <QPainter>

using kit::em;

WatchModel::WatchModel(QObject *parent)
    : QAbstractListModel(parent)
{
    for (const auto &[symbol, name] : {std::pair{"AAPL", "Apple"}, {"MSFT", "Microsoft"}, {"NVDA", "NVIDIA"}, {"GOOGL", "Alphabet"},
                                       {"AMZN", "Amazon"}, {"META", "Meta"}, {"TSLA", "Tesla"}, {"^GSPC", "S&P 500"}})
        m_items.append({QString::fromLatin1(symbol), QString::fromLatin1(name), {}});
}

QVariant WatchModel::data(const QModelIndex &index, int role) const
{
    const Item &item = m_items.at(index.row());
    switch (role) {
    case Qt::DisplayRole: return item.name;
    case SymbolRole: return item.symbol;
    case QuoteRole: return item.quote;
    default: return {};
    }
}

QModelIndex WatchModel::indexOf(const QString &symbol) const
{
    for (int i = 0; i < m_items.size(); ++i)
        if (m_items.at(i).symbol == symbol)
            return index(i);
    return {};
}

void WatchModel::setQuote(const QString &symbol, const QVariantMap &quote)
{
    const QModelIndex i = indexOf(symbol);
    if (!i.isValid())
        return;
    m_items[i.row()].quote = quote;
    emit dataChanged(i, i);
}

static QColor changeColor(const QVariantMap &quote) { return quote.value(QStringLiteral("change")).toDouble() >= 0 ? QColor(0x22, 0xc5, 0x5e) : QColor(0xf8, 0x71, 0x71); }

static QString percent(const QVariantMap &quote, int decimals)
{
    if (quote.isEmpty())
        return {};
    const double v = quote.value(QStringLiteral("changePercent")).toDouble();
    return (v >= 0 ? QStringLiteral("+") : QStringLiteral("−")) + QString::number(qAbs(v), 'f', decimals) + QLatin1Char('%');
}

QSize WatchRowDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const { return {em(8), em(3.1)}; }

void WatchRowDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QVariantMap quote = index.data(WatchModel::QuoteRole).toMap();
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    const QRect box = option.rect.adjusted(0, 0, 0, -em(0.15));
    if (option.state & (QStyle::State_Selected | QStyle::State_MouseOver)) {
        p->setPen(Qt::NoPen);
        p->setBrush(option.state & QStyle::State_Selected ? kit::colors().button : kit::colors().alternate);
        p->drawRoundedRect(box, em(0.5), em(0.5));
    }
    const QRect r = box.adjusted(em(0.6), em(0.3), -em(0.6), -em(0.3));
    p->setFont(kit::font(1));
    p->setPen(kit::colors().ink);
    const QString price = quote.isEmpty() ? QStringLiteral("–") : QString::number(quote.value(QStringLiteral("price")).toDouble(), 'f', 2);
    p->drawText(r, Qt::AlignRight | Qt::AlignTop, price);
    p->setFont(kit::font(1, QFont::Bold));
    p->drawText(r, Qt::AlignLeft | Qt::AlignTop, index.data(WatchModel::SymbolRole).toString());
    p->setFont(kit::font(0.88));
    const QString change = percent(quote, 2);
    const int changeWidth = p->fontMetrics().horizontalAdvance(change);
    p->setPen(kit::colors().muted);
    p->drawText(r, Qt::AlignLeft | Qt::AlignBottom, p->fontMetrics().elidedText(index.data().toString(), Qt::ElideRight, r.width() - changeWidth - em(0.5)));
    p->setPen(changeColor(quote));
    p->drawText(r, Qt::AlignRight | Qt::AlignBottom, change);
    p->restore();
}

static QString shortSymbol(const QModelIndex &index) { return index.data(WatchModel::SymbolRole).toString().remove(QLatin1Char('^')); }

QSize WatchChipDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &index) const
{
    const QString change = percent(index.data(WatchModel::QuoteRole).toMap(), 1);
    return {QFontMetrics(kit::font(1, QFont::Bold)).horizontalAdvance(shortSymbol(index)) + QFontMetrics(kit::font(1)).horizontalAdvance(change) + em(change.isEmpty() ? 1.6 : 2.0), em(2.2)};
}

void WatchChipDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QVariantMap quote = index.data(WatchModel::QuoteRole).toMap();
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    const QRect box = option.rect.adjusted(0, 0, -em(0.3), 0);
    p->setPen(Qt::NoPen);
    p->setBrush(option.state & QStyle::State_Selected ? QColor(0x1e, 0x3a, 0x8a) : kit::colors().button);
    p->drawRoundedRect(box, box.height() / 2.0, box.height() / 2.0);
    const QRect r = box.adjusted(em(0.65), 0, -em(0.5), 0);
    p->setFont(kit::font(1, QFont::Bold));
    p->setPen(kit::colors().ink);
    p->drawText(r, Qt::AlignLeft | Qt::AlignVCenter, shortSymbol(index));
    p->setFont(kit::font(1));
    p->setPen(changeColor(quote));
    p->drawText(r, Qt::AlignRight | Qt::AlignVCenter, percent(quote, 1));
    p->restore();
}
