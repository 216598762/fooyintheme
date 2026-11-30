/*
 * Classic Dark widgets for fooyin.
 *
 * Part of fooyin-theme (https://github.com/216598762/fooyintheme), GPL-3.0.
 */

#include "classicdarkwidgets.h"

#include <core/application.h>
#include <core/player/playercontroller.h>
#include <core/track.h>
#include <gui/coverprovider.h>
#include <gui/guiconstants.h>
#include <gui/guisettings.h>
#include <gui/guistyleprovider.h>
#include <gui/guiutils.h>
#include <gui/iconloader.h>
#include <gui/internalguisettings.h>
#include "librarytree/librarytreeview.h"
#include "librarytree/librarytreewidget.h"
#include "playlist/playlistview.h"
#include "playlist/playlistwidget.h"
#include <utils/actions/actionmanager.h>
#include <utils/actions/command.h>
#include <utils/settings/settingsmanager.h>
#include <utils/stringutils.h>
#include <utils/utils.h>

#include <QAction>
#include <QDir>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLinearGradient>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QProxyStyle>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QStringList>
#include <QStyleOptionViewItem>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace Fooyin {
namespace {
constexpr int NowPlayingArtSize = 56;
constexpr int CoverArtRadius    = 12;
constexpr int CoverArtMinSize   = 64;

//: The card's black: the playlist paints its rows in it so they match the panel.
constexpr auto CardBackground = "#171717"_L1;

//: The one text grey every row in the library tree and the playlist paints,
//: highlighted or not, so the two lists read as one and cannot drift apart.
constexpr auto ListTextColour = "#D0D0D0"_L1;

//: How long the playlist's scrollbar stays on screen after the last scroll.
constexpr int ScrollbarHideDelay = 800;

//: The highlighted row is a chip inside the row, the way every other selected
//: row in the theme reads, rather than a band across the whole card.
constexpr int HighlightRadius = 8;
constexpr int HighlightInset  = 2;

QLabel* makeLabel(QWidget* parent, const QString& objectName)
{
    auto* label = new QLabel{parent};
    label->setObjectName(objectName);
    return label;
}

//: fooyin paints a highlighted row as a full-width band through the item view
//: primitives; rounding it here keeps the theme's row look inside the playlist.
class RoundedHighlightStyle : public QProxyStyle
{
public:
    RoundedHighlightStyle()
        : QProxyStyle{nullptr}
    {
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                       const QWidget* widget) const override
    {
        // The playlist's selected-row fill is its focus cue; omit Qt's dotted frame.
        if(element == PE_FrameFocusRect) {
            return;
        }

        if(element == PE_PanelItemViewRow || element == PE_PanelItemViewItem) {
            if(const auto* opt = qstyleoption_cast<const QStyleOptionViewItem*>(option)) {
                // The selection comes from the palette, the playing (and disabled)
                // rows from a background brush; both are the same chip.
                const bool selected = opt->state.testFlag(QStyle::State_Selected);
                const bool tinted   = opt->backgroundBrush.style() != Qt::NoBrush;

                if(selected || tinted) {
                    const QColor colour = tinted ? opt->backgroundBrush.color()
                                                 : opt->palette.color(QPalette::Highlight);

                    if(colour.isValid() && colour.alpha() > 0) {
                        const QRectF band = QRectF{opt->rect}.adjusted(HighlightInset, HighlightInset,
                                                                       -HighlightInset, -HighlightInset);

                        painter->save();
                        painter->setRenderHint(QPainter::Antialiasing);
                        painter->setPen(Qt::NoPen);
                        painter->setBrush(colour);
                        painter->drawRoundedRect(band, HighlightRadius, HighlightRadius);
                        painter->restore();
                        return;
                    }
                }
            }
        }

        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }
};

//: fooyin's library delegate asks the style for the selected-row fill across the
//: whole item, so a tree row's highlight also covers the indent and branch arrow
//: to the left of its text. Painting the chip from the text outwards keeps the
//: highlight on the row's text, the same shape the playlist uses.
class TextHighlightStyle : public QProxyStyle
{
public:
    TextHighlightStyle()
        : QProxyStyle{nullptr}
    {
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                       const QWidget* widget) const override
    {
        if(element == PE_PanelItemViewRow) {
            if(const auto* opt = qstyleoption_cast<const QStyleOptionViewItem*>(option)) {
                // The row-wide band starts at the indent; the chip below replaces it.
                if(opt->state.testFlag(QStyle::State_Selected)) {
                    return;
                }
            }
        }

        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }

    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                     const QWidget* widget) const override
    {
        if(element == CE_ItemViewItem) {
            if(const auto* opt = qstyleoption_cast<const QStyleOptionViewItem*>(option)) {
                if(opt->state.testFlag(QStyle::State_Selected)) {
                    // The text area is where the delegate draws the row's text, so
                    // starting the chip there leaves the branch arrow and indent
                    // unhighlighted. The delegate also insets that rect by the focus
                    // frame margin on both sides before painting, so the chip follows
                    // the same shift to line up with the first pixel of the text.
                    QStyleOptionViewItem textOption{*opt};
                    const QRect textArea = subElementRect(SE_ItemViewItemText, &textOption, widget);
                    const int textMargin = pixelMetric(PM_FocusFrameHMargin, nullptr, widget) * 2;
                    const QColor colour  = opt->palette.color(QPalette::Highlight);

                    if(textArea.isValid() && colour.isValid() && colour.alpha() > 0) {
                        QRectF chip{QRectF{opt->rect}.adjusted(HighlightInset, HighlightInset, -HighlightInset,
                                                               -HighlightInset)};
                        chip.setLeft(std::max(chip.left(), qreal(textArea.left() + textMargin) - HighlightInset));

                        if(chip.width() > 0) {
                            painter->save();
                            painter->setRenderHint(QPainter::Antialiasing);
                            painter->setPen(Qt::NoPen);
                            painter->setBrush(colour);
                            painter->drawRoundedRect(chip, HighlightRadius, HighlightRadius);
                            painter->restore();
                        }

                        // The fill is this tree's selection cue: skip the full-width
                        // panel and Qt's focus frame.
                        return;
                    }
                }
            }
        }

        QProxyStyle::drawControl(element, option, painter, widget);
    }
};

//: A playlist scrollbar is invisible until the list is actually scrolled, but keeps
//: its lane so the rows never shift sideways when the handle comes back.
QString scrollBarStyle(bool visible)
{
    const QString handle = visible ? u"#505050"_s : u"transparent"_s;

    return uR"(
        QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
        QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
        QScrollBar::handle:vertical { background: %1; min-height: 28px; border-radius: 5px; }
        QScrollBar::handle:horizontal { background: %1; min-width: 28px; border-radius: 5px; }
        QScrollBar::handle:hover { background: %2; }
        QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
        QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
    )"_s.arg(handle, visible ? u"#7D7D7D"_s : handle);
}

//: The brand tile from the mockup: a rounded square in the theme's accent
//: gradient with a white note mark. Painted rather than loaded so it keeps its
//: shape at any size and stays legible on the gradient.
class ClassicBrandMark : public QWidget
{
public:
    explicit ClassicBrandMark(QWidget* parent = nullptr)
        : QWidget{parent}
    {
        setObjectName(u"classicBrandMark"_s);
        setFixedSize(26, 26);
    }

    [[nodiscard]] QSize sizeHint() const override { return {26, 26}; }

protected:
    void paintEvent(QPaintEvent* /*event*/) override
    {
        QPainter painter{this};
        painter.setRenderHint(QPainter::Antialiasing);

        QLinearGradient gradient(0, 0, width(), height());
        gradient.setColorAt(0.0, QColor{u"#75B5AA"_s});
        gradient.setColorAt(1.0, QColor{u"#AA759F"_s});

        QPainterPath tile;
        tile.addRoundedRect(QRectF{rect()}.adjusted(0.5, 0.5, -0.5, -0.5), 7, 7);
        painter.fillPath(tile, gradient);

        const QColor mark{u"#F5F5F5"_s};
        const qreal headX = width() * 0.30;
        const qreal headY = height() * 0.69;
        const qreal stemX = headX + width() * 0.105;

        painter.setPen(QPen{mark, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin});
        painter.setBrush(mark);
        painter.drawEllipse(QPointF{headX, headY}, width() * 0.11, height() * 0.095);
        painter.drawLine(QPointF{stemX, headY}, QPointF{stemX, height() * 0.27});

        QPainterPath flag;
        flag.moveTo(stemX, height() * 0.27);
        flag.cubicTo(width() * 0.52, height() * 0.30, width() * 0.66, height() * 0.40, width() * 0.64,
                     height() * 0.54);
        flag.cubicTo(width() * 0.58, height() * 0.41, width() * 0.46, height() * 0.38, stemX,
                     height() * 0.38);
        flag.closeSubpath();
        painter.fillPath(flag, mark);
    }
};

QWidget* createClassicBrand(QWidget* parent)
{
    auto* brand = new QWidget{parent};
    brand->setObjectName(u"classicBrand"_s);
    brand->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);

    auto* layout = new QHBoxLayout{brand};
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(new ClassicBrandMark{brand}, 0, Qt::AlignVCenter);

    auto* name = makeLabel(brand, u"classicBrandName"_s);
    name->setText(u"fooyin"_s);
    layout->addWidget(name, 0, Qt::AlignVCenter);

    return brand;
}

//: An empty widget with an expanding policy: QToolBarLayout gives it the
//: toolbar's spare width, so the items on either side move apart.
QWidget* createClassicSpacer(QWidget* parent)
{
    auto* spacer = new QWidget{parent};
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    return spacer;
}

QWidget* createClassicTitleIcons(ActionManager* actionManager, QWidget* parent)
{
    auto* icons = new QWidget{parent};
    icons->setObjectName(u"classicTitleIcons"_s);
    icons->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);

    auto* layout = new QHBoxLayout{icons};
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);

    const auto addButton = [&](const auto& commandId, const char* iconName) {
        auto* button = new QToolButton{icons};
        button->setObjectName(u"classicTitleButton"_s);
        button->setAutoRaise(true);
        button->setIconSize(QSize{16, 16});
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);

        if(auto* command = actionManager->command(commandId)) {
            auto* action = command->action();
            // The bar is icon-only, so an action without an icon gets the theme
            // icon for both the button and its menu entry.
            if(action->icon().isNull()) {
                Gui::setThemeIcon(action, iconName);
            }
            button->setDefaultAction(action);
        }
        else {
            Gui::setThemeIcon(button, iconName);
        }

        layout->addWidget(button, 0, Qt::AlignVCenter);
    };

    addButton(Constants::Actions::SearchPlaylist, Constants::Icons::Search);
    addButton(Constants::Actions::LayoutEditing, Constants::Icons::LayoutEditing);
    addButton(Constants::Actions::Settings, Constants::Icons::Settings);

    return icons;
}

} // namespace

void applyClassicTitleBar(QToolBar* toolbar, QAction* menuAction, ActionManager* actionManager)
{
    if(!toolbar || !menuAction || !actionManager) {
        return;
    }

    // The menu bar keeps its own toolbar item: the item's widget action owns the
    // bar, so moving it into another layout and removing the action would hide
    // it, detach it from every parent, and leave the action pointing at it.
    // A floor rather than a fixed height: the mockup's 44 px, but the bar can
    // still grow if a style or font needs more room than that.
    toolbar->setMinimumHeight(44);
    toolbar->setFloatable(false);
    toolbar->setMovable(false);
    // A toolbar that is allowed in another area could be dragged there when
    // toolbars are unlocked; the title bar belongs to the top row only.
    toolbar->setAllowedAreas(Qt::TopToolBarArea);
    toolbar->setIconSize(QSize{16, 16});
    toolbar->setToolButtonStyle(Qt::ToolButtonIconOnly);

    // Brand and a spacer before the menu bar's item, a matching spacer and the
    // quick actions after it: the two spacers share the spare width, which
    // centres the menus between the brand and the buttons.
    toolbar->insertWidget(menuAction, createClassicBrand(toolbar));
    toolbar->insertWidget(menuAction, createClassicSpacer(toolbar));
    toolbar->addWidget(createClassicSpacer(toolbar));
    toolbar->addWidget(createClassicTitleIcons(actionManager, toolbar));
}


/* --------------------------------------------------------- cover art */

class ClassicCoverArt : public QWidget
{
public:
    explicit ClassicCoverArt(QWidget* parent = nullptr)
        : QWidget{parent}
    {
        setObjectName(u"cdArtworkLarge"_s);
        setAttribute(Qt::WA_TranslucentBackground);

        QSizePolicy policy{QSizePolicy::Expanding, QSizePolicy::Preferred};
        policy.setHeightForWidth(true);
        setSizePolicy(policy);

        setMinimumSize(CoverArtMinSize, CoverArtMinSize);
    }

    void setCover(const QPixmap& cover)
    {
        m_cover = cover;
        update();
    }

    [[nodiscard]] bool hasHeightForWidth() const override { return true; }
    [[nodiscard]] int heightForWidth(int width) const override { return width; }
    [[nodiscard]] QSize sizeHint() const override { return QSize{220, 220}; }
    [[nodiscard]] QSize minimumSizeHint() const override { return QSize{CoverArtMinSize, CoverArtMinSize}; }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QWidget::resizeEvent(event);

        // Pin the height to the width so the square is exact even if a layout
        // hands back a taller slot than heightForWidth() asked for.
        if(height() != width()) {
            setFixedHeight(width());
        }
    }

    void paintEvent(QPaintEvent* /*event*/) override
    {
        QPainter painter{this};
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);

        // Always a square, centred in whatever the panel gives us, so the artwork
        // never stretches and both edges of the panel stay filled when it is wider.
        const qreal side = std::min(width(), height());
        const QRectF area{(width() - side) / 2.0, (height() - side) / 2.0, side, side};

        QPainterPath clip;
        clip.addRoundedRect(area, CoverArtRadius, CoverArtRadius);
        painter.setClipPath(clip);
        painter.fillRect(area, QColor(u"#202020"_s));

        if(m_cover.isNull() || side <= 0.0) {
            return;
        }

        const qreal dpr = devicePixelRatioF();
        const int pixels = std::max(1, qRound(side * dpr));

        QPixmap scaled = m_cover.scaled(pixels, pixels, Qt::KeepAspectRatioByExpanding,
                                        Qt::SmoothTransformation);
        scaled.setDevicePixelRatio(dpr);

        // KeepAspectRatioByExpanding overshoots in one direction: centre the crop.
        painter.drawPixmap(QPointF{area.x() + (side - scaled.width() / dpr) / 2.0,
                                   area.y() + (side - scaled.height() / dpr) / 2.0},
                           scaled);
    }

private:
    QPixmap m_cover;
};

/* --------------------------------------------------- elided value label */

class ClassicElidedLabel : public QLabel
{
public:
    explicit ClassicElidedLabel(QWidget* parent = nullptr)
        : QLabel{parent}
    {
        setTextFormat(Qt::PlainText);
        setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    }

    void setFullText(const QString& text)
    {
        m_full = text;
        setToolTip(text);
        elide();
    }

    [[nodiscard]] QSize minimumSizeHint() const override
    {
        QSize hint = QLabel::minimumSizeHint();
        hint.setWidth(24);
        return hint;
    }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QLabel::resizeEvent(event);
        elide();
    }

private:
    void elide()
    {
        const int available = contentsRect().width();
        QLabel::setText(available > 0 ? fontMetrics().elidedText(m_full, Qt::ElideMiddle, available) : m_full);
    }

    QString m_full;
};

/* ------------------------------------------------------ now playing card */

ClassicNowPlayingCard::ClassicNowPlayingCard(PlayerController* player, CoverProvider* cover, QWidget* parent)
    : FyWidget{parent}
    , m_player{player}
    , m_cover{cover}
    , m_artwork{new ClassicCoverArt{this}}
    , m_title{makeLabel(this, u"cdCardTitle"_s)}
    , m_subtitle{makeLabel(this, u"cdCardSubtitle"_s)}
{
    setObjectName(u"classicNowPlayingCard"_s);

    m_title->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_title->setWordWrap(true);
    m_subtitle->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_subtitle->setWordWrap(true);

    auto* separator = new QFrame{this};
    separator->setObjectName(u"cdSeparator"_s);
    separator->setFrameShape(QFrame::HLine);
    separator->setFixedHeight(1);

    auto* details = new QWidget;
    details->setObjectName(u"cdDetails"_s);
    details->setAutoFillBackground(false);

    auto* detailsLayout = new QVBoxLayout{details};
    detailsLayout->setContentsMargins(0, 0, 0, 0);
    detailsLayout->setSpacing(10);

    const auto addSection = [&](const QString& title) {
        auto* section = new QWidget{details};
        section->setObjectName(u"cdDetailSection"_s);

        auto* layout = new QVBoxLayout{section};
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(3);

        auto* heading = makeLabel(section, u"cdDetailHeading"_s);
        heading->setText(title);
        layout->addWidget(heading);

        detailsLayout->addWidget(section);
        m_sections.append(section);
        return layout;
    };

    const auto addRow = [this](QVBoxLayout* section, const QString& key, const QString& name) {
        auto* row = new QWidget{section->parentWidget()};
        row->setObjectName(u"cdDetailRow"_s);

        auto* layout = new QHBoxLayout{row};
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(10);

        auto* label = makeLabel(row, u"cdDetailLabel"_s);
        label->setText(name);
        label->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
        label->setMinimumWidth(100);

        auto* value = new ClassicElidedLabel{row};
        value->setObjectName(u"cdDetailValue"_s);

        layout->addWidget(label, 0, Qt::AlignTop);
        layout->addWidget(value, 1);

        section->addWidget(row);
        row->hide();
        m_details.insert(key, value);
    };

    QVBoxLayout* section = addSection(tr("METADATA"));
    addRow(section, u"albumArtist"_s, tr("Album Artist"));
    addRow(section, u"date"_s, tr("Date"));
    addRow(section, u"genre"_s, tr("Genre"));
    addRow(section, u"trackNumber"_s, tr("Track Number"));

    section = addSection(tr("LOCATION"));
    addRow(section, u"fileName"_s, tr("File Name"));
    addRow(section, u"folder"_s, tr("Folder"));
    addRow(section, u"filePath"_s, tr("File Path"));
    addRow(section, u"fileSize"_s, tr("File Size"));
    addRow(section, u"lastModified"_s, tr("Last Modified"));
    addRow(section, u"created"_s, tr("Created"));
    addRow(section, u"added"_s, tr("Added"));

    section = addSection(tr("GENERAL"));
    addRow(section, u"duration"_s, tr("Duration"));
    addRow(section, u"samples"_s, tr("Samples"));
    addRow(section, u"channels"_s, tr("Channels"));
    addRow(section, u"bitDepth"_s, tr("Bit Depth"));
    addRow(section, u"bitrate"_s, tr("Bitrate"));
    addRow(section, u"sampleRate"_s, tr("Sample Rate"));
    addRow(section, u"codec"_s, tr("Codec"));
    addRow(section, u"tagTypes"_s, tr("Tag Types"));

    detailsLayout->addStretch();

    // A rail can be shorter than the listing, so it scrolls rather than clipping
    // rows; the scrollbar only appears when it has to.
    auto* scroll = new QScrollArea{this};
    scroll->setObjectName(u"cdDetailsScroll"_s);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(details);
    scroll->viewport()->setAutoFillBackground(false);

    auto* root = new QVBoxLayout{this};
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(10);
    root->addWidget(m_artwork);
    root->addWidget(m_title);
    root->addWidget(m_subtitle);
    root->addWidget(separator);
    root->addWidget(scroll, 1);

    QObject::connect(m_player, &PlayerController::currentTrackChanged, this, &ClassicNowPlayingCard::updateTrack);
    QObject::connect(m_player, &PlayerController::currentTrackUpdated, this, &ClassicNowPlayingCard::updateTrack);
    QObject::connect(m_cover, &CoverProvider::coverAdded, this, [this](const Track& track) { updateCover(track); });

    updateTrack(m_player->currentTrack());
}

QString ClassicNowPlayingCard::name() const
{
    return tr("Now Playing");
}

QString ClassicNowPlayingCard::layoutName() const
{
    return u"ClassicNowPlayingCard"_s;
}

void ClassicNowPlayingCard::setDetail(const QString& key, const QString& text)
{
    auto* value = m_details.value(key);
    if(!value) {
        return;
    }

    value->setFullText(text);

    if(QWidget* row = value->parentWidget()) {
        row->setVisible(!text.isEmpty());
    }
}

void ClassicNowPlayingCard::refreshSections()
{
    for(QWidget* section : m_sections) {
        auto* layout = qobject_cast<QVBoxLayout*>(section->layout());
        if(!layout) {
            continue;
        }

        bool hasRow = false;
        for(int i = 1; i < layout->count(); ++i) {
            const auto* row = layout->itemAt(i)->widget();
            if(row && !row->isHidden()) {
                hasRow = true;
                break;
            }
        }

        section->setVisible(hasRow);
    }
}

void ClassicNowPlayingCard::updateTrack(const Track& track)
{
    if(!track.isValid()) {
        m_title->setText(tr("Nothing playing"));
        m_subtitle->clear();
        m_subtitle->hide();

        for(QWidget* section : m_sections) {
            section->hide();
        }

        m_artwork->setCover({});
        return;
    }

    const QString title = track.title();
    m_title->setText(title.isEmpty() ? track.filename() : title);

    QStringList subtitle;
    if(const QString artists = track.artistsJoined(u", "_s); !artists.isEmpty()) {
        subtitle.append(artists);
    }
    if(const QString album = track.album(); !album.isEmpty()) {
        subtitle.append(album);
    }

    m_subtitle->setText(subtitle.join(u" · "_s));
    m_subtitle->setVisible(!subtitle.isEmpty());

    // Metadata: artist, title and album are the header above.
    setDetail(u"albumArtist"_s, track.albumArtistsJoined(u", "_s));
    setDetail(u"date"_s, track.date());
    setDetail(u"genre"_s, track.genresJoined(u", "_s));
    setDetail(u"trackNumber"_s, track.trackNumber());

    // Location.
    const bool isLocalFile = !track.isRemote() && !track.isVirtual();
    const QString path = isLocalFile ? QDir::toNativeSeparators(track.path()) : track.path();
    const QString filepath = isLocalFile ? QDir::toNativeSeparators(track.prettyFilepath()) : track.prettyFilepath();

    setDetail(u"fileName"_s, track.filename());
    setDetail(u"folder"_s, path);
    setDetail(u"filePath"_s, filepath);
    setDetail(u"fileSize"_s, track.fileSize() > 0 ? Utils::formatFileSize(track.fileSize(), true) : QString{});
    setDetail(u"lastModified"_s, track.lastModified() > 0 ? Utils::formatTimeMs(track.lastModified()) : QString{});
    setDetail(u"created"_s, isLocalFile && track.createdTime() > 0 ? Utils::formatTimeMs(track.createdTime()) : QString{});
    setDetail(u"added"_s, track.addedTime() > 0 ? Utils::formatTimeMs(track.addedTime()) : QString{});

    // General.
    setDetail(u"duration"_s, track.duration() > 0 ? Utils::msToString(track.duration()) : QString{});
    setDetail(u"samples"_s, track.sampleFrames() > 0 ? QLocale{}.toString(qulonglong(track.sampleFrames())) : QString{});
    setDetail(u"channels"_s, track.channels() > 0 ? QString::number(track.channels()) : QString{});
    setDetail(u"bitDepth"_s, track.bitDepth() > 0 ? QString::number(track.bitDepth()) : QString{});
    setDetail(u"bitrate"_s, track.bitrate() > 0 ? tr("%1 kbps").arg(track.bitrate()) : QString{});
    setDetail(u"sampleRate"_s, track.sampleRate() > 0 ? tr("%1 Hz").arg(track.sampleRate()) : QString{});
    setDetail(u"codec"_s, !track.codec().isEmpty() ? track.codec() : track.extension().toUpper());
    setDetail(u"tagTypes"_s, track.tagType(u" | "_s));

    refreshSections();
    updateCover(track);
}

void ClassicNowPlayingCard::updateCover(const Track& track)
{
    const Track current = m_player->currentTrack();
    if(!track.isValid() || !current.isValid() || track.id() != current.id()) {
        return;
    }

    const int side = std::max(1, m_artwork->width());
    m_artwork->setCover(m_cover->trackCoverThumbnail(track, QSize{side, side}));
}

/* -------------------------------------------------------- playlist card */

ClassicPlaylist::ClassicPlaylist(ActionManager* actionManager, PlaylistInteractor* playlistInteractor,
                                 TrackSelectionController* selection, CoverProvider* cover, Application* core,
                                 GuiStyleProvider* styleProvider, QWidget* parent)
    : FyWidget{parent}
    , m_core{core}
    , m_playlist{PlaylistWidget::createMainPlaylist(actionManager, playlistInteractor, selection, cover, core,
                                                    styleProvider, this)}
    , m_search{new QLineEdit{this}}
    , m_scrollHideTimer{new QTimer{this}}
{
    setObjectName(u"classicPlaylist"_s);

    m_search->setObjectName(u"cdPlaylistSearch"_s);
    m_search->setPlaceholderText(tr("Search library…"));
    m_search->setClearButtonEnabled(true);

    if(m_playlist) {
        // The mockup has plain rows with a single highlight, not banded rows.
        m_playlist->setAlternatingRowColors(false);
        m_playlist->setObjectName(u"cdPlaylistBody"_s);

        QObject::connect(m_search, &QLineEdit::textChanged, this, [this](const QString& text) {
            if(m_playlist) {
                m_playlist->searchEvent(SearchRequest{text});
            }
        });
    }

    auto* root = new QVBoxLayout{this};
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(10);
    root->addWidget(m_search);
    root->addWidget(m_playlist, 1);

    m_scrollHideTimer->setSingleShot(true);
    m_scrollHideTimer->setInterval(ScrollbarHideDelay);
    QObject::connect(m_scrollHideTimer, &QTimer::timeout, this, &ClassicPlaylist::hideScrollbars);

    applyCardAppearance();

    // fooyin pushes the resolved style's palette onto the view again whenever the
    // theme or the row colours change, which puts the rows back on the window
    // black; the card's palette is restored after it has done so.
    if(styleProvider) {
        styleProvider->subscribe(this, [this](const ResolvedAppStyle&) { applyCardAppearance(); }, false);
    }
}

QString ClassicPlaylist::name() const
{
    return tr("Playlist");
}

QString ClassicPlaylist::layoutName() const
{
    return u"ClassicPlaylist"_s;
}

void ClassicPlaylist::saveLayoutData(QJsonObject& layout)
{
    if(m_playlist) {
        m_playlist->saveLayoutData(layout);
    }
}

void ClassicPlaylist::loadLayoutData(const QJsonObject& layout)
{
    if(m_playlist) {
        m_playlist->loadLayoutData(layout);
        // A saved layout carries the playlist's own settings; the card never bands.
        m_playlist->setAlternatingRowColors(false);
    }
}

void ClassicPlaylist::finalise()
{
    // The layout system finalises each widget it creates; the embedded playlist
    // is not part of the layout tree, so it would otherwise never connect to the
    // playlist controller and would sit on its "Loading playlist…" text forever.
    if(m_finalised) {
        return;
    }
    m_finalised = true;

    if(m_playlist) {
        m_playlist->finalise();
        // The current playlist may have been restored before this embedded widget
        // connected to playlistsLoaded; explicitly catch up with the controller.
        m_playlist->resetModel();
    }

    // The playlist reloads its view while finalising, so the card's colours are
    // re-applied here rather than only in the constructor.
    applyCardAppearance();
}

void ClassicPlaylist::applyCardAppearance()
{
    auto* view = m_playlist ? m_playlist->findChild<PlaylistView*>() : nullptr;
    if(!view) {
        return;
    }

    // The playlist widget may restore its view config during finalisation; apply
    // the card's unbanded row treatment directly to the view after that restore.
    view->viewport()->setObjectName(u"cdPlaylistViewport"_s);
    view->setAlternatingRowColors(false);

    // The selection takes the blue the track list already uses for the playing row,
    // so the two highlights agree even when that colour is changed in fooyin's
    // settings; the theme's accent is only the fallback.
    QColor selection;
    if(m_core && m_core->settingsManager()) {
        selection = m_core->settingsManager()
                        ->value<Settings::Gui::Internal::PlaylistPlayingRowColour>()
                        .value<QColor>();
    }
    if(!selection.isValid()) {
        selection = Gui::defaultPlayingRowColour();
    }

    // The view paints itself, and every row, from the palette: the card's black so
    // the rows blend into the panel, and the playing row's blue for the selection.
    // A style sheet cannot do this, because the view fills its viewport with the
    // palette base itself after the style sheet has drawn the background.
    const QColor card{QString::fromLatin1(CardBackground)};

    QPalette palette = view->palette();
    palette.setColor(QPalette::Base, card);
    palette.setColor(QPalette::AlternateBase, card);
    palette.setColor(QPalette::Window, card);
    // Every row takes the lists' shared text grey, selected or not, so the
    // playlist matches the library tree exactly.
    const QColor rowText{QString::fromLatin1(ListTextColour)};
    palette.setColor(QPalette::Text, rowText);
    palette.setColor(QPalette::Inactive, QPalette::Text, rowText);
    palette.setColor(QPalette::Highlight, selection);
    palette.setColor(QPalette::Inactive, QPalette::Highlight, selection);
    // A highlighted row keeps that same grey rather than brightening, so the
    // track's name reads exactly like a name in the library tree.
    palette.setColor(QPalette::HighlightedText, rowText);
    palette.setColor(QPalette::Inactive, QPalette::HighlightedText, rowText);
    view->setPalette(palette);
    view->viewport()->setPalette(palette);
    view->viewport()->setAutoFillBackground(true);

    // The theme's own stylesheet owns the view's style, so the row rounding is a
    // proxy over whatever style the view ends up with.
    if(view->style() != m_roundedStyle) {
        auto* style = new RoundedHighlightStyle;
        style->setParent(view);
        view->setStyle(style);
        m_roundedStyle = style;
    }

    if(auto* header = view->header()) {
        QPalette headerPalette = header->palette();
        headerPalette.setColor(QPalette::Base, card);
        headerPalette.setColor(QPalette::Window, card);
        header->setPalette(headerPalette);
    }

    for(QScrollBar* bar : {view->verticalScrollBar(), view->horizontalScrollBar()}) {
        if(!bar || m_scrollbars.contains(bar)) {
            continue;
        }

        m_scrollbars.append(bar);
        bar->installEventFilter(this);
        bar->setStyleSheet(scrollBarStyle(false));

        QObject::connect(bar, &QScrollBar::valueChanged, this, &ClassicPlaylist::revealScrollbars);
        QObject::connect(bar, &QScrollBar::sliderPressed, this, &ClassicPlaylist::revealScrollbars);
    }
}

void ClassicPlaylist::revealScrollbars()
{
    if(m_scrollbars.isEmpty()) {
        return;
    }

    if(!m_scrollbarsVisible) {
        m_scrollbarsVisible = true;
        for(QScrollBar* bar : std::as_const(m_scrollbars)) {
            bar->setStyleSheet(scrollBarStyle(true));
        }
    }

    m_scrollHideTimer->start();
}

void ClassicPlaylist::hideScrollbars()
{
    if(!m_scrollbarsVisible) {
        return;
    }

    m_scrollbarsVisible = false;
    for(QScrollBar* bar : std::as_const(m_scrollbars)) {
        bar->setStyleSheet(scrollBarStyle(false));
    }
}

bool ClassicPlaylist::eventFilter(QObject* watched, QEvent* event)
{
    // Reaching for the scrollbar brings it back, so it stays usable while hidden.
    if(m_scrollbars.contains(qobject_cast<QScrollBar*>(watched))) {
        if(event->type() == QEvent::Enter) {
            revealScrollbars();
        }
        else if(event->type() == QEvent::Leave) {
            m_scrollHideTimer->start();
        }
    }

    return FyWidget::eventFilter(watched, event);
}

void ClassicPlaylist::paintEvent(QPaintEvent* /*event*/)
{
    QPainter painter{this};
    painter.setRenderHint(QPainter::Antialiasing);

    // Same 12 px rounding as the rail's cover, with the content inset so nothing
    // paints over the corners.
    QPainterPath path;
    path.addRoundedRect(QRectF{rect()}.adjusted(0.5, 0.5, -0.5, -0.5), CoverArtRadius, CoverArtRadius);
    painter.fillPath(path, QColor{QString::fromLatin1(CardBackground)});
    painter.strokePath(path, QColor(u"#292929"_s));
}

/* --------------------------------------------------- library sidebar */

ClassicLibrarySidebar::ClassicLibrarySidebar(ActionManager* actionManager, PlaylistController* playlistController,
                                             TrackSelectionController* selection, LibraryTreeController* controller,
                                             Application* core, CoverRepository* coverRepository,
                                             GuiStyleProvider* styleProvider, QWidget* parent)
    : FyWidget{parent}
    , m_core{core}
    , m_tree{new LibraryTreeWidget{actionManager, playlistController, selection, controller, core, coverRepository,
                                   styleProvider, this}}
    , m_view{nullptr}
{
    setObjectName(u"classicLibrarySidebar"_s);
    m_tree->setObjectName(u"cdLibraryTree"_s);

    // fooyin's own library tree, without the parts the rail has no room for: the
    // header row and the grouping selector. What is left is the list itself.
    LibraryTreeWidget::ConfigData config = m_tree->currentConfig();
    config.showHeader                    = false;
    config.showControls                  = false;
    m_tree->applyConfig(config);

    m_view = m_tree->findChild<LibraryTreeView*>();
    if(m_view) {
        // The row highlight is painted by the tree's delegate through the style:
        // shape it there so it starts at the text, not at the branch indent.
        auto* style = new TextHighlightStyle;
        style->setParent(m_view);
        m_view->setStyle(style);
    }

    applyTreePalette(m_view ? m_view->palette() : QPalette{});

    // The tree subscribes to the resolved style itself and puts the window black
    // back on the view; this runs after it and restores the card's colour, so the
    // listed tracks sit on the same black as the panel.
    if(styleProvider) {
        styleProvider->subscribe(this, [this](const ResolvedAppStyle& style) { applyTreePalette(style.palette); });
    }

    auto* heading = makeLabel(this, u"cdLibraryHeading"_s);
    heading->setText(tr("LIBRARY"));

    auto* root = new QVBoxLayout{this};
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(10);
    root->addWidget(heading);
    root->addWidget(m_tree, 1);
}

QString ClassicLibrarySidebar::name() const
{
    return tr("Library Sidebar");
}

QString ClassicLibrarySidebar::layoutName() const
{
    return u"ClassicLibrarySidebar"_s;
}

void ClassicLibrarySidebar::applyTreePalette(const QPalette& palette)
{
    if(!m_view) {
        return;
    }

    // The selected row takes the playlist's selection colour, so both lists
    // highlight the same blue even when it is changed in fooyin's settings.
    QColor selection;
    if(m_core && m_core->settingsManager()) {
        selection = m_core->settingsManager()
                        ->value<Settings::Gui::Internal::PlaylistPlayingRowColour>()
                        .value<QColor>();
    }
    if(!selection.isValid()) {
        selection = Gui::defaultPlayingRowColour();
    }

    // The list is the card's black, not the window's, so it blends into the panel.
    QPalette treePalette{palette};
    const QColor card{QString::fromLatin1(CardBackground)};
    treePalette.setColor(QPalette::Base, card);
    treePalette.setColor(QPalette::AlternateBase, card);
    treePalette.setColor(QPalette::Highlight, selection);
    treePalette.setColor(QPalette::Inactive, QPalette::Highlight, selection);
    // The rows use the same shared grey as the playlist's, highlighted or not,
    // so no text in either list is brighter than the next.
    const QColor rowText{QString::fromLatin1(ListTextColour)};
    treePalette.setColor(QPalette::Text, rowText);
    treePalette.setColor(QPalette::Inactive, QPalette::Text, rowText);
    treePalette.setColor(QPalette::HighlightedText, rowText);
    treePalette.setColor(QPalette::Inactive, QPalette::HighlightedText, rowText);

    m_view->setViewPalette(treePalette);
}

void ClassicLibrarySidebar::paintEvent(QPaintEvent* /*event*/)
{
    QPainter painter{this};
    painter.setRenderHint(QPainter::Antialiasing);

    // The same rounded card as the playlist: 12 px corners with a hairline border,
    // the contents inset so nothing paints over them.
    QPainterPath path;
    path.addRoundedRect(QRectF{rect()}.adjusted(0.5, 0.5, -0.5, -0.5), CoverArtRadius, CoverArtRadius);
    painter.fillPath(path, QColor{QString::fromLatin1(CardBackground)});
    painter.strokePath(path, QColor(u"#292929"_s));
}
} // namespace Fooyin
