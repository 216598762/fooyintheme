/*
 * Classic Dark widgets for fooyin.
 *
 * Part of fooyin-theme (https://github.com/216598762/fooyintheme), GPL-3.0.
 *
 * These are the two panels the mockup has and fooyin does not: a now-playing
 * block for the transport strip and a card-style rail panel for the selected
 * track. Both are ordinary FyWidgets, so they are created by the layout system,
 * appear in the layout editing menus, and are saved into a .fyl by type name.
 */

#pragma once

#include <gui/fywidget.h>

#include <QPixmap>

class QLabel;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;

namespace Fooyin {
class CoverProvider;
class EditableLayout;
class MusicLibrary;
class PlayerController;
class Track;
class TrackSelectionController;

/*!
 * The mockup's transport-bar block: a rounded cover thumbnail beside the title
 * and artist of the track being played.
 *
 * Layout name: ClassicNowPlaying
 */
class ClassicNowPlaying : public FyWidget
{
    Q_OBJECT

public:
    ClassicNowPlaying(PlayerController* player, CoverProvider* cover, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

private:
    void updateTrack(const Track& track);
    void updateCover(const Track& track);

    PlayerController* m_player;
    CoverProvider* m_cover;
    QLabel* m_artwork;
    QLabel* m_title;
    QLabel* m_subtitle;
};

/*!
 * The mockup's rail card: large rounded cover, title, artist and album, then
 * Format and Plays rows. Follows the playlist selection rather than playback.
 *
 * Layout name: ClassicSelectionCard
 */
class ClassicSelectionCard : public FyWidget
{
    Q_OBJECT

public:
    ClassicSelectionCard(TrackSelectionController* selection, CoverProvider* cover, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

private:
    void updateTrack();
    void updateCover(const Track& track);

    TrackSelectionController* m_selection;
    CoverProvider* m_cover;
    QLabel* m_artwork;
    QLabel* m_title;
    QLabel* m_subtitle;
    QLabel* m_formatValue;
    QLabel* m_playsValue;
};

/*!
 * The mockup's library sidebar: All Music / Artists / Albums / Genres with
 * counts down the right-hand side, each category expanding into its values.
 * Clicking a value filters every searchable widget in the layout (the playlist)
 * through its normal search handling; clicking All Music clears the filter.
 *
 * Layout name: ClassicLibrarySidebar
 */
class ClassicLibrarySidebar : public FyWidget
{
    Q_OBJECT

public:
    ClassicLibrarySidebar(MusicLibrary* library, EditableLayout* layout, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

private:
    void rebuild();
    void scheduleRebuild();
    void handleItemClicked(QTreeWidgetItem* item, int column);
    void applyFilter(const QString& query);

    MusicLibrary* m_library;
    EditableLayout* m_layout;
    QTreeWidget* m_tree;
    QTimer* m_rebuildTimer;
};

/*! Draws @p source clipped to a rounded square of @p size logical pixels. */
QPixmap classicRoundedCover(const QPixmap& source, int size, int radius, qreal dpr = 1.0);
} // namespace Fooyin
