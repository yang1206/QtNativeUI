#include "nnavigationtreeview_p.h"

#include <QHeaderView>
#include <QMenu>
#include <QModelIndex>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QPalette>
#include <QPaintEvent>
#include <QPainter>
#include <QPointer>
#include <QScroller>
#include <QVariantAnimation>
#include <QtMath>

#include "QtNativeUI/NScrollBar.h"
#include "QtNativeUI/NTheme.h"
#include "QtNativeUI/NToolTip.h"
#include "nnavigationmodel_p.h"
#include "nnavigationnode_p.h"
#include "nnavigationstyle_p.h"
#include "nnavigationanimation_p.h"

NNavigationTreeView::NNavigationTreeView(QWidget* parent) : QTreeView(parent) {
    setObjectName("NNavigationTreeView");
    setAutoFillBackground(false);
    QPalette viewPalette = palette();
    viewPalette.setColor(QPalette::Base, Qt::transparent);
    viewPalette.setColor(QPalette::Window, Qt::transparent);
    setPalette(viewPalette);
    // Compose the transparent row snapshots in logical coordinates. QTreeView's
    // native animation mixes its logical offset with physical source pixels.
    setAnimated(false);
    _groupAnimation = new QVariantAnimation(this);
    _groupAnimation->setEasingCurve(QEasingCurve::InOutQuad);
    connect(_groupAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        _visibleGroupHeight = value.toReal();
        viewport()->update();
    });
    connect(_groupAnimation, &QVariantAnimation::finished, this, &NNavigationTreeView::finishGroupAnimation);
    setHeaderHidden(true);
    setRootIsDecorated(false);
    setExpandsOnDoubleClick(false);
    setAutoScroll(false);
    setMouseTracking(true);
    setSelectionMode(QAbstractItemView::NoSelection);
    connect(this, &QTreeView::clicked, this, [this](const QModelIndex& index) {
        auto* node = static_cast<NNavigationNode*>(index.internalPointer());
        if (node->getIsExpanderNode() && node->hasPage() && node->getIsHasChild() && (_arrowClick || _compactMode)) {
            const QPersistentModelIndex current(index);
            QPointer<NNavigationTreeView> self(this);
            emit expansionRequested(index, !isExpanded(index));
            if (self && current.isValid()) setCurrentIndex(current);
        } else {
            emit navigationClicked(index);
        }
    });

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    NScrollBar* vScrollBar = new NScrollBar(this);
    connect(vScrollBar, &NScrollBar::rangeAnimationFinished, this, [this]() { doItemsLayout(); });
    setVerticalScrollBar(vScrollBar);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);

    NScrollBar* floatVScrollBar = new NScrollBar(verticalScrollBar(), this);
    floatVScrollBar->installEventFilter(this);

    _navigationStyle = new NNavigationStyle();
    _navigationStyle->setParent(this);
    _navigationStyle->setNavigationView(this);
    setStyle(_navigationStyle);
    connect(nTheme, &NTheme::themeModeChanged, this, &NNavigationTreeView::finishGroupAnimation);

    QScroller::grabGesture(this->viewport(), QScroller::LeftMouseButtonGesture);
    QScroller*          scroller   = QScroller::scroller(this->viewport());
    QScrollerProperties properties = scroller->scrollerProperties();
    properties.setScrollMetric(QScrollerProperties::MousePressEventDelay, 0);
    properties.setScrollMetric(QScrollerProperties::HorizontalOvershootPolicy, QScrollerProperties::OvershootAlwaysOff);
    properties.setScrollMetric(QScrollerProperties::VerticalOvershootPolicy, QScrollerProperties::OvershootAlwaysOn);
    properties.setScrollMetric(QScrollerProperties::OvershootDragResistanceFactor, 0.35);
    properties.setScrollMetric(QScrollerProperties::OvershootScrollTime, 0.5);
    properties.setScrollMetric(QScrollerProperties::FrameRate, QScrollerProperties::Fps60);
    scroller->setScrollerProperties(properties);

    connect(scroller, &QScroller::stateChanged, this, [=](QScroller::State newstate) {
        if (newstate == QScroller::Pressed) {
            _navigationStyle->setPressIndex(indexAt(viewport()->mapFromGlobal(QCursor::pos())));
            viewport()->update();
        } else if (newstate == QScroller::Scrolling || newstate == QScroller::Inactive) {
            _navigationStyle->setPressIndex(QModelIndex());
        }
    });

    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this,
            &NNavigationTreeView::customContextMenuRequested,
            this,
            &NNavigationTreeView::onCustomContextMenuRequested);

}

NNavigationTreeView::~NNavigationTreeView() {
    _groupAnimation->stop();
    for (const auto& connection : _animationModelConnections) disconnect(connection);
}

void NNavigationTreeView::currentChanged(const QModelIndex& current, const QModelIndex& previous) {
    // NavigationAccessible sends notifications for visible logical items;
    // QTreeView's native accessibility indices also include the hidden header.
    QAbstractItemView::currentChanged(current, previous);
}

void NNavigationTreeView::selectionChanged(const QItemSelection& selected, const QItemSelection& deselected) {
    QAbstractItemView::selectionChanged(selected, deselected);
}

void NNavigationTreeView::setAnimationEnabled(bool enabled) {
    _animationEnabled = enabled;
    if (!NNavigationAnimation::isEnabled(this, enabled)) finishGroupAnimation();
    _navigationStyle->setAnimationEnabled(enabled);
}

void NNavigationTreeView::setCompactMode(bool compact) {
    if (_compactMode == compact) return;
    finishGroupAnimation();
    _compactMode = compact;
    emit presentationChanged();
    if (_compactToolTip) _compactToolTip->hide();
    viewport()->update();
}

void NNavigationTreeView::setPaneExpansionProgress(qreal progress, int compactIconAreaWidth) {
    _navigationStyle->setPaneExpansionProgress(progress, compactIconAreaWidth);
    viewport()->update();
}

void NNavigationTreeView::setModel(QAbstractItemModel* model) {
    finishGroupAnimation();
    for (const auto& connection : _animationModelConnections) disconnect(connection);
    _animationModelConnections.clear();
    QTreeView::setModel(model);
    if (!model) return;
    const auto invalidate = [this] { finishGroupAnimation(); };
    _animationModelConnections = {
        connect(model, &QAbstractItemModel::dataChanged, this, invalidate),
        connect(model, &QAbstractItemModel::rowsAboutToBeRemoved, this, invalidate),
        connect(model, &QAbstractItemModel::rowsAboutToBeMoved, this, invalidate),
        connect(model, &QAbstractItemModel::rowsAboutToBeInserted, this, invalidate),
        connect(model, &QAbstractItemModel::layoutAboutToBeChanged, this, invalidate),
        connect(model, &QAbstractItemModel::modelAboutToBeReset, this, invalidate),
        connect(model, &QObject::destroyed, this, invalidate)
    };
}

QPixmap NNavigationTreeView::renderRows(const QRect& rect) const {
    if (rect.isEmpty()) return {};
    const qreal dpr = devicePixelRatioF();
    QPixmap result(qCeil(rect.width() * dpr), qCeil(rect.height() * dpr));
    result.setDevicePixelRatio(dpr);
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.setFont(font());
    painter.setLayoutDirection(layoutDirection());
    painter.translate(-rect.topLeft());
    painter.setClipRect(rect);
    drawTree(&painter, rect);
    return result;
}

int NNavigationTreeView::expandedChildrenHeight(const QModelIndex& index) const {
    int height = 0;
    // Match the viewport-bounded snapshot budget even for very large groups.
    const int limit = viewport()->height() * 2;
    for (auto child = indexBelow(index); child.isValid() && height < limit; child = indexBelow(child)) {
        auto parent = child.parent();
        while (parent.isValid() && parent != index) parent = parent.parent();
        if (parent != index) break;
        height += visualRect(child).height();
    }
    return height;
}

void NNavigationTreeView::setNodeExpanded(const QModelIndex& index, bool expanded) {
    if (!index.isValid() || isExpanded(index) == expanded) return;
    if (!NNavigationAnimation::isEnabled(this, _animationEnabled)) {
        finishGroupAnimation();
        QTreeView::setExpanded(index, expanded);
        return;
    }
    const QPersistentModelIndex group(index);
    const bool reversing = _animatedGroup == group && _groupAnimation->state() == QAbstractAnimation::Running;
    if (!reversing) finishGroupAnimation();
    const QRect row = visualRect(group);
    const int top = row.bottom() + 1;
    if (!isVisible() || row.isEmpty() || top < 0 || top >= viewport()->height()) {
        QTreeView::setExpanded(group, expanded);
        return;
    }

    _groupAnimation->stop();
    if (!reversing) {
        _animatedGroup = group;
        _groupTop = top;
        if (expanded) {
            _followingRows = renderRows(QRect(0, top, viewport()->width(), viewport()->height() - top));
            _visibleGroupHeight = 0;
        } else {
            _groupHeight = expandedChildrenHeight(group);
            _groupRows = renderRows(QRect(0, top, viewport()->width(), _groupHeight));
            _visibleGroupHeight = _groupHeight;
        }
    }
    // Keep the scroll range stable until the moving rows reach their destination.
    QTreeView::setExpanded(group, expanded);
    if (!group.isValid() || _animatedGroup != group) return;
    if (!reversing) {
        if (expanded) {
            _groupHeight = expandedChildrenHeight(group);
            _groupRows = renderRows(QRect(0, top, viewport()->width(), _groupHeight));
        } else {
            _followingRows = renderRows(QRect(0, top, viewport()->width(), viewport()->height() - top));
        }
    }
    if (_groupHeight <= 0) {
        finishGroupAnimation();
        return;
    }
    const qreal start = _visibleGroupHeight;
    const qreal end = expanded ? _groupHeight : 0;
    _groupAnimation->setDuration(qMax(1, qRound(250 * qAbs(end - start) / _groupHeight)));
    _groupAnimation->setStartValue(start);
    _groupAnimation->setEndValue(end);
    _groupAnimation->start();
}

void NNavigationTreeView::finishGroupAnimation() {
    if (!_groupAnimation) return;
    const bool active = !_groupRows.isNull() || !_followingRows.isNull() || _animatedGroup.isValid();
    _groupAnimation->stop();
    _animatedGroup = QPersistentModelIndex();
    _groupRows = _followingRows = QPixmap();
    if (active) {
        QTreeView::updateGeometries();
        viewport()->update();
    }
}

void NNavigationTreeView::paintEvent(QPaintEvent* event) {
    if (!_groupRows.isNull() && _groupRows.devicePixelRatioF() != devicePixelRatioF()) finishGroupAnimation();
    if (!_animatedGroup.isValid() || _groupAnimation->state() != QAbstractAnimation::Running) {
        QTreeView::paintEvent(event);
        return;
    }
    QPainter painter(viewport());
    const QRect prefix(0, 0, viewport()->width(), _groupTop);
    painter.setClipRegion(event->region().intersected(prefix));
    drawTree(&painter, event->region().intersected(prefix));

    const qreal height = qRound(_visibleGroupHeight * devicePixelRatioF()) / devicePixelRatioF();
    const qreal boundary = _groupTop + height;
    // Disjoint clips keep transparent child rows from painting over following
    // siblings. Drawing the whole pixmap lets Qt apply its DPR exactly once.
    painter.setClipRegion(event->region());
    painter.setClipRect(QRectF(0, _groupTop, viewport()->width(), height), Qt::IntersectClip);
    painter.drawPixmap(QPointF(0, boundary - _groupHeight), _groupRows);
    painter.setClipRegion(event->region());
    painter.setClipRect(QRectF(0, boundary, viewport()->width(), viewport()->height() - boundary), Qt::IntersectClip);
    painter.drawPixmap(QPointF(0, boundary), _followingRows);
}

void NNavigationTreeView::updateGeometries() {
    if (!_animatedGroup.isValid()) QTreeView::updateGeometries();
}

void NNavigationTreeView::resizeEvent(QResizeEvent* event) {
    finishGroupAnimation();
    QTreeView::resizeEvent(event);
}

void NNavigationTreeView::hideEvent(QHideEvent* event) {
    finishGroupAnimation();
    QTreeView::hideEvent(event);
}

void NNavigationTreeView::changeEvent(QEvent* event) {
    if (_navigationStyle && event->type() == QEvent::StyleChange) setAnimationEnabled(_animationEnabled);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::FontChange
        || event->type() == QEvent::StyleChange) finishGroupAnimation();
    QTreeView::changeEvent(event);
}

void NNavigationTreeView::scrollContentsBy(int dx, int dy) {
    finishGroupAnimation();
    QTreeView::scrollContentsBy(dx, dy);
}

NToolTip* NNavigationTreeView::compactToolTip() {
    if (!_compactToolTip)
        _compactToolTip = new NToolTip(QString(), this);
    return _compactToolTip;
}

void NNavigationTreeView::navigationNodeStateChange(QVariantMap data) {
    this->_navigationStyle->navigationNodeStateChange(data);
}

void NNavigationTreeView::onCustomContextMenuRequested(const QPoint& pos) {
    QModelIndex posIndex = indexAt(pos);
    if (!posIndex.isValid()) {
        return;
    }

    // NNavigationNode* posNode = static_cast<NNavigationNode*>(posIndex.internalPointer());
    // if (!posNode->getIsExpanderNode()) {
    //     QMenu    menu(this);
    //     QAction* openAction = menu.addAction("在新窗口中打开");
    //     connect(
    //         openAction, &QAction::triggered, this, [=]() { Q_EMIT navigationOpenNewWindow(posNode->getNodeKey()); });
    //     menu.exec(mapToGlobal(pos));
    // }
}

void NNavigationTreeView::mouseMoveEvent(QMouseEvent* event) {
    if (_compactMode) {
        QModelIndex posIndex = indexAt(event->pos());
        if (!posIndex.isValid()) {
            compactToolTip()->hide();
            return;
        }

        NNavigationNode* posNode = static_cast<NNavigationNode*>(posIndex.internalPointer());
        if (posNode->isDecorative()) {
            if (_compactToolTip) _compactToolTip->hide();
            QTreeView::mouseMoveEvent(event);
            return;
        }
        NToolTip*        tip     = compactToolTip();
        tip->setText(posNode->getNodeTitle());
        tip->move(viewport()->mapToGlobal(QPoint(width() + 5, event->pos().y() - tip->height() / 2)));
        tip->show();
    } else if (_compactToolTip) {
        _compactToolTip->hide();
    }

    QTreeView::mouseMoveEvent(event);
}

void NNavigationTreeView::mouseDoubleClickEvent(QMouseEvent* event) {
    _navigationStyle->setPressIndex(indexAt(event->pos()));
    viewport()->update();
    QTreeView::mouseDoubleClickEvent(event);
}

void NNavigationTreeView::mouseReleaseEvent(QMouseEvent* event) {
    const auto index = indexAt(event->position().toPoint());
    const auto row = visualRect(index);
    _arrowClick = index.isValid() && event->position().x() >= row.right() - 40;
    QPointer<NNavigationTreeView> self(this);
    QTreeView::mouseReleaseEvent(event);
    if (!self) return;
    _arrowClick = false;

    if (event->button() == Qt::LeftButton) {
        _navigationStyle->setPressIndex(QModelIndex());
    }
}

void NNavigationTreeView::keyPressEvent(QKeyEvent* event) {
    const QPersistentModelIndex current(currentIndex());
    auto* node = current.isValid() ? static_cast<NNavigationNode*>(current.internalPointer()) : nullptr;
    const bool activate = event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space;
    if (node && node->getIsExpanderNode() && node->getIsHasChild()
        && ((event->key() == Qt::Key_Right && !isExpanded(current))
            || (event->key() == Qt::Key_Left && isExpanded(current))
            || (activate && _compactMode && node->hasPage()))) {
        QPointer<NNavigationTreeView> self(this);
        event->accept();
        emit expansionRequested(current, event->key() != Qt::Key_Left);
        if (self && current.isValid()) setCurrentIndex(current);
        return;
    }
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space) {
        if (currentIndex().isValid()) emit navigationClicked(currentIndex());
        event->accept();
        return;
    }
    QTreeView::keyPressEvent(event);
}

void NNavigationTreeView::leaveEvent(QEvent* event) {
    if (_compactToolTip) _compactToolTip->hide();
    QTreeView::leaveEvent(event);
}

bool NNavigationTreeView::eventFilter(QObject* watched, QEvent* event) {
    switch (event->type()) {
        case QEvent::MouseMove:
        case QEvent::HoverMove: {
            if (_compactMode) {
                QModelIndex posIndex = indexAt(viewport()->mapFromGlobal(QCursor::pos()));
                if (!posIndex.isValid()) {
                    compactToolTip()->hide();
                    break;
                }

                NNavigationNode* posNode = static_cast<NNavigationNode*>(posIndex.internalPointer());
                if (posNode->isDecorative()) {
                    if (_compactToolTip) _compactToolTip->hide();
                    break;
                }
                NToolTip*        tip     = compactToolTip();
                tip->setText(posNode->getNodeTitle());
                tip->move(viewport()->mapToGlobal(QPoint(width() + 5, viewport()->mapFromGlobal(QCursor::pos()).y() - tip->height() / 2)));
                tip->show();
            } else if (_compactToolTip) {
                _compactToolTip->hide();
            }
            break;
        }
        default: {
            break;
        }
    }

    return QAbstractItemView::eventFilter(watched, event);
}
