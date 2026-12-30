#ifndef NNavigationFooterModel_H
#define NNavigationFooterModel_H

#include <QAbstractListModel>
#include <QHash>
#include "QtNativeUI/NEnums.h"
#include "QtNativeUI/stdafx.h"
#include "nnavigationnode_p.h"

class NNavigationFooterModel : public QAbstractListModel {
    Q_OBJECT
    Q_PRIVATE_CREATE(NNavigationNode*, SelectedNode)

  public:
    explicit NNavigationFooterModel(QObject* parent = nullptr);
    ~NNavigationFooterModel();

    NNavigationType::NodeOperateReturnType addFooterNode(QString                footerTitle,
                                                         QString&               footerKey,
                                                         bool                   isHasFooterPage,
                                                         int                    keyPoints = 0,
                                                         NRegularIconType::Icon icon      = NRegularIconType::None);

    NNavigationType::NodeOperateReturnType addFooterNode(QString               footerTitle,
                                                         QString&              footerKey,
                                                         bool                  isHasFooterPage,
                                                         int                   keyPoints = 0,
                                                         NFilledIconType::Icon icon      = NFilledIconType::None);

    int              getFooterNodeCount() const;
    bool             isFooterNodeHidden(int row) const { return _footerNodeList.at(row)->getIsHidden(); }
    NNavigationNode* getNavigationNode(QString footerKey);
    void             removeNavigationNode(QString footerKey);
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    bool moveRows(const QModelIndex& sourceParent, int sourceRow, int count,
                  const QModelIndex& destinationParent, int destinationChild) override;
    NNavigationType::NodeOperateReturnType moveNavigationNode(const QString& key, int index);

  signals:
    void nodeChanged(const QString& key);
    void nodeMoved(const QString& key);

  protected:
    int      rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;

  private:
    void appendFooterNode(NNavigationNode* node);
    QList<NNavigationNode*> _footerNodeList;
    QHash<QString, NNavigationNode*> _nodesByKey;
};

#endif // NNavigationFooterModel_H
