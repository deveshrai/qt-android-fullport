// The food database (per 100 g, typical GI), and barcode lookup with Open Food Facts.
#pragma once

#include <QAbstractTableModel>
#include <QStyledItemDelegate>
#include <QVariantMap>
#include <QWidget>

class Nutrition;
class QLabel;
class QLineEdit;
class QTableView;

class FoodModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    using QAbstractTableModel::QAbstractTableModel;
    void setFoods(const QVariantList &foods);
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(m_foods.size()); }
    int columnCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : 6; }
    QVariant data(const QModelIndex &index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

private:
    QVariantList m_foods;
};

class FoodDelegate : public QStyledItemDelegate // a food's other names under its name
{
    Q_OBJECT
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};

class FoodsPage : public QWidget
{
    Q_OBJECT
public:
    explicit FoodsPage(Nutrition *nutrition, QWidget *parent = nullptr);

private:
    void refresh();
    Nutrition *m_nutrition;
    FoodModel *m_model;
    QLineEdit *m_code, *m_search;
    QLabel *m_note, *m_food;
    QWidget *m_found;
    QVariantMap m_foundFood;
};
