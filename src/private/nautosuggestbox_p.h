#ifndef NSUGGESTBOXPRIVATE_H
#define NSUGGESTBOXPRIVATE_H

#include <QModelIndex>
#include <QObject>
#include <QPointer>
#include <QVector>

#include "QtNativeUI/NAutoSuggestBox.h"
#include "QtNativeUI/NEnums.h"
#include "QtNativeUI/NIconEnums.h"
#include "QtNativeUI/stdafx.h"

class NAutoSuggestion : public QObject {
    Q_OBJECT
    Q_PROPERTY_CREATE(NRegularIconType::Icon, Icon)
    Q_PROPERTY_CREATE(NFilledIconType::Icon, FilledIcon)
    Q_PROPERTY_CREATE(QString, Text)
    Q_PROPERTY(QString pKey READ getKey WRITE setKey NOTIFY pKeyChanged)
    QString _pKey;
    Q_PROPERTY_CREATE(QVariantMap, Data)

  public:
    explicit NAutoSuggestion(QObject* parent = nullptr);
    ~NAutoSuggestion();
    QString getKey() const { return _pKey; }
    void setKey(const QString& key);
    Q_SIGNAL void pKeyChanged();
};

class QVBoxLayout;
class NLineEdit;
class NBaseListView;
class NAutoSuggestModel;
class NAutoSuggestDelegate;
class QWidget;
class QPropertyAnimation;

class NAutoSuggestPopup : public QWidget {
    Q_OBJECT

  public:
    explicit NAutoSuggestPopup(QWidget* parent = nullptr);
    ~NAutoSuggestPopup();

  protected:
    void paintEvent(QPaintEvent* event) override;

  private:
    NThemeType::ThemeMode _themeMode{NThemeType::Light};
};

class NAutoSuggestBoxPrivate : public QObject {
    Q_OBJECT
    Q_D_CREATE(NAutoSuggestBox)
    Q_PROPERTY_CREATE_D(int, BorderRadius)
    Q_PROPERTY_CREATE_D(Qt::CaseSensitivity, CaseSensitivity)

  public:
    explicit NAutoSuggestBoxPrivate(QObject* parent = nullptr);
    ~NAutoSuggestBoxPrivate();
    bool eventFilter(QObject* watched, QEvent* event) override;
    static void disableRemovalHint(NAutoSuggestBox* box) { box->d_func()->_removalHint = -1; }

  public slots:
    void onTextChanged(const QString& text);
    void onSuggestionSelected(const QModelIndex& index);

  private:
    void setupUI();
    void setupLineEdit();
    void selectNextSuggestion();
    void selectPreviousSuggestion();
    void applySelectedSuggestion();
    QString appendSuggestion(NAutoSuggestion* suggestion);
    void refreshSuggestions(NAutoSuggestion* appended = nullptr);
    void updateSuggestions(const QString& text, NAutoSuggestion* appended);

    void _startSizeAnimation(QSize oldSize, QSize newSize);
    void _startExpandAnimation();
    void _startCloseAnimation();

    NThemeType::ThemeMode _themeMode{NThemeType::Light};
    QString               _placeholderText;
    NLineEdit*            _lineEdit{nullptr};
    QPointer<NAutoSuggestPopup> _popup;
    NBaseListView*        _listView{nullptr};
    NAutoSuggestModel*    _model{nullptr};
    NAutoSuggestDelegate* _delegate{nullptr};
    QVBoxLayout*          _popupLayout{nullptr};

    QObject*                  _suggestionOwner{nullptr};
    bool                      _clearingSuggestions{false};
    QVector<NAutoSuggestion*> _suggestions;
    QPointer<QPropertyAnimation> _sizeAnimation;
    QPointer<QPropertyAnimation> _positionAnimation;

    QSize _lastSize;
    bool  _isExpandAnimationFinished{true};
    bool  _isCloseAnimationFinished{true};

    NAutoSuggestBox::FilterMode _filterMode{NAutoSuggestBox::Contains};
    int                         _currentIndex{-1};
    int                         _removalHint{0};
};

#endif // NSUGGESTBOXPRIVATE_H
