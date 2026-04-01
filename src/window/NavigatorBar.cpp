#include "NavigatorBar.h"
#include <QLineEdit>
#include <QHBoxLayout>
#include <QDir>
#include <QCompleter>
#include <QFileSystemModel>

NavigatorBar::NavigatorBar(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_pathEdit = new QLineEdit(this);
    m_pathEdit->setClearButtonEnabled(true);
    m_pathEdit->setPlaceholderText("Enter path...");
    layout->addWidget(m_pathEdit);

    // Directory completer
    auto *fsModel = new QFileSystemModel(this);
    fsModel->setRootPath("/");
    fsModel->setFilter(QDir::Dirs | QDir::NoDotAndDotDot);
    auto *completer = new QCompleter(fsModel, this);
    completer->setCompletionMode(QCompleter::PopupCompletion);
    m_pathEdit->setCompleter(completer);

    connect(m_pathEdit, &QLineEdit::returnPressed, this, &NavigatorBar::onReturnPressed);
}

void NavigatorBar::setPath(const QString &path)
{
    m_pathEdit->setText(path);
}

QString NavigatorBar::path() const
{
    return m_pathEdit->text();
}

void NavigatorBar::onReturnPressed()
{
    QString path = m_pathEdit->text().trimmed();
    if (path.startsWith("~"))
        path = QDir::homePath() + path.mid(1);

    QDir dir(path);
    if (dir.exists())
        emit pathActivated(dir.absolutePath());
}
