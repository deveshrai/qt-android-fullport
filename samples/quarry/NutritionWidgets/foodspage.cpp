#include "foodspage.h"

#include "kit.h"
#include "nutrition.h"

#include <QHeaderView>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>

using kit::em;

static const char *const kColumns[] = {"name", "kcal", "protein", "carbs", "fat", "gi"};

void FoodModel::setFoods(const QVariantList &foods)
{
    beginResetModel();
    m_foods = foods;
    endResetModel();
}

QVariant FoodModel::data(const QModelIndex &index, int role) const
{
    const QVariantMap food = m_foods.at(index.row()).toMap();
    if (role == Qt::ToolTipRole && index.column() == 0)
        return food.value(QStringLiteral("aliases"));
    if (role == Qt::TextAlignmentRole)
        return int(index.column() ? Qt::AlignRight | Qt::AlignVCenter : Qt::AlignLeft | Qt::AlignVCenter);
    if (role != Qt::DisplayRole)
        return {};
    const QVariant v = food.value(QLatin1String(kColumns[index.column()]));
    if (index.column() == 1)
        return qRound(v.toDouble());
    if (index.column() == 5)
        return v.toDouble() > 0 ? QString::number(qRound(v.toDouble())) : QStringLiteral("–");
    return v;
}

QVariant FoodModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal)
        return {};
    if (role == Qt::TextAlignmentRole)
        return int(section ? Qt::AlignRight | Qt::AlignVCenter : Qt::AlignLeft | Qt::AlignVCenter);
    if (role == Qt::DisplayRole)
        return QStringList{tr("Per 100 g"), tr("kcal"), tr("P"), tr("C"), tr("F"), tr("GI")}.at(section);
    return {};
}

void FoodDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    p->fillRect(option.rect, index.row() % 2 ? kit::colors().base : kit::colors().alternate);
    const QRect r = option.rect.adjusted(em(0.5), em(0.15), 0, -em(0.15));
    const QString names = index.data(Qt::ToolTipRole).toString();
    p->setFont(kit::font(1));
    p->setPen(kit::colors().ink);
    p->drawText(r, (names.isEmpty() ? Qt::AlignVCenter : Qt::AlignTop) | Qt::AlignLeft, p->fontMetrics().elidedText(index.data().toString(), Qt::ElideRight, r.width()));
    p->setFont(kit::font(0.8));
    p->setPen(kit::colors().muted);
    p->drawText(r, Qt::AlignBottom | Qt::AlignLeft, p->fontMetrics().elidedText(names, Qt::ElideRight, r.width()));
}

FoodsPage::FoodsPage(Nutrition *nutrition, QWidget *parent)
    : QWidget(parent), m_nutrition(nutrition), m_model(new FoodModel(this))
{
    const kit::Colors &c = kit::colors();
    auto col = new QVBoxLayout(this);
    col->setContentsMargins(em(), em(), em(), em());
    col->setSpacing(em(0.7));
    col->addWidget(kit::label(tr("Foods"), {}, 1.8, QFont::Bold));

    auto barcode = new Card(tr("Barcode"));
    auto row = new QHBoxLayout;
    m_code = new QLineEdit;
    m_code->setPlaceholderText(tr("The digits under the barcode"));
    m_code->setInputMethodHints(Qt::ImhDigitsOnly);
    auto look = new QPushButton(tr("Look up"));
    row->addWidget(m_code, 1);
    row->addWidget(look);
    barcode->body()->addLayout(row);
    m_note = kit::wrapped({}, QColor(0xb4, 0x53, 0x09));
    m_note->hide();
    barcode->body()->addWidget(m_note);
    m_found = new QWidget;
    auto found = new QHBoxLayout(m_found);
    found->setContentsMargins(0, 0, 0, 0);
    m_food = kit::wrapped();
    auto add = new QPushButton(tr("Add to foods"));
    kit::setPrimary(add);
    found->addWidget(m_food, 1);
    found->addWidget(add);
    m_found->hide();
    barcode->body()->addWidget(m_found);
    barcode->body()->addWidget(kit::wrapped(tr("Data: Open Food Facts, under the Open Database License."), c.muted, 0.9));
    col->addWidget(barcode);

    m_search = new QLineEdit;
    m_search->setClearButtonEnabled(true);
    col->addWidget(m_search);
    auto table = new QTableView;
    table->setModel(m_model);
    table->setItemDelegateForColumn(0, new FoodDelegate(table));
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setFrameShape(QFrame::NoFrame);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(em(2.5));
    table->setStyleSheet(QStringLiteral("QTableView { background: %1; alternate-background-color: %2; }"
                                        "QHeaderView, QHeaderView::section { background: %1; color: %3; border: none; padding: %4px; }")
                             .arg(c.alternate.name(), c.base.name(), c.muted.name()).arg(em(0.3)));
    table->horizontalHeader()->setMinimumSectionSize(em(2));
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int i = 1; i < 6; ++i)
        table->setColumnWidth(i, em(i == 5 ? 2.4 : 2.9));
    table->horizontalHeader()->setFixedHeight(em(2));
    table->horizontalHeader()->setSectionsClickable(false);
    kit::fingerScroll(table);
    col->addWidget(table, 1);

    connect(m_search, &QLineEdit::textChanged, this, &FoodsPage::refresh);
    connect(nutrition, &Nutrition::changed, this, &FoodsPage::refresh);
    connect(look, &QPushButton::clicked, this, [this] { m_nutrition->lookUpBarcode(m_code->text()); });
    connect(m_code, &QLineEdit::returnPressed, look, &QPushButton::click);
    connect(nutrition, &Nutrition::barcodeFailed, this, [this](const QString &message) {
        m_note->setText(message);
        m_note->show();
        m_found->hide();
    });
    connect(nutrition, &Nutrition::barcodeFound, this, [this](const QVariantMap &food) {
        m_foundFood = food;
        const QVariantMap n = food.value(QStringLiteral("per100")).toMap();
        auto one = [&n](const char *key) { return QString::number(n.value(QLatin1String(key)).toDouble(), 'f', 1); };
        m_food->setText(tr("%1: %2 kcal, P %3 g, C %4 g, F %5 g per 100 g").arg(food.value(QStringLiteral("name")).toString())
                            .arg(qRound(n.value(QStringLiteral("kcal")).toDouble())).arg(one("protein"), one("carbs"), one("fat")));
        m_note->hide();
        m_found->show();
    });
    connect(add, &QPushButton::clicked, this, [this] {
        m_nutrition->addFood(m_foundFood);
        m_note->setText(tr("Added %1.").arg(m_foundFood.value(QStringLiteral("name")).toString()));
        m_note->show();
        m_found->hide();
        m_code->clear();
    });
    refresh();
}

void FoodsPage::refresh()
{
    const QVariantList foods = m_nutrition->foods(m_search->text());
    m_model->setFoods(foods);
    if (m_search->text().isEmpty())
        m_search->setPlaceholderText(tr("Search %1 foods…").arg(foods.size()));
}
