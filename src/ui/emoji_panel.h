#pragma once

#include "picker_panel.h"

#include <QList>
#include <QString>
#include <utility>

class QLabel;
class QLineEdit;
class QToolButton;

namespace ui {

class DiagnosticPickerList;

// Grid picker backed by the compile-time emoji table.
// Searchable grid with an X-style category icon row and a hover preview.
class EmojiPanel : public PickerPanel
{
    Q_OBJECT

public:
    explicit EmojiPanel(QWidget* parent = nullptr);

    void onShown() override;

private:
    void populate(const QString& filter);
    void remember(const QString& glyph, const QString& label);
    void showPreview(const QString& glyph, const QString& label);
    QString currentCategoryId() const;
    QString currentHeading() const;

    QLineEdit*            search_;
    QList<QToolButton*>   categories_;
    QLabel*               heading_;
    QLabel*               empty_;
    DiagnosticPickerList* grid_;
    QLabel*               previewGlyph_;
    QLabel*               previewName_;
    QList<std::pair<QString, QString>> recent_;
    bool                  populated_{false};   // lazy: don't load until first shown
};

} // namespace ui
