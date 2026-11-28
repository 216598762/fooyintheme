/*
 * Classic Dark widgets for fooyin.
 *
 * Part of fooyin-theme (https://github.com/216598762/fooyintheme), GPL-3.0.
 *
 * These are the panels the mockup has and fooyin does not: a library sidebar
 * and a card-style now-playing rail. They are ordinary FyWidgets, so they are
 * created by the layout system, appear in the layout editing menus, and are
 * saved into a .fyl by type name.
 */

#pragma once

#include <gui/fywidget.h>

#include <QHash>
#include <QString>
#include <QVector>

class QEvent;
class QJsonObject;
class QLabel;
class QLineEdit;
class QPaintEvent;
class QScrollBar;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;

namespace Fooyin {
class ActionManager;
class Application;
class ClassicCoverArt;
class ClassicElidedLabel;
class CoverProvider;
class EditableLayout;
class GuiStyleProvider;
class MusicLibrary;
class PlayerController;
class PlaylistInteractor;
class PlaylistWidget;
class Track;
class TrackSelectionController;

/*!
 * The mockup's rail card: large rounded cover, title, artist and album, then a
 * compact metadata / location / general listing for the playing track (the
 * same fields the track properties panel shows). Follows playback.
 *
 * Layout name: ClassicNowPlayingCard
 */
class ClassicNowPlayingCard : public FyWidget
{
    Q_OBJECT

public:
    ClassicNowPlayingCard(PlayerController* player, CoverProvider* cover, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

private:
    void updateTrack(const Track& track);
    void updateCover(const Track& track);
    void setDetail(const QString& key, const QString& text);
    void refreshSections();

    PlayerController* m_player;
    CoverProvider* m_cover;
    ClassicCoverArt* m_artwork;
    QLabel* m_title;
    QLabel* m_subtitle;
    QHash<QString, ClassicElidedLabel*> m_details;
    QVector<QWidget*> m_sections;
};

/*!
 * The mockup's playlist: fooyin's own playlist view (so playback, drag and drop
 * and the context menu behave exactly as usual) under a rounded search field, in
 * the card style of the now-playing rail.
 *
 * Layout name: ClassicPlaylist
 */
class ClassicPlaylist : public FyWidget
{
    Q_OBJECT

public:
    ClassicPlaylist(ActionManager* actionManager, PlaylistInteractor* playlistInteractor,
                    TrackSelectionController* selection, CoverProvider* cover, Application* core,
                    GuiStyleProvider* styleProvider, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;
    void saveLayoutData(QJsonObject& layout) override;
    void loadLayoutData(const QJsonObject& layout) override;
    //! Forwards to the embedded playlist, which loads the current playlist here.
    void finalise() override;

protected:
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void applyCardAppearance();
    void revealScrollbars();
    void hideScrollbars();

    Application* m_core;
    PlaylistWidget* m_playlist;
    QLineEdit* m_search;
    QTimer* m_scrollHideTimer;
    QVector<QScrollBar*> m_scrollbars;
    bool m_scrollbarsVisible{false};
    bool m_finalised{false};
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

protected:
    void paintEvent(QPaintEvent* event) override;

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
} // namespace Fooyin
