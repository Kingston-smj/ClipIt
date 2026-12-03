#include "emoji_panel.h"
#include "picker_diagnostics.h"
#include "data/emoji_data.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QToolButton>
#include <QVBoxLayout>

#include <cmath>

namespace ui {
namespace {

enum class IconKind { Clock, Smiley, Bear, Burger, Ball, Car, Bulb, Symbols, Search };

struct CategoryDef {
    const char* id;
    const char* heading;
    IconKind icon;
};

// X picker order. Recent is session-only and is not part of the emoji table.
// Flags are left out until that part of the pool exists.
constexpr CategoryDef kCategories[] = {
    {"recent",            "Recently used",     IconKind::Clock},
    {"Smileys & people",  "Smileys & people",  IconKind::Smiley},
    {"Animals & nature",  "Animals & nature",  IconKind::Bear},
    {"Food & drink",      "Food & drink",      IconKind::Burger},
    {"Activity",          "Activity",          IconKind::Ball},
    {"Travel & places",   "Travel & places",   IconKind::Car},
    {"Objects",           "Objects",           IconKind::Bulb},
    {"Symbols",           "Symbols",           IconKind::Symbols},
};

constexpr int kMaxRecent = 24;

QPixmap drawIcon(IconKind kind, const QColor& color)
{
    constexpr int side = 20;
    constexpr qreal dpr = 2.0;
    QPixmap pm(qRound(side * dpr), qRound(side * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);

    switch (kind)
    {
    case IconKind::Clock:
        p.drawEllipse(QRectF(3, 3, 14, 14));
        p.drawLine(QPointF(10, 10), QPointF(10, 6.2));
        p.drawLine(QPointF(10, 10), QPointF(13.2, 11.6));
        break;
    case IconKind::Smiley:
        p.drawEllipse(QRectF(2.5, 2.5, 15, 15));
        p.setBrush(color);
        p.drawEllipse(QRectF(6.3, 7.3, 1.7, 1.7));
        p.drawEllipse(QRectF(12.0, 7.3, 1.7, 1.7));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(6.0, 7.2, 8.0, 6.4), 208 * 16, 124 * 16);
        break;
    case IconKind::Bear:
        p.drawEllipse(QRectF(2.2, 3.0, 6.0, 6.0));
        p.drawEllipse(QRectF(11.8, 3.0, 6.0, 6.0));
        p.drawEllipse(QRectF(4.0, 6.6, 12.0, 11.0));
        break;
    case IconKind::Burger:
        p.drawArc(QRectF(3, 3.2, 14, 8), 12 * 16, 156 * 16);
        p.drawLine(QPointF(3.2, 9.8), QPointF(16.8, 9.8));
        p.drawLine(QPointF(4.0, 12.4), QPointF(16.0, 12.4));
        p.drawArc(QRectF(3, 11.0, 14, 6.2), 200 * 16, 140 * 16);
        break;
    case IconKind::Ball:
    {
        p.drawEllipse(QRectF(2.4, 2.4, 15.2, 15.2));
        static constexpr QPointF kPent[5] = {
            {10.0, 6.1}, {13.5, 8.7}, {12.2, 13.1}, {7.8, 13.1}, {6.5, 8.7},
        };
        p.drawPolygon(kPent, 5);
        for (const QPointF& pt : kPent)
        {
            const QPointF delta = pt - QPointF(10, 10);
            const qreal len = std::hypot(delta.x(), delta.y());
            p.drawLine(pt, QPointF(10, 10) + delta * (7.6 / len));
        }
        break;
    }
    case IconKind::Car:
        p.drawLine(QPointF(3.4, 10.6), QPointF(6.2, 6.8));
        p.drawLine(QPointF(6.2, 6.8), QPointF(12.4, 6.8));
        p.drawLine(QPointF(12.4, 6.8), QPointF(15.8, 10.6));
        p.drawRoundedRect(QRectF(2.0, 10.5, 16.0, 4.3), 1.3, 1.3);
        p.drawEllipse(QRectF(4.0, 13.1, 3.3, 3.3));
        p.drawEllipse(QRectF(12.4, 13.1, 3.3, 3.3));
        break;
    case IconKind::Bulb:
        p.drawEllipse(QRectF(5.8, 1.8, 8.4, 9.2));
        p.drawLine(QPointF(7.6, 11.0), QPointF(7.6, 14.2));
        p.drawLine(QPointF(12.4, 11.0), QPointF(12.4, 14.2));
        p.drawLine(QPointF(7.2, 15.2), QPointF(12.8, 15.2));
        p.drawLine(QPointF(8.0, 17.2), QPointF(12.0, 17.2));
        break;
    case IconKind::Symbols:
        p.drawLine(QPointF(10, 3.0), QPointF(10, 17.0));
        p.drawLine(QPointF(3.0, 10), QPointF(17.0, 10));
        p.drawLine(QPointF(5.1, 5.1), QPointF(14.9, 14.9));
        p.drawLine(QPointF(14.9, 5.1), QPointF(5.1, 14.9));
        break;
    case IconKind::Search:
        p.drawEllipse(QRectF(2.4, 2.4, 10.2, 10.2));
        p.drawLine(QPointF(11.2, 11.2), QPointF(17.2, 17.2));
        break;
    }
    return pm;
}

QIcon categoryIcon(IconKind kind)
{
    QIcon icon;
    const QPixmap idle = drawIcon(kind, QColor(QStringLiteral("#a6adc8")));
    const QPixmap active = drawIcon(kind, QColor(QStringLiteral("#89b4fa")));
    icon.addPixmap(idle, QIcon::Normal, QIcon::Off);
    icon.addPixmap(idle, QIcon::Active, QIcon::Off);
    icon.addPixmap(active, QIcon::Normal, QIcon::On);
    icon.addPixmap(active, QIcon::Active, QIcon::On);
    return icon;
}

class EmojiDelegate final : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override
    {
        return QSize(40, 40);
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override
    {
        painter->save();
        painter->setClipRect(option.rect, Qt::IntersectClip);
        painter->setRenderHint(QPainter::Antialiasing, true);

        if (option.state & (QStyle::State_MouseOver | QStyle::State_Selected))
        {
            const int alpha = option.state & QStyle::State_Selected ? 56 : 30;
            painter->setPen(Qt::NoPen);
            painter->setBrush(QColor(137, 180, 250, alpha));
            painter->drawRoundedRect(option.rect.adjusted(3, 3, -3, -3), 8, 8);
        }

        painter->setFont(option.font);
        painter->setPen(option.palette.color(QPalette::Text));
        painter->drawText(option.rect, Qt::AlignCenter | Qt::TextSingleLine,
                          index.data(Qt::DisplayRole).toString());
        painter->restore();
    }
};

QFont emojiFont(int pointSize)
{
    QFont font;
    font.setFamilies({QStringLiteral("Noto Color Emoji"), QStringLiteral("emoji")});
    font.setPointSize(pointSize);
    return font;
}

} // namespace

EmojiPanel::EmojiPanel(QWidget* parent)
    : PickerPanel(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 0);
    layout->setSpacing(4);

    search_ = new QLineEdit(this);
    search_->setObjectName(QStringLiteral("emojiSearch"));
    search_->setPlaceholderText(tr("Search emojis"));
    search_->setClearButtonEnabled(true);
    search_->addAction(QIcon(drawIcon(IconKind::Search, QColor(QStringLiteral("#6c7086")))),
                       QLineEdit::LeadingPosition);
    layout->addWidget(search_);

    auto* categoryBar = new QWidget(this);
    categoryBar->setObjectName(QStringLiteral("emojiCategoryBar"));
    categoryBar->setFixedHeight(36);
    auto* categoryLayout = new QHBoxLayout(categoryBar);
    categoryLayout->setContentsMargins(0, 0, 0, 0);
    categoryLayout->setSpacing(0);

    for (const CategoryDef& def : kCategories)
    {
        auto* button = new QToolButton(categoryBar);
        button->setObjectName(QStringLiteral("emojiCategory"));
        button->setAutoRaise(true);
        button->setCheckable(true);
        button->setAutoExclusive(true);
        button->setFocusPolicy(Qt::NoFocus);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        button->setIcon(categoryIcon(def.icon));
        button->setIconSize(QSize(20, 20));
        button->setToolTip(QString::fromUtf8(def.heading));
        button->setAccessibleName(QString::fromUtf8(def.heading));
        button->setProperty("category", QString::fromUtf8(def.id));
        button->setProperty("heading", QString::fromUtf8(def.heading));
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        categoryLayout->addWidget(button);
        categories_.append(button);

        connect(button, &QToolButton::clicked, this, [this] {
            if (search_->text().isEmpty())
                populate({});
            else
                search_->clear();
        });
    }
    categories_.at(1)->setChecked(true);
    layout->addWidget(categoryBar);

    heading_ = new QLabel(this);
    heading_->setObjectName(QStringLiteral("emojiHeading"));
    layout->addWidget(heading_);

    empty_ = new QLabel(this);
    empty_->setObjectName(QStringLiteral("emojiEmpty"));
    empty_->setAlignment(Qt::AlignCenter);
    empty_->setWordWrap(true);
    empty_->hide();

    grid_ = new DiagnosticPickerList("emoji", this);
    grid_->setObjectName(QStringLiteral("emojiGrid"));
    grid_->setViewMode(QListView::IconMode);
    grid_->setUniformItemSizes(true);
    grid_->setGridSize(QSize(40, 40));
    grid_->setIconSize(QSize(1, 1));
    grid_->setResizeMode(QListView::Adjust);
    grid_->setMovement(QListView::Static);
    grid_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    grid_->setSelectionMode(QAbstractItemView::SingleSelection);
    grid_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    grid_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    grid_->setWordWrap(false);
    grid_->setSpacing(0);
    grid_->setMouseTracking(true);
    grid_->viewport()->setMouseTracking(true);
    grid_->setItemDelegate(new EmojiDelegate(grid_));
    grid_->setFont(emojiFont(20));

    layout->addWidget(empty_, 1);
    layout->addWidget(grid_, 1);

    auto* preview = new QWidget(this);
    preview->setObjectName(QStringLiteral("emojiPreview"));
    preview->setFixedHeight(52);
    auto* previewLayout = new QHBoxLayout(preview);
    previewLayout->setContentsMargins(4, 4, 8, 4);
    previewLayout->setSpacing(8);

    previewGlyph_ = new QLabel(preview);
    previewGlyph_->setObjectName(QStringLiteral("emojiPreviewGlyph"));
    previewGlyph_->setFixedWidth(36);
    previewGlyph_->setAlignment(Qt::AlignCenter);
    previewGlyph_->setFont(emojiFont(22));

    previewName_ = new QLabel(tr("Hover an emoji"), preview);
    previewName_->setObjectName(QStringLiteral("emojiPreviewName"));

    previewLayout->addWidget(previewGlyph_);
    previewLayout->addWidget(previewName_, 1);
    layout->addWidget(preview);

    connect(search_, &QLineEdit::textChanged, this, [this](const QString& text) {
        populate(text.trimmed());
    });
    connect(grid_, &QListWidget::itemEntered, this, [this](QListWidgetItem* item) {
        if (!item)
            return;
        showPreview(item->data(Qt::UserRole).toString(),
                    item->data(Qt::UserRole + 1).toString());
    });

    auto emitSelected = [this](QListWidgetItem* item) {
        if (!item)
            return;
        const QString glyph = item->data(Qt::UserRole).toString();
        const QString label = item->data(Qt::UserRole + 1).toString();
        remember(glyph, label);
        showPreview(glyph, label);
        emit characterSelected(glyph);
    };
    connect(grid_, &QListWidget::itemClicked, this, emitSelected);
    connect(grid_, &QListWidget::itemActivated, this, emitSelected);
}

void EmojiPanel::onShown()
{
    if (!populated_)
    {
        populate({});
        populated_ = true;
    }
    search_->setFocus();
    search_->selectAll();
}

QString EmojiPanel::currentCategoryId() const
{
    for (QToolButton* button : categories_)
        if (button->isChecked())
            return button->property("category").toString();
    return QStringLiteral("Smileys & people");
}

QString EmojiPanel::currentHeading() const
{
    for (QToolButton* button : categories_)
        if (button->isChecked())
            return button->property("heading").toString();
    return QStringLiteral("Smileys & people");
}

void EmojiPanel::showPreview(const QString& glyph, const QString& label)
{
    previewGlyph_->setText(glyph);
    previewName_->setText(label);
}

void EmojiPanel::remember(const QString& glyph, const QString& label)
{
    for (int i = 0; i < recent_.size(); ++i)
    {
        if (recent_.at(i).first == glyph)
        {
            recent_.removeAt(i);
            break;
        }
    }
    recent_.prepend({glyph, label});
    while (recent_.size() > kMaxRecent)
        recent_.removeLast();
}

void EmojiPanel::populate(const QString& filter)
{
    grid_->beginPopulation();
    const QString lower = filter.toLower();
    const bool searching = !lower.isEmpty();
    const QString category = currentCategoryId();
    const bool recent = !searching && category == QLatin1String("recent");
    heading_->setText(searching ? tr("Search results") : currentHeading());
    showPreview({}, tr("Hover an emoji"));

    grid_->setUpdatesEnabled(false);
    grid_->clear();

    auto addItem = [this](const QString& glyph, const QString& label) {
        auto* item = new QListWidgetItem(glyph);
        item->setData(Qt::UserRole, glyph);
        item->setData(Qt::UserRole + 1, label);
        item->setToolTip(label);
        item->setTextAlignment(Qt::AlignCenter);
        grid_->addItem(item);
    };

    if (recent)
    {
        for (const auto& entry : recent_)
            addItem(entry.first, entry.second);
    }
    else
    {
        for (std::size_t i = 0; i < data::kEmojiCount; ++i)
        {
            const data::EmojiEntry& entry = data::kEmoji[i];
            const QString entryCategory = QString::fromUtf8(entry.category);
            if (!searching && entryCategory != category)
                continue;

            const QString label = QString::fromUtf8(entry.label);
            if (searching && !label.contains(lower) && !entryCategory.contains(lower))
                continue;

            addItem(QString::fromUtf8(entry.glyph), label);
        }
    }

    const bool isEmpty = grid_->count() == 0;
    empty_->setText(searching ? tr("No matching emojis")
                              : tr("Emoji you use show up here"));
    empty_->setVisible(isEmpty);
    grid_->setVisible(!isEmpty);

    grid_->setUpdatesEnabled(true);
    grid_->endPopulation();
}

} // namespace ui
