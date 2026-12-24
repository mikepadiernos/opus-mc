/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "accentselectionstyle.h"

#include "plasmaaccent.h"
#include "stylechain.h"

#include <KColorUtils>
#include <KConfig>
#include <KConfigGroup>

#include <QAbstractItemView>
#include <QApplication>
#include <QFileInfo>
#include <QPainter>
#include <QPointer>
#include <QStyleOption>

using namespace Qt::Literals::StringLiterals;
using namespace KMail;

namespace
{
/** Set on lists whose selected rows may be in the accent. */
constexpr auto markProperty = "opusmc_accentSelection";
/** Set while a list has the accent in its palette. */
constexpr auto paletteProperty = "opusmc_accentSelectionPalette";

bool &enabledFlag()
{
    static bool enabled = false;
    return enabled;
}

QList<QPointer<QAbstractItemView>> &markedViews()
{
    static QList<QPointer<QAbstractItemView>> views;
    return views;
}

QPalette::ColorGroup colorGroup(const QStyleOption *option)
{
    if (!(option->state & QStyle::State_Enabled)) {
        return QPalette::Disabled;
    }
    return (option->state & QStyle::State_Active) ? QPalette::Active : QPalette::Inactive;
}

/** Gives @p view the accent and readable selected text, or takes them away; only when they change, since messagelib reloads its list on a new palette. */
void updatePalette(QAbstractItemView *view)
{
    const bool hasAccent = view->property(paletteProperty).toBool();
    if (!enabledFlag()) {
        if (hasAccent) {
            view->setProperty(paletteProperty, false);
            // Nothing set on the list: it follows the application again.
            view->setPalette(QPalette());
        }
        return;
    }
    const QColor accent = AccentSelectionStyle::currentAccent();
    const QColor text = AccentSelectionStyle::textOn(accent);
    const QPalette current = view->palette();
    bool same = hasAccent;
    for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive}) {
        same = same && current.color(group, QPalette::Highlight) == accent && current.color(group, QPalette::HighlightedText) == text;
    }
    if (same) {
        return;
    }
    // Only these roles are set on the list; the rest follow the application.
    QPalette palette;
    for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive}) {
        // The same when the window is not focused: every selected row is in the accent.
        palette.setColor(group, QPalette::Highlight, accent);
        palette.setColor(group, QPalette::HighlightedText, text);
    }
    view->setProperty(paletteProperty, true);
    view->setPalette(palette);
}

/** Follows scheme and accent changes, which reach a marked list as a palette change. */
class PaletteKeeper : public QObject
{
public:
    using QObject::QObject;

    static PaletteKeeper *instance()
    {
        static QPointer<PaletteKeeper> keeper;
        if (!keeper) {
            keeper = new PaletteKeeper(qApp);
        }
        return keeper;
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::PaletteChange) {
            // Once the change has settled; a palette set here would be changed again.
            QPointer<QAbstractItemView> view = qobject_cast<QAbstractItemView *>(watched);
            QMetaObject::invokeMethod(
                this,
                [view]() {
                    if (view) {
                        updatePalette(view);
                    }
                },
                Qt::QueuedConnection);
        }
        return false;
    }
};
}

AccentSelectionStyle::AccentSelectionStyle(QStyle *base)
    : QProxyStyle(base)
{
}

void AccentSelectionStyle::apply(bool enabled)
{
    enabledFlag() = enabled;
    if (enabled && !StyleChain::find<AccentSelectionStyle>(QApplication::style())) {
        // QProxyStyle takes the application style over, so QApplication does not delete it.
        QApplication::setStyle(new AccentSelectionStyle(QApplication::style()));
    }
    auto &views = markedViews();
    views.removeAll(nullptr);
    for (const QPointer<QAbstractItemView> &view : std::as_const(views)) {
        updatePalette(view);
        view->viewport()->update();
    }
}

bool AccentSelectionStyle::isEnabled()
{
    return enabledFlag();
}

void AccentSelectionStyle::mark(QAbstractItemView *view)
{
    if (!view || view->property(markProperty).toBool()) {
        return;
    }
    view->setProperty(markProperty, true);
    view->installEventFilter(PaletteKeeper::instance());
    markedViews().append(view);
    updatePalette(view);
}

bool AccentSelectionStyle::showsAccent(const QWidget *widget)
{
    return enabledFlag() && widget && widget->property(paletteProperty).toBool();
}

QColor AccentSelectionStyle::accentColor(const QString &schemePath, const KConfigBase &globals, const QPalette &palette)
{
    // A scheme chosen for the app: its focus color, which is the Plasma accent when the app keeps it (#430).
    if (!schemePath.isEmpty() && QFileInfo::exists(schemePath)) {
        const KConfig scheme(schemePath, KConfig::SimpleConfig);
        const QColor focus = scheme.group(u"Colors:View"_s).readEntry("DecorationFocus", QColor());
        if (focus.isValid()) {
            return focus;
        }
    }
    // The desktop's scheme: the Plasma accent itself, not the selection blended from it.
    if (const QColor plasma = PlasmaAccent::accentColor(globals); plasma.isValid()) {
        return plasma;
    }
    return palette.color(QPalette::Active, QPalette::Accent);
}

QColor AccentSelectionStyle::currentAccent()
{
    const KConfig globals(u"kdeglobals"_s);
    return accentColor(qApp->property("KDE_COLOR_SCHEME_PATH").toString(), globals, QGuiApplication::palette());
}

QColor AccentSelectionStyle::textOn(const QColor &background)
{
    return KColorUtils::contrastRatio(background, Qt::black) >= KColorUtils::contrastRatio(background, Qt::white) ? QColor(Qt::black) : QColor(Qt::white);
}

void AccentSelectionStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const bool selected = option->state & State_Selected;
    if (selected && showsAccent(widget)) {
        const QPalette::ColorGroup group = colorGroup(option);
        // A row drawn as selected in a color of its own, such as a group header, keeps the style's look.
        const QColor accent = widget->palette().color(group, QPalette::Highlight);
        switch (element) {
        case PE_PanelItemViewItem:
        case PE_PanelItemViewRow:
            // Solid and square, over the stripe, a tag color, or hover; the row reaches into the thread indentation too.
            if (option->palette.color(group, QPalette::Highlight) == accent) {
                painter->fillRect(option->rect, accent);
                return;
            }
            break;
        case PE_IndicatorBranch: {
            // Branch arrows and lines in the selected text color; hover would draw them in the accent itself.
            QStyleOption branch(*option);
            branch.state &= ~State_MouseOver;
            const QColor text = widget->palette().color(group, QPalette::HighlightedText);
            for (const QPalette::ColorRole role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText}) {
                branch.palette.setColor(group, role, text);
            }
            branch.palette.setColor(group, QPalette::Base, accent);
            QProxyStyle::drawPrimitive(element, &branch, painter, widget);
            return;
        }
        default:
            break;
        }
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

#include "moc_accentselectionstyle.cpp"
