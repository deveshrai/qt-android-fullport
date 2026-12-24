// Every topic the broker sends, live: message counts and how long ago. Pick one to see its
// last message (indented when it's JSON) and make a tile from it; publish to any topic.
#pragma once

#include <QAbstractListModel>
#include <QStyledItemDelegate>
#include <QVariantMap>
#include <QWidget>

class Hub;
class QCheckBox;
class QLabel;
class QLineEdit;
class QListView;
class QPlainTextEdit;
class QPushButton;
class QToolButton;

class TopicModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum { TopicRole = Qt::UserRole };
    using QAbstractListModel::QAbstractListModel;
    void setTopics(const QVariantList &topics);
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(m_topics.size()); }
    QVariant data(const QModelIndex &index, int role) const override;

private:
    QVariantList m_topics;
};

class TopicDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};

class ExplorerPage : public QWidget
{
    Q_OBJECT
public:
    explicit ExplorerPage(Hub *hub, QWidget *parent = nullptr);
    bool goBack(); // a phone: from a topic to the list

signals:
    void makeTile(const QVariantMap &tile);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void refresh();
    void select(const QString &topic);
    void place();

    Hub *m_hub;
    TopicModel *m_model;
    QString m_selected;
    bool m_narrow = false;
    QWidget *m_listPane, *m_topicPane;
    QLabel *m_title, *m_topic;
    QListView *m_list;
    QToolButton *m_back;
    QPlainTextEdit *m_payload;
    QPushButton *m_make, *m_publish;
    QLineEdit *m_pubTopic, *m_pubPayload;
    QCheckBox *m_retain;
};
