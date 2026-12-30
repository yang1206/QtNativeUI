#include "nlistviewselectmark_p.h"

#include <QAbstractItemView>
#include <QItemSelection>
#include <QItemSelectionModel>
#include <QListView>
#include <QPainter>
#include <QSet>
#include <QVariantAnimation>
#include <typeinfo>

#include <QEasingCurve>

#include <QtNativeUI/NListView.h>
#include <QtNativeUI/NTheme.h>
#include "nlistviewitemlayout_p.h"

namespace {

QModelIndexList selectedIndexesForViewport(const NListView* view, const QItemSelectionModel* selection, bool dragging) {
    // Subclasses can override indexAt/visualRect without Q_OBJECT, and a drag
    // ghost can outlive the reorder setting. Neither guarantees row order.
    if (typeid(*view) != typeid(NListView) || dragging || view->getReorderEnabled()
        || view->flow() != QListView::TopToBottom || view->isWrapping()
        || view->gridSize().isValid() || view->spacing() < 0)
        return selection->selectedIndexes();

    const QRect rect = view->viewport()->rect();
    // Probe at most one gap (two spacing margins), capped at 32 pixels.
    // Even one visible pixel of a narrow, off-centre row puts the next
    // row beyond this limit, so a miss still falls back to the full selection.
    const int limit = qMin(16, view->spacing()) * 2;
    const auto edgeRow = [&](int y, int step) {
        for (int offset = 0; offset <= limit && offset < rect.height(); ++offset) {
            const auto index = view->indexAt(QPoint(rect.center().x(), y + step * offset));
            if (index.isValid())
                return index;
        }
        return QModelIndex();
    };
    const auto first = edgeRow(rect.top(), 1);
    const auto last  = edgeRow(rect.bottom(), -1);
    const QItemSelectionRange visible(first, last);
    if (!visible.isValid())
        return selection->selectedIndexes();

    // Clip before expanding ranges. Qt still filters disabled and unselectable
    // indexes, and the actual viewport bounds include partially visible rows.
    QItemSelection clipped;
    for (const auto& range : selection->selection()) {
        if (range.parent() != visible.parent() || range.left() != first.column() || range.right() != first.column())
            return selection->selectedIndexes();
        if (range.intersects(visible))
            clipped.append(range.intersected(visible));
    }
    return clipped.indexes();
}

} // namespace

NListViewSelectMarkController::NListViewSelectMarkController(NListView* view, QObject* parent)
    : QObject(parent), m_view(view) {
    connect(&m_motion, &NSelectionIndicatorMotion::tick, this, [this]() { requestViewportUpdate(); });
}

NListViewSelectMarkController::~NListViewSelectMarkController() { clearMultiRevealAnimations(); }

void NListViewSelectMarkController::requestViewportUpdate() {
    if (m_view && m_view->viewport())
        m_view->viewport()->update();
}

bool NListViewSelectMarkController::usesRevealIndicators() const {
    if (!m_view || !m_view->getSelectionIndicatorVisible())
        return false;
    if (m_view->viewMode() == QListView::IconMode)
        return false;
    const auto mode = m_view->selectionMode();
    return mode == QAbstractItemView::MultiSelection || mode == QAbstractItemView::ExtendedSelection;
}

bool NListViewSelectMarkController::useMovingIndicator() const {
    if (!m_view || !m_view->getSelectionIndicatorVisible())
        return false;
    if (m_view->viewMode() == QListView::IconMode)
        return false;
    return m_view->selectionMode() == QAbstractItemView::SingleSelection;
}

QRectF NListViewSelectMarkController::markRectForIndex(const QModelIndex& index) const {
    if (!m_view || !index.isValid())
        return {};
    const QRect content = NListViewItemLayout::rowBackgroundRect(
        NListViewItemLayout::rowContentRect(m_view, index, m_view->indicatorItemRect(index)));
    if (content.isEmpty())
        return {};
    return NSelectionIndicator::markRectForItem(QRectF(content));
}

bool NListViewSelectMarkController::isEndpointUsable(const QModelIndex& index) const {
    if (!index.isValid() || index.model() != m_view->model())
        return false;
    return !markRectForIndex(index).isEmpty();
}

QModelIndex NListViewSelectMarkController::normalizedSelectedIndex() const {
    if (!m_view || !m_view->model())
        return {};
    const QItemSelectionModel* selection = m_view->selectionModel();
    if (!selection)
        return {};
    const QModelIndex current = m_view->currentIndex();
    if (current.isValid() && selection->isSelected(current))
        return current;
    // A shared selection can cover many rows even in SingleSelection mode.
    // Keep Qt's ordering when the first item is filtered out or ranges overlap.
    const auto ranges = selection->selection();
    if (ranges.size() == 1 && ranges.first().isValid()) {
        const QModelIndex first = ranges.first().topLeft();
        const auto flags = first.flags();
        if ((flags & Qt::ItemIsSelectable) && (flags & Qt::ItemIsEnabled))
            return first;
    }
    return selection->selectedIndexes().value(0);
}

NSelectionIndicatorMotion::Direction
NListViewSelectMarkController::classifyDirection(const QModelIndex& previous, const QModelIndex& current) const {
    if (!previous.isValid() || !current.isValid() || previous == current)
        return NSelectionIndicatorMotion::Direction::None;
    const QRectF previousRect = markRectForIndex(previous);
    const QRectF currentRect  = markRectForIndex(current);
    if (previousRect.isEmpty() || currentRect.isEmpty())
        return NSelectionIndicatorMotion::Direction::None;
    if (m_view->flow() == QListView::LeftToRight)
        return NSelectionIndicatorMotion::Direction::None;
    if (!qFuzzyCompare(previousRect.center().y() + 1.0, currentRect.center().y() + 1.0)) {
        return currentRect.center().y() > previousRect.center().y() ? NSelectionIndicatorMotion::Direction::Down
                                                                    : NSelectionIndicatorMotion::Direction::Up;
    }
    if (current.row() != previous.row()) {
        return current.row() > previous.row() ? NSelectionIndicatorMotion::Direction::Down
                                              : NSelectionIndicatorMotion::Direction::Up;
    }
    return NSelectionIndicatorMotion::Direction::None;
}

void NListViewSelectMarkController::clearIndicatorState() {
    m_motion.reset();
    m_currentIndicatorIndex  = QModelIndex();
    m_previousIndicatorIndex = QModelIndex();
    requestViewportUpdate();
}

void NListViewSelectMarkController::resetState() {
    m_motion.finishImmediately();
    clearIndicatorState();
    clearMultiRevealAnimations();
}

// Rows selected in one notification share a clock. Later selections have their
// own clock, even when they reselect a row removed from an earlier batch.
struct NListViewSelectMarkController::RevealBatch : QVariantAnimation {
    using QVariantAnimation::QVariantAnimation;
    QSet<QPersistentModelIndex> members;

    void detachRow(const QPersistentModelIndex& index) {
        members.remove(index);
        if (members.isEmpty()) {
            stop();
            deleteLater();
        }
    }
};

void NListViewSelectMarkController::clearMultiRevealAnimations() {
    const QSet<RevealBatch*> batches(m_revealAnimations.cbegin(), m_revealAnimations.cend());
    m_revealAnimations.clear();
    for (auto* batch : batches) {
        batch->members.clear();
        batch->stop();
        batch->deleteLater();
    }
}

void NListViewSelectMarkController::startRevealAnimation(const QItemSelection& selected,
                                                         const QItemSelectionModel* selection) {
    if (!m_view->getSelectionIndicatorAnimated())
        return;
    QSet<QPersistentModelIndex> members;
    for (const QModelIndex& index : selected.indexes()) {
        if (index.isValid() && index.column() == 0 && selection->isSelected(index)) {
            const QPersistentModelIndex key(index);
            if (!m_revealAnimations.contains(key))
                members.insert(key);
        }
    }
    if (members.isEmpty())
        return;
    auto* animation = new RevealBatch(this);
    animation->members.swap(members);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    animation->setDuration(200);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    for (const auto& key : animation->members)
        m_revealAnimations.insert(key, animation);
    connect(animation, &QVariantAnimation::valueChanged, this, [this]() { requestViewportUpdate(); });
    connect(animation, &QVariantAnimation::finished, this, [this, animation]() {
        for (const auto& key : animation->members) {
            auto it = m_revealAnimations.find(key);
            if (it != m_revealAnimations.end() && it.value() == animation)
                m_revealAnimations.erase(it);
        }
        animation->members.clear();
        animation->deleteLater();
        requestViewportUpdate();
    });
    animation->start();
}

qreal NListViewSelectMarkController::revealProgress(const QModelIndex& index) const {
    const auto it = m_revealAnimations.constFind(QPersistentModelIndex(index));
    if (it == m_revealAnimations.constEnd() || !it.value())
        return 1.0;
    return qBound(0.0, it.value()->currentValue().toReal(), 1.0);
}

void NListViewSelectMarkController::syncMultiSelection(const QItemSelection& selected,
                                                       const QItemSelection& deselected) {
    if (!usesRevealIndicators()) {
        clearMultiRevealAnimations();
        return;
    }
    const QItemSelectionModel* selection = m_view ? m_view->selectionModel() : nullptr;
    if (!selection) {
        clearMultiRevealAnimations();
        return;
    }
    for (auto it = m_revealAnimations.begin(); it != m_revealAnimations.end();) {
        const QModelIndex index = it.key();
        if (!index.isValid() || index.model() != m_view->model() || !selection->isSelected(index)) {
            auto* batch = it.value();
            const QPersistentModelIndex key = it.key();
            it = m_revealAnimations.erase(it);
            batch->detachRow(key);
        } else {
            ++it;
        }
    }
    if (!m_revealAnimations.isEmpty()) {
        for (const QModelIndex& index : deselected.indexes()) {
            const QPersistentModelIndex key(index);
            if (auto* batch = m_revealAnimations.take(key))
                batch->detachRow(key);
        }
    }
    startRevealAnimation(selected, selection);
    if (!m_revealAnimations.isEmpty()) {
        // A selected, enabled and selectable animation key already proves the
        // selection is nonempty. Fall back to Qt if the item's flags changed.
        const QModelIndex sample = m_revealAnimations.constBegin().key();
        const auto required = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
        if ((!selection->isSelected(sample) || (sample.flags() & required) != required)
            && selection->selectedIndexes().isEmpty())
            clearMultiRevealAnimations();
    }
    requestViewportUpdate();
}

void NListViewSelectMarkController::snapIndicatorToSelection() {
    if (!m_view || !m_view->getSelectionIndicatorVisible() || !useMovingIndicator()) {
        requestViewportUpdate();
        return;
    }
    m_motion.finishImmediately();
    m_previousIndicatorIndex  = QModelIndex();
    const QModelIndex current = normalizedSelectedIndex();
    if (!current.isValid() || !isEndpointUsable(current)) {
        clearIndicatorState();
        return;
    }
    m_motion.setDirection(NSelectionIndicatorMotion::Direction::None);
    m_currentIndicatorIndex = QPersistentModelIndex(current);
    requestViewportUpdate();
}

QRectF NListViewSelectMarkController::movingIndicatorRect() const {
    if (!m_currentIndicatorIndex.isValid())
        return {};
    const QRectF target = markRectForIndex(m_currentIndicatorIndex);
    if (target.isEmpty())
        return {};
    if (!m_previousIndicatorIndex.isValid() || m_motion.direction() == NSelectionIndicatorMotion::Direction::None) {
        return target;
    }
    const QRectF previous = markRectForIndex(m_previousIndicatorIndex);
    if (previous.isEmpty())
        return target;
    return NSelectionIndicator::interpolatedMarkRect(previous, target, m_motion.progress(), m_motion.direction());
}

void NListViewSelectMarkController::updateFromSelection(const QModelIndex& previousHint) {
    if (!m_view || !m_view->getSelectionIndicatorVisible()) {
        resetState();
        return;
    }
    if (!useMovingIndicator()) {
        m_motion.finishImmediately();
        m_currentIndicatorIndex  = QModelIndex();
        m_previousIndicatorIndex = QModelIndex();
        requestViewportUpdate();
        return;
    }
    const QModelIndex current = normalizedSelectedIndex();
    if (!current.isValid() || !isEndpointUsable(current)) {
        clearIndicatorState();
        return;
    }
    if (m_currentIndicatorIndex.isValid() && current == m_currentIndicatorIndex) {
        requestViewportUpdate();
        return;
    }
    QPersistentModelIndex previousIndex = m_currentIndicatorIndex;
    if (!previousIndex.isValid() && previousHint.isValid())
        previousIndex = QPersistentModelIndex(previousHint);
    const QRectF targetRect = markRectForIndex(current);
    if (targetRect.isEmpty()) {
        clearIndicatorState();
        return;
    }
    const bool hasUsablePrevious = previousIndex.isValid() && isEndpointUsable(previousIndex) && useMovingIndicator();
    const auto direction =
        hasUsablePrevious ? classifyDirection(previousIndex, current) : NSelectionIndicatorMotion::Direction::None;
    const bool canAnimate    = hasUsablePrevious && direction != NSelectionIndicatorMotion::Direction::None;
    m_previousIndicatorIndex = canAnimate ? previousIndex : QPersistentModelIndex();
    m_currentIndicatorIndex  = QPersistentModelIndex(current);
    m_motion.setDirection(canAnimate ? direction : NSelectionIndicatorMotion::Direction::None);
    const bool animated = m_view->getSelectionIndicatorAnimated();
    m_motion.start(canAnimate && animated);
}

void NListViewSelectMarkController::onScrolled() { requestViewportUpdate(); }

void NListViewSelectMarkController::onModelAboutToReset() {
    m_motion.finishImmediately();
    clearIndicatorState();
    clearMultiRevealAnimations();
}

void NListViewSelectMarkController::onModelReset() { updateFromSelection(); }

void NListViewSelectMarkController::onRowsAboutToBeRemoved() {
    m_motion.finishImmediately();
    clearIndicatorState();
}

void NListViewSelectMarkController::onRowsMoved() {
    m_motion.finishImmediately();
    m_previousIndicatorIndex = QModelIndex();
    updateFromSelection();
}

void NListViewSelectMarkController::onLayoutChanged() {
    if (useMovingIndicator())
        snapIndicatorToSelection();
    else
        requestViewportUpdate();
}

void NListViewSelectMarkController::paintViewportOverlay(QWidget* viewport, bool dragging) const {
    if (!m_view || !viewport || !m_view->getSelectionIndicatorVisible())
        return;
    if (m_view->viewMode() == QListView::IconMode)
        return;
    const QColor accent = nTheme->accentColor().normal();
    QPainter     painter(viewport);
    if (!painter.isActive())
        return;
    if (useMovingIndicator()) {
        const QRectF rect = movingIndicatorRect();
        if (!rect.isEmpty())
            NSelectionIndicator::paintMark(&painter, rect, accent);
        return;
    }
    const QItemSelectionModel* selection = m_view->selectionModel();
    if (!selection || !selection->hasSelection())
        return;
    QSet<QPersistentModelIndex> painted;
    for (const QModelIndex& index : selectedIndexesForViewport(m_view, selection, dragging)) {
        if (!index.isValid())
            continue;
        const QPersistentModelIndex key(index);
        if (painted.contains(key))
            continue;
        painted.insert(key);
        const QRectF base = markRectForIndex(index);
        if (base.isEmpty())
            continue;
        const QRectF mark =
            usesRevealIndicators() ? NSelectionIndicator::revealedMarkRect(base, revealProgress(index)) : base;
        if (!mark.isEmpty())
            NSelectionIndicator::paintMark(&painter, mark, accent);
    }
}
