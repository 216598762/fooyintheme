/*
 * Classic Dark widgets for fooyin.
 *
 * Part of fooyin-theme (https://github.com/216598762/fooyintheme), GPL-3.0.
 */

#include "classicdarkwidgets.h"

#include <core/library/musiclibrary.h>
#include <core/player/playercontroller.h>
#include <core/track.h>
#include <gui/coverprovider.h>
#include <gui/layout/editablelayout.h>
#include <gui/trackselectioncontroller.h>

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QStringList>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Fooyin {
namespace {
constexpr int NowPlayingArtSize = 56;
constexpr int SelectionArtSize  = 96;

QLabel* makeLabel(QWidget* parent, const QString& objectName)
{
    auto* label = new QLabel{parent};
    label->setObjectName(objectName);
    return label;
}

void applyCover(QLabel* label, const QPixmap& pixmap, int size, int radius)
{
    label->setPixmap(classicRoundedCover(pixmap, size, radius, label->devicePixelRatioF()));
}

//: Values passed to fooyin's query language are quoted the way its own query
//: builder quotes them.
QString quotedValue(QString value)
{
    value.replace(uR"(\)"_s, uR"(\\)"_s);
    value.replace(uR"(")"_s, uR"(\")"_s);
    return uR"("%1")"_s.arg(value);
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

QPixmap classicRoundedCover(const QPixmap& source, int size, int radius, qreal dpr)
{
    if(size <= 0) {
        return {};
    }

    const int pixels = static_cast<int>(size * dpr);

    QPixmap result{pixels, pixels};
    result.fill(Qt::transparent);

    if(source.isNull()) {
        return result;
    }

    const QPixmap scaled = source.scaled(pixels, pixels, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);

    QPainter painter{&result};
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    QPainterPath clip;
    clip.addRoundedRect(QRectF{0, 0, qreal(pixels), qreal(pixels)}, radius * dpr, radius * dpr);
    painter.setClipPath(clip);

    // KeepAspectRatioByExpanding overshoots in one direction: centre the crop.
    painter.drawPixmap((pixels - scaled.width()) / 2, (pixels - scaled.height()) / 2, scaled);

    result.setDevicePixelRatio(dpr);
    return result;
}

/* ---------------------------------------------------------- now playing */

ClassicNowPlaying::ClassicNowPlaying(PlayerController* player, CoverProvider* cover, QWidget* parent)
    : FyWidget{parent}
    , m_player{player}
    , m_cover{cover}
    , m_artwork{makeLabel(this, u"cdArtwork"_s)}
    , m_title{makeLabel(this, u"cdTitle"_s)}
    , m_subtitle{makeLabel(this, u"cdSubtitle"_s)}
{
    setObjectName(u"classicNowPlaying"_s);

    m_artwork->setFixedSize(NowPlayingArtSize, NowPlayingArtSize);
    m_artwork->setAlignment(Qt::AlignCenter);

    m_title->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_subtitle->setTextInteractionFlags(Qt::TextSelectableByMouse);

    auto* text = new QVBoxLayout;
    text->setContentsMargins(0, 0, 0, 0);
    text->setSpacing(2);
    text->addWidget(m_title);
    text->addWidget(m_subtitle);
    text->addStretch();

    auto* layout = new QHBoxLayout{this};
    layout->setContentsMargins(10, 6, 12, 6);
    layout->setSpacing(10);
    layout->addWidget(m_artwork);
    layout->addLayout(text, 1);

    QObject::connect(m_player, &PlayerController::currentTrackChanged, this, &ClassicNowPlaying::updateTrack);
    QObject::connect(m_player, &PlayerController::currentTrackUpdated, this, &ClassicNowPlaying::updateTrack);
    QObject::connect(m_cover, &CoverProvider::coverAdded, this, [this](const Track& track) { updateCover(track); });

    updateTrack(m_player->currentTrack());
}

QString ClassicNowPlaying::name() const
{
    return tr("Now Playing Card");
}

QString ClassicNowPlaying::layoutName() const
{
    return u"ClassicNowPlaying"_s;
}

void ClassicNowPlaying::updateTrack(const Track& track)
{
    if(!track.isValid()) {
        m_title->setText(tr("Nothing playing"));
        m_subtitle->clear();
        m_subtitle->hide();
        m_artwork->clear();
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

    updateCover(track);
}

void ClassicNowPlaying::updateCover(const Track& track)
{
    if(!track.isValid()) {
        return;
    }

    applyCover(m_artwork, m_cover->trackCoverThumbnail(track, QSize{NowPlayingArtSize, NowPlayingArtSize}),
               NowPlayingArtSize, 8);
}

/* ------------------------------------------------------ selection card */

ClassicSelectionCard::ClassicSelectionCard(TrackSelectionController* selection, CoverProvider* cover, QWidget* parent)
    : FyWidget{parent}
    , m_selection{selection}
    , m_cover{cover}
    , m_artwork{makeLabel(this, u"cdArtworkLarge"_s)}
    , m_title{makeLabel(this, u"cdCardTitle"_s)}
    , m_subtitle{makeLabel(this, u"cdCardSubtitle"_s)}
    , m_formatValue{makeLabel(this, u"cdCardValue"_s)}
    , m_playsValue{makeLabel(this, u"cdCardValue"_s)}
{
    setObjectName(u"classicSelectionCard"_s);

    m_artwork->setFixedSize(SelectionArtSize, SelectionArtSize);
    m_artwork->setAlignment(Qt::AlignCenter);

    m_title->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_subtitle->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_subtitle->setWordWrap(true);

    m_formatValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_playsValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    auto* head = new QHBoxLayout;
    head->setContentsMargins(0, 0, 0, 0);
    head->setSpacing(12);
    head->addWidget(m_artwork);

    auto* headText = new QVBoxLayout;
    headText->setContentsMargins(0, 0, 0, 0);
    headText->setSpacing(2);
    headText->addWidget(m_title);
    headText->addWidget(m_subtitle);
    headText->addStretch();
    head->addLayout(headText, 1);

    auto* separator = new QFrame{this};
    separator->setObjectName(u"cdSeparator"_s);
    separator->setFrameShape(QFrame::HLine);
    separator->setFixedHeight(1);

    auto* formatLabel = makeLabel(this, u"cdCardLabel"_s);
    formatLabel->setText(tr("Format"));
    auto* playsLabel = makeLabel(this, u"cdCardLabel"_s);
    playsLabel->setText(tr("Plays"));

    auto* rows = new QGridLayout;
    rows->setContentsMargins(0, 0, 0, 0);
    rows->setHorizontalSpacing(12);
    rows->setVerticalSpacing(6);
    rows->addWidget(formatLabel, 0, 0);
    rows->addWidget(m_formatValue, 0, 1);
    rows->addWidget(playsLabel, 1, 0);
    rows->addWidget(m_playsValue, 1, 1);
    rows->setColumnStretch(1, 1);

    auto* layout = new QVBoxLayout{this};
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);
    layout->addLayout(head);
    layout->addWidget(separator);
    layout->addLayout(rows);
    layout->addStretch();

    QObject::connect(m_selection, &TrackSelectionController::displaySelectionChanged, this,
                     &ClassicSelectionCard::updateTrack);
    QObject::connect(m_cover, &CoverProvider::coverAdded, this, [this](const Track& track) { updateCover(track); });

    updateTrack();
}

QString ClassicSelectionCard::name() const
{
    return tr("Selection Card");
}

QString ClassicSelectionCard::layoutName() const
{
    return u"ClassicSelectionCard"_s;
}

void ClassicSelectionCard::updateTrack()
{
    const Track track = m_selection->displayTrack();

    if(!track.isValid()) {
        m_title->setText(tr("No Selection"));
        m_subtitle->clear();
        m_subtitle->hide();
        m_formatValue->setText(u"—"_s);
        m_playsValue->setText(u"—"_s);
        m_artwork->clear();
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

    QStringList format;
    if(const QString codec = track.codec(); !codec.isEmpty()) {
        format.append(codec);
    }
    if(track.bitDepth() > 0) {
        format.append(tr("%1-bit").arg(track.bitDepth()));
    }
    if(track.sampleRate() > 0) {
        format.append(tr("%1 kHz").arg(QString::number(track.sampleRate() / 1000.0, 'g', 4)));
    }
    m_formatValue->setText(format.isEmpty() ? u"—"_s : format.join(u" · "_s));

    m_playsValue->setText(track.playCount() > 0 ? QString::number(track.playCount()) : u"—"_s);

    updateCover(track);
}

void ClassicSelectionCard::updateCover(const Track& track)
{
    const Track current = m_selection->displayTrack();
    if(!track.isValid() || !current.isValid() || track.id() != current.id()) {
        return;
    }

    applyCover(m_artwork, m_cover->trackCoverThumbnail(track, QSize{SelectionArtSize, SelectionArtSize}),
               SelectionArtSize, 10);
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
