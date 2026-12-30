/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "taskboardview.h"

#include <KLocalizedString>

#include <QContextMenuEvent>
#include <QDropEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QMenu>
#include <QMimeData>
#include <QSignalBlocker>
#include <QTimeZone>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto cardMimeType = "application/x-opusmc-task-card"_L1;
constexpr int IdRole = Qt::UserRole + 1;
}

/** One column's cards; a card dropped here from another column asks to be moved. */
class TaskBoardView::ColumnList : public QListWidget
{
public:
    ColumnList(QString key, std::function<void(const QString &, const QString &, const QString &)> dropped, QWidget *parent)
        : QListWidget(parent)
        , mKey(std::move(key))
        , mDropped(std::move(dropped))
    {
        setDragEnabled(true);
        setAcceptDrops(true);
        setDropIndicatorShown(false);
        setDragDropMode(QAbstractItemView::DragDrop);
        // The card stays put until the task changes and the board is filled again.
        setDefaultDropAction(Qt::CopyAction);
        setSelectionMode(QAbstractItemView::SingleSelection);
        setWordWrap(true);
        setSpacing(2);
        setContextMenuPolicy(Qt::CustomContextMenu);
    }

    [[nodiscard]] const QString &key() const
    {
        return mKey;
    }

protected:
    [[nodiscard]] QStringList mimeTypes() const override
    {
        return {cardMimeType};
    }

    [[nodiscard]] QMimeData *mimeData(const QList<QListWidgetItem *> &items) const override
    {
        if (items.isEmpty()) {
            return nullptr;
        }
        auto data = new QMimeData;
        data->setData(cardMimeType, (items.constFirst()->data(IdRole).toString() + u'\n' + mKey).toUtf8());
        return data;
    }

    void dragEnterEvent(QDragEnterEvent *event) override
    {
        if (event->mimeData()->hasFormat(cardMimeType)) {
            event->setDropAction(Qt::CopyAction);
            event->accept();
        } else {
            event->ignore();
        }
    }

    void dragMoveEvent(QDragMoveEvent *event) override
    {
        if (event->mimeData()->hasFormat(cardMimeType)) {
            event->setDropAction(Qt::CopyAction);
            event->accept();
        } else {
            event->ignore();
        }
    }

    void dropEvent(QDropEvent *event) override
    {
        const QStringList parts = QString::fromUtf8(event->mimeData()->data(cardMimeType)).split(u'\n');
        if (parts.size() != 2) {
            event->ignore();
            return;
        }
        event->setDropAction(Qt::CopyAction);
        event->accept();
        if (parts.at(1) != mKey) {
            mDropped(parts.at(0), parts.at(1), mKey);
        }
    }

private:
    const QString mKey;
    const std::function<void(const QString &, const QString &, const QString &)> mDropped;
};

TaskBoardView::TaskBoardView(QWidget *parent)
    : QScrollArea(parent)
    , mBoard(new QWidget(this))
    , mLayout(new QHBoxLayout(mBoard))
{
    setObjectName(u"taskBoard"_s);
    setAccessibleName(i18nc("@info:whatsthis", "Tasks as a board"));
    setWidgetResizable(true);
    setFrameShape(QFrame::NoFrame);
    mLayout->setContentsMargins({});
    setWidget(mBoard);
}

TaskBoardView::~TaskBoardView() = default;

void TaskBoardView::setColumns(const QList<TaskBoard::Column> &columns, const Writable &writable)
{
    const KCalendarCore::Todo::Ptr kept = currentTodo();
    const QString keptList = mCurrentList ? static_cast<ColumnList *>(mCurrentList)->key() : QString();
    mCurrentList = nullptr;
    qDeleteAll(mBoard->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly));
    mLists.clear();
    mTodos.clear();
    mColumns = columns;

    const auto dropped = [this](const QString &id, const QString &from, const QString &to) {
        if (const KCalendarCore::Todo::Ptr todo = mTodos.value(id)) {
            Q_EMIT moveRequested(todo, from, to);
        }
    };
    QListWidgetItem *keptItem = nullptr;
    ColumnList *keptIn = nullptr;
    for (const TaskBoard::Column &column : columns) {
        auto box = new QWidget(mBoard);
        auto boxLayout = new QVBoxLayout(box);
        boxLayout->setContentsMargins({});
        auto title = new QLabel(i18nc("@title:column %1 is a column, %2 how many tasks it has", "%1 (%2)", column.title, column.todos.size()), box);
        QFont font = title->font();
        font.setBold(true);
        title->setFont(font);
        auto list = new ColumnList(column.key, dropped, box);
        list->setAccessibleName(column.title);
        title->setBuddy(list);
        list->setMinimumWidth(fontMetrics().averageCharWidth() * 24);
        for (const KCalendarCore::Todo::Ptr &todo : column.todos) {
            const QString id = todo->instanceIdentifier();
            mTodos.insert(id, todo);
            QString text = todo->summary().isEmpty() ? i18nc("@item a task without a title", "(No title)") : todo->summary();
            if (todo->hasDueDate()) {
                const QDateTime local = todo->dtDue().toTimeZone(QTimeZone::systemTimeZone());
                const QString due = todo->allDay() ? QLocale().toString(todo->dtDue().date(), QLocale::ShortFormat)
                                                   : i18nc("@item due date and time",
                                                           "%1, %2",
                                                           QLocale().toString(local.date(), QLocale::ShortFormat),
                                                           QLocale().toString(local.time(), QLocale::ShortFormat));
                text += u'\n' + i18nc("@item %1 is a date, or a date and time", "Due %1", due);
            }
            auto item = new QListWidgetItem(text, list);
            item->setData(IdRole, id);
            if (todo->isCompleted()) {
                QFont struck = item->font();
                struck.setStrikeOut(true);
                item->setFont(struck);
            }
            if (writable && !writable(todo)) {
                item->setFlags(item->flags() & ~Qt::ItemIsDragEnabled);
                item->setToolTip(i18nc("@info:tooltip", "In a read-only list; it cannot be moved."));
            }
            if (kept && id == kept->instanceIdentifier() && (!keptItem || column.key == keptList)) {
                keptItem = item;
                keptIn = list;
            }
        }
        connect(list, &QListWidget::currentItemChanged, this, [this, list](QListWidgetItem *current) {
            if (current) {
                choose(list, current);
            }
        });
        connect(list, &QListWidget::itemActivated, this, [this](QListWidgetItem *item) {
            if (const KCalendarCore::Todo::Ptr todo = todoOf(item)) {
                Q_EMIT todoActivated(todo);
            }
        });
        connect(list, &QWidget::customContextMenuRequested, this, [this, list](const QPoint &position) {
            showMenu(list, position);
        });
        boxLayout->addWidget(title);
        boxLayout->addWidget(list, 1);
        mLayout->addWidget(box);
        mLists.append(list);
    }
    if (!mLists.isEmpty()) {
        setFocusProxy(mLists.constFirst());
    }
    if (keptItem) {
        const QSignalBlocker blocker(keptIn);
        keptIn->setCurrentItem(keptItem);
        mCurrentList = keptIn;
    }
    Q_EMIT currentTodoChanged(currentTodo());
}

KCalendarCore::Todo::Ptr TaskBoardView::currentTodo() const
{
    return mCurrentList ? todoOf(mCurrentList->currentItem()) : KCalendarCore::Todo::Ptr();
}

KCalendarCore::Todo::Ptr TaskBoardView::todoOf(const QListWidgetItem *item) const
{
    return item ? mTodos.value(item->data(IdRole).toString()) : KCalendarCore::Todo::Ptr();
}

void TaskBoardView::choose(QListWidget *list, QListWidgetItem *item)
{
    // One card is chosen on the whole board.
    for (ColumnList *other : std::as_const(mLists)) {
        if (other != list) {
            const QSignalBlocker blocker(other);
            other->clearSelection();
            other->setCurrentItem(nullptr);
        }
    }
    mCurrentList = list;
    Q_EMIT currentTodoChanged(todoOf(item));
}

void TaskBoardView::showMenu(ColumnList *list, const QPoint &position)
{
    QListWidgetItem *item = list->itemAt(position);
    if (!item) {
        item = list->currentItem();
    }
    const KCalendarCore::Todo::Ptr todo = todoOf(item);
    if (!todo) {
        return;
    }
    QMenu menu(this);
    QMenu *moveTo = menu.addMenu(i18nc("@title:menu", "Move To"));
    moveTo->setEnabled(item->flags() & Qt::ItemIsDragEnabled);
    for (const TaskBoard::Column &column : std::as_const(mColumns)) {
        if (column.key == list->key()) {
            continue;
        }
        const QString from = list->key();
        const QString to = column.key;
        moveTo->addAction(column.title, this, [this, todo, from, to]() {
            Q_EMIT moveRequested(todo, from, to);
        });
    }
    menu.addAction(QIcon::fromTheme(u"document-edit-symbolic"_s), i18nc("@action:inmenu", "Edit…"), this, [this, todo]() {
        Q_EMIT todoActivated(todo);
    });
    const QRect rect = list->visualItemRect(item);
    menu.exec(list->viewport()->mapToGlobal(list->itemAt(position) ? position : rect.bottomLeft()));
}
} // namespace KMail

#include "moc_taskboardview.cpp"
