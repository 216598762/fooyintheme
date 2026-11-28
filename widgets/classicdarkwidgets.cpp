/*
 * Classic Dark widgets for fooyin.
 *
 * Part of fooyin-theme (https://github.com/216598762/fooyintheme), GPL-3.0.
 */

#include "classicdarkwidgets.h"

#include <core/player/playercontroller.h>
#include <core/track.h>
#include <gui/coverprovider.h>
#include <gui/trackselectioncontroller.h>

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QStringList>
#include <QVBoxLayout>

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
} // namespace Fooyin
