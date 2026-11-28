/*
 * Classic Dark widgets for fooyin.
 *
 * Part of fooyin-theme (https://github.com/216598762/fooyintheme), GPL-3.0.
 */

#include "classicdarkwidgets.h"

#include <core/application.h>
#include <core/library/musiclibrary.h>
#include <core/player/playercontroller.h>
#include <core/track.h>
#include <gui/coverprovider.h>
#include <gui/guiutils.h>
#include <gui/internalguisettings.h>
#include <gui/layout/editablelayout.h>
#include "playlist/playlistview.h"
#include "playlist/playlistwidget.h"
#include <utils/settings/settingsmanager.h>
#include <utils/stringutils.h>
#include <utils/utils.h>

#include <QDir>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QStringList>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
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

//: How long the playlist's scrollbar stays on screen after the last scroll.
constexpr int ScrollbarHideDelay = 800;

QLabel* makeLabel(QWidget* parent, const QString& objectName)
{
    auto* label = new QLabel{parent};
    label->setObjectName(objectName);
    return label;
}

//: Values passed to fooyin's query language are quoted the way its own query
//: builder quotes them.
QString quotedValue(QString value)
{
    value.replace(uR"(\)"_s, uR"(\\)"_s);
    value.replace(uR"(")"_s, uR"(\")"_s);
    return uR"("%1")"_s.arg(value);
}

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

QStringList sortedKeys(const QHash<QString, int>& values)
{
    QStringList keys = values.keys();
    std::sort(keys.begin(), keys.end(), [](const QString& first, const QString& second) {
        return first.compare(second, Qt::CaseInsensitive) < 0;
    });
    return keys;
}
} // namespace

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

    // A style sheet set on the view outranks the theme's, which paints every view
    // with the window background and the accent selection; here the rows take the
    // card's black and the selection the playing row's blue.
    const QString selectionCss = u"rgba(%1, %2, %3, %4)"_s.arg(selection.red())
                                     .arg(selection.green())
                                     .arg(selection.blue())
                                     .arg(selection.alphaF(), 0, 'f', 3);

    view->setStyleSheet(uR"(
        #PlaylistView {
            background-color: %1;
            alternate-background-color: %1;
            selection-background-color: %2;
            selection-color: #F5F5F5;
        }
    )"_s.arg(QString::fromLatin1(CardBackground), selectionCss));

    const QColor card{QString::fromLatin1(CardBackground)};

    QPalette palette = view->palette();
    palette.setColor(QPalette::Base, card);
    palette.setColor(QPalette::AlternateBase, card);
    palette.setColor(QPalette::Highlight, selection);
    palette.setColor(QPalette::Inactive, QPalette::Highlight, selection);
    view->setPalette(palette);
    view->viewport()->setPalette(palette);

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

ClassicLibrarySidebar::ClassicLibrarySidebar(MusicLibrary* library, EditableLayout* layout, QWidget* parent)
    : FyWidget{parent}
    , m_library{library}
    , m_layout{layout}
    , m_tree{new QTreeWidget{this}}
    , m_rebuildTimer{new QTimer{this}}
{
    setObjectName(u"classicLibrarySidebar"_s);

    auto* heading = makeLabel(this, u"cdLibraryHeading"_s);
    heading->setText(tr("LIBRARY"));

    m_tree->setObjectName(u"cdLibraryTree"_s);
    m_tree->setColumnCount(2);
    m_tree->setHeaderHidden(true);
    m_tree->setRootIsDecorated(true);
    m_tree->setUniformRowHeights(true);
    m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tree->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_tree->setFrameShape(QFrame::NoFrame);
    m_tree->setTextElideMode(Qt::ElideRight);

    auto* root = new QVBoxLayout{this};
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(6);
    root->addWidget(heading);
    root->addWidget(m_tree, 1);

    QObject::connect(m_tree, &QTreeWidget::itemClicked, this, &ClassicLibrarySidebar::handleItemClicked);

    m_rebuildTimer->setSingleShot(true);
    m_rebuildTimer->setInterval(0);
    QObject::connect(m_rebuildTimer, &QTimer::timeout, this, &ClassicLibrarySidebar::rebuild);

    if(m_library) {
        const auto schedule = [this]() { scheduleRebuild(); };
        QObject::connect(m_library, &MusicLibrary::tracksLoaded, this, schedule);
        QObject::connect(m_library, &MusicLibrary::tracksAdded, this, schedule);
        QObject::connect(m_library, &MusicLibrary::tracksUpdated, this, schedule);
        QObject::connect(m_library, &MusicLibrary::tracksDeleted, this, schedule);
        QObject::connect(m_library, &MusicLibrary::tracksMetadataChanged, this, schedule);
        QObject::connect(m_library, &MusicLibrary::visibleLibraryTracksChanged, this, schedule);
    }

    rebuild();
}

QString ClassicLibrarySidebar::name() const
{
    return tr("Library Sidebar");
}

QString ClassicLibrarySidebar::layoutName() const
{
    return u"ClassicLibrarySidebar"_s;
}

void ClassicLibrarySidebar::scheduleRebuild()
{
    m_rebuildTimer->start();
}

void ClassicLibrarySidebar::rebuild()
{
    const QString previous = m_tree->currentItem() ? m_tree->currentItem()->data(0, Qt::UserRole).toString()
                                                  : QString{};

    m_tree->clear();

    const TrackList tracks = m_library ? m_library->libraryTracks() : TrackList{};

    QHash<QString, int> artists;
    QHash<QString, int> albums;
    QHash<QString, int> genres;

    for(const Track& track : tracks) {
        for(const QString& artist : track.artists()) {
            if(!artist.isEmpty()) {
                ++artists[artist];
            }
        }
        if(const QString album = track.album(); !album.isEmpty()) {
            ++albums[album];
        }
        for(const QString& genre : track.genres()) {
            if(!genre.isEmpty()) {
                ++genres[genre];
            }
        }
    }

    const auto addRow = [this](QTreeWidgetItem* parent, const QString& text, const QString& count,
                               const QString& query, bool leaf) {
        auto* item = parent ? new QTreeWidgetItem{parent} : new QTreeWidgetItem{m_tree};
        item->setText(0, text);
        item->setText(1, count);
        item->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
        item->setData(0, Qt::UserRole, query);
        item->setData(0, Qt::UserRole + 1, leaf);
        return item;
    };

    addRow(nullptr, tr("All Music"), QString::number(tracks.size()), QString{}, true);

    const auto addCategory = [&](const QString& title, const QHash<QString, int>& values, const QString& field) {
        auto* category = addRow(nullptr, title, QString::number(values.size()), QString{}, false);
        for(const QString& value : sortedKeys(values)) {
            addRow(category, value, QString::number(values.value(value)),
                   field + u" IS "_s + quotedValue(value), true);
        }
        return category;
    };

    addCategory(tr("Artists"), artists, u"artist"_s);
    addCategory(tr("Albums"), albums, u"album"_s);
    addCategory(tr("Genres"), genres, u"genre"_s);

    if(!previous.isEmpty()) {
        for(QTreeWidgetItemIterator it{m_tree}; *it; ++it) {
            if((*it)->data(0, Qt::UserRole).toString() == previous) {
                m_tree->setCurrentItem(*it);
                break;
            }
        }
    }
}

void ClassicLibrarySidebar::handleItemClicked(QTreeWidgetItem* item, int /*column*/)
{
    if(!item) {
        return;
    }

    if(!item->data(0, Qt::UserRole + 1).toBool()) {
        item->setExpanded(!item->isExpanded());
        return;
    }

    applyFilter(item->data(0, Qt::UserRole).toString());
}

void ClassicLibrarySidebar::applyFilter(const QString& query)
{
    if(!m_layout) {
        return;
    }

    const SearchRequest request{query, EmptySearchMode::Clear};

    const WidgetList widgets = m_layout->findWidgetsByFeatures(FyWidget::Search | FyWidget::ExclusiveSearch);
    for(FyWidget* widget : widgets) {
        if(widget && widget != this) {
            widget->searchEvent(request);
        }
    }
}
} // namespace Fooyin
