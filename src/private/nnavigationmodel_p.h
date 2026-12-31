#ifndef NNAVIGATIONMODEL_H
#define NNAVIGATIONMODEL_H

#include <QAbstractItemModel>
#include <QObject>
#include "QtNativeUI/NEnums.h"
#include "QtNativeUI/stdafx.h"
#include "nnavigationnode_p.h"

class NNavigationModel : public QAbstractItemModel {
    Q_OBJECT
    Q_PRIVATE_CREATE(NNavigationNode*, SelectedNode)
    Q_PRIVATE_CREATE(NNavigationNode*, SelectedExpandedNode)

  public:
    explicit NNavigationModel(QObject* parent = nullptr);
    ~NNavigationModel() override;

    [[nodiscard]] QModelIndex parent(const QModelIndex& child) const override;
    [[nodiscard]] QModelIndex index(int row, int column, const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] int         rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] int         columnCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant    data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    bool moveRows(const QModelIndex& sourceParent, int sourceRow, int count,
                  const QModelIndex& destinationParent, int destinationChild) override;
    NNavigationType::NodeOperateReturnType moveNavigationNode(const QString& key, const QString& parentKey, int index);
    NNavigationType::NodeOperateReturnType addSeparatorNode(QString& key, const QString& parentKey);
    NNavigationType::NodeOperateReturnType addHeaderNode(const QString& title, QString& key, const QString& parentKey);
    NNavigationType::NodeOperateReturnType addActionNode(const QString& title, QString& key, const QString& parentKey,
        NRegularIconType::Icon regular, NFilledIconType::Icon filled);
    QList<NNavigationNode*> getHeaderNodes() const;

  signals:
    void nodeChanged(const QString& key);
    void nodeMoved(const QString& key);

  public:

    NNavigationType::NodeOperateReturnType
    addExpanderNode(QString expanderTitle, QString& expanderKey, NRegularIconType::Icon icon);

    NNavigationType::NodeOperateReturnType addExpanderNode(QString                expanderTitle,
                                                           QString&               expanderKey,
                                                           QString                targetExpanderKey,
                                                           NRegularIconType::Icon icon);

    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QString& pageKey, NRegularIconType::Icon icon);

    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QString& pageKey, QString targetExpanderKey, NRegularIconType::Icon icon);

    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QString& pageKey, int keyPoints, NRegularIconType::Icon icon);

    NNavigationType::NodeOperateReturnType addPageNode(QString                pageTitle,
                                                       QString&               pageKey,
                                                       QString                targetExpanderKey,
                                                       int                    keyPoints,
                                                       NRegularIconType::Icon icon);

    NNavigationType::NodeOperateReturnType
    addExpanderNode(QString expanderTitle, QString& expanderKey, NFilledIconType::Icon icon);

    NNavigationType::NodeOperateReturnType
    addExpanderNode(QString expanderTitle, QString& expanderKey, QString targetExpanderKey, NFilledIconType::Icon icon);

    NNavigationType::NodeOperateReturnType addPageNode(QString pageTitle, QString& pageKey, NFilledIconType::Icon icon);

    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QString& pageKey, QString targetExpanderKey, NFilledIconType::Icon icon);

    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QString& pageKey, int keyPoints, NFilledIconType::Icon icon);

    NNavigationType::NodeOperateReturnType addPageNode(QString               pageTitle,
                                                       QString&              pageKey,
                                                       QString               targetExpanderKey,
                                                       int                   keyPoints,
                                                       NFilledIconType::Icon icon);

    QStringList removeNavigationNode(QString nodeKey);

    NNavigationNode*        getNavigationNode(QString nodeKey) const;
    QList<NNavigationNode*> rootNodes() const { return _rootNode->getChildrenNodes(); }
    QList<NNavigationNode*> getRootExpanderNodes() const;
    QList<NNavigationNode*> getRootExpandedNodes() const;

  private:
    NNavigationType::NodeOperateReturnType insertNode(const QString& title, QString& key,
        const QString& parentKey, bool expander, int keyPoints,
        NRegularIconType::Icon regular, NFilledIconType::Icon filled,
        NNavigationType::NavigationNodeType leafType = NNavigationType::PageNode);
    QMap<QString, NNavigationNode*> _nodesMap;
    NNavigationNode*                _rootNode{nullptr};
};

#endif // NNAVIGATIONMODEL_H
