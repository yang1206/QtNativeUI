#include "QtNativeUI/NAutoSuggestBox.h"

#include "../private//nautosuggestmodel.h"
#include "../private/nautosuggestbox_p.h"
#include "QtNativeUI/NLineEdit.h"
#include "nbaselistview.h"

Q_PROPERTY_CREATE_Q_CPP(NAutoSuggestBox, int, BorderRadius)
Q_PROPERTY_CREATE_Q_CPP(NAutoSuggestBox, Qt::CaseSensitivity, CaseSensitivity)

NAutoSuggestBox::NAutoSuggestBox(QWidget* parent) : QWidget(parent), d_ptr(new NAutoSuggestBoxPrivate()) {
    Q_D(NAutoSuggestBox);
    d->q_ptr             = this;
    d->_pBorderRadius    = 6;
    d->_pCaseSensitivity = Qt::CaseInsensitive;

    d->setupUI();
    // Keep suggestions in insertion order without the widget's other children
    // in front of them. QObject can then unlink each one from the list head.
    d->_suggestionOwner = new QObject(this);
    d->_suggestionOwner->installEventFilter(d);
}

NAutoSuggestBox::~NAutoSuggestBox() {}

void NAutoSuggestBox::setFilterMode(FilterMode mode) {
    Q_D(NAutoSuggestBox);
    d->_filterMode = mode;
}

NAutoSuggestBox::FilterMode NAutoSuggestBox::filterMode() const {
    Q_D(const NAutoSuggestBox);
    return d->_filterMode;
}

QString NAutoSuggestBox::text() const {
    Q_D(const NAutoSuggestBox);
    return d->_lineEdit ? d->_lineEdit->text() : QString();
}

void NAutoSuggestBox::setText(const QString& text) {
    Q_D(NAutoSuggestBox);
    if (d->_lineEdit)
        d->_lineEdit->setText(text);
}

void NAutoSuggestBox::clear() {
    Q_D(NAutoSuggestBox);
    if (d->_lineEdit)
        d->_lineEdit->clear();
}

void NAutoSuggestBox::setPlaceholderText(const QString& placeholderText) {
    Q_D(NAutoSuggestBox);
    d->_placeholderText = placeholderText;
    if (d->_lineEdit)
        d->_lineEdit->setPlaceholderText(placeholderText);
}

QString NAutoSuggestBox::placeholderText() const {
    Q_D(const NAutoSuggestBox);
    return d->_lineEdit ? d->_lineEdit->placeholderText() : d->_placeholderText;
}

QString NAutoSuggestBox::addSuggestion(const QString& text, const QVariantMap& data) {
    Q_D(NAutoSuggestBox);
    NAutoSuggestion* suggestion = new NAutoSuggestion(d->_suggestionOwner);
    suggestion->setText(text);
    suggestion->setData(data);
    return d->appendSuggestion(suggestion);
}

QString NAutoSuggestBox::addSuggestion(NRegularIconType::Icon icon, const QString& text, const QVariantMap& data) {
    Q_D(NAutoSuggestBox);
    NAutoSuggestion* suggestion = new NAutoSuggestion(d->_suggestionOwner);
    suggestion->setIcon(icon);
    suggestion->setText(text);
    suggestion->setData(data);
    return d->appendSuggestion(suggestion);
}

QString NAutoSuggestBox::addSuggestion(NFilledIconType::Icon icon, const QString& text, const QVariantMap& data) {
    Q_D(NAutoSuggestBox);
    NAutoSuggestion* suggestion = new NAutoSuggestion(d->_suggestionOwner);
    suggestion->setFilledIcon(icon);
    suggestion->setText(text);
    suggestion->setData(data);
    return d->appendSuggestion(suggestion);
}

void NAutoSuggestBox::removeSuggestion(const QString& key) {
    Q_D(NAutoSuggestBox);
    // Forward removals reuse the slot. Reverse removals visit its predecessor,
    // including when the old slot is now one past the end. A key edit disables both.
    int first = d->_removalHint;
    if (first < 0 || first >= d->_suggestions.size() || d->_suggestions.at(first)->getKey() != key) {
        if (first > 0 && first <= d->_suggestions.size() && d->_suggestions.at(first - 1)->getKey() == key)
            --first;
        else
            first = 0;
    }
    for (int i = first; i < d->_suggestions.size(); ++i) {
        if (d->_suggestions[i]->getKey() == key) {
            if (d->_removalHint >= 0)
                d->_removalHint = i;
            NAutoSuggestion* suggestion = d->_suggestions.takeAt(i);
            suggestion->deleteLater();
            break;
        }
    }
    d->refreshSuggestions();
}

void NAutoSuggestBox::removeSuggestion(int index) {
    Q_D(NAutoSuggestBox);
    if (index >= 0 && index < d->_suggestions.size()) {
        NAutoSuggestion* suggestion = d->_suggestions.takeAt(index);
        suggestion->deleteLater();

        // 更新过滤后的列表
        d->refreshSuggestions();
    }
}

void NAutoSuggestBox::clearSuggestions() {
    Q_D(NAutoSuggestBox);
    QVector<NAutoSuggestion*> suggestions;
    suggestions.swap(d->_suggestions);
    QPointer<NAutoSuggestBox> self(this);
    const auto& children = d->_suggestionOwner->children();
    // A destroyed() handler may add and clear new entries while earlier
    // siblings still belong to the outer batch.
    const bool nested = d->_clearingSuggestions;
    d->_clearingSuggestions = true;
    auto pending = nested ? 0 : children.size() - suggestions.size();
    for (auto* suggestion : suggestions) {
        // Entries removed earlier still await DeferredDelete. Keep them alive
        // without shifting the entire remaining child list for every unlink.
        while (pending > 0 && !children.isEmpty() && children.constFirst() != suggestion) {
            children.constFirst()->setParent(d->_model);
            --pending;
        }
        // The box may itself be destroyed by the item's destroyed() signal.
        suggestion->setParent(nullptr);
        delete suggestion;
        if (!self)
            return;
    }
    d->_clearingSuggestions = nested;
    d->_model->clearSuggestions();
}

void NAutoSuggestBox::setFocus() {
    Q_D(NAutoSuggestBox);
    if (d->_lineEdit)
        d->_lineEdit->setFocus();
}
