// One message: who wrote it (with the model and its speed), then its blocks: text, code (with
// Copy and Save), tool calls and their results, or what went wrong.
#pragma once

#include <QVariantList>
#include <QWidget>

class Avatar;
class ElideLabel;
class QLabel;
class QVBoxLayout;

class MessageView : public QWidget
{
    Q_OBJECT

public:
    explicit MessageView(QWidget *parent = nullptr);
    // While an answer is being written only its last block's text changes: that's all it touches then.
    void setMessage(bool mine, const QString &who, const QString &meta, const QVariantList &blocks, bool streaming);

signals:
    void copied(const QString &code);
    void saved(const QString &code, const QString &language);

private:
    QWidget *makeBlock(const QVariantMap &block);
    Avatar *m_avatar;
    QLabel *m_who, *m_waiting;
    ElideLabel *m_meta;
    QVBoxLayout *m_column;
    QList<QWidget *> m_blocks;
    QVariantList m_shown;
};
