#pragma once

#include <QObject>
#include <QUrl>
#include <memory>
#include <vector>

struct UndoItem {
    virtual ~UndoItem() = default;
    virtual void undo() = 0;
    virtual void redo() = 0;
    virtual QString description() const = 0;
};

class UndoManager : public QObject {
    Q_OBJECT
public:
    explicit UndoManager(QObject *parent = nullptr);

    void push(std::unique_ptr<UndoItem> item);
    bool canUndo() const;
    bool canRedo() const;
    QString undoDescription() const;
    QString redoDescription() const;

public slots:
    void undo();
    void redo();

signals:
    void stateChanged();

private:
    std::vector<std::unique_ptr<UndoItem>> m_undoStack;
    std::vector<std::unique_ptr<UndoItem>> m_redoStack;
};
