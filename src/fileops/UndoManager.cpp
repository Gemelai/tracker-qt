#include "UndoManager.h"

UndoManager::UndoManager(QObject *parent) : QObject(parent) {}

void UndoManager::push(std::unique_ptr<UndoItem> item)
{
    m_undoStack.push_back(std::move(item));
    m_redoStack.clear();
    emit stateChanged();
}

bool UndoManager::canUndo() const { return !m_undoStack.empty(); }
bool UndoManager::canRedo() const { return !m_redoStack.empty(); }

QString UndoManager::undoDescription() const
{
    return m_undoStack.empty() ? QString() : m_undoStack.back()->description();
}

QString UndoManager::redoDescription() const
{
    return m_redoStack.empty() ? QString() : m_redoStack.back()->description();
}

void UndoManager::undo()
{
    if (m_undoStack.empty()) return;
    auto item = std::move(m_undoStack.back());
    m_undoStack.pop_back();
    item->undo();
    m_redoStack.push_back(std::move(item));
    emit stateChanged();
}

void UndoManager::redo()
{
    if (m_redoStack.empty()) return;
    auto item = std::move(m_redoStack.back());
    m_redoStack.pop_back();
    item->redo();
    m_undoStack.push_back(std::move(item));
    emit stateChanged();
}
