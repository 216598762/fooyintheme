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

class QAction;
class QEvent;
class QJsonObject;
class QLabel;
class QLineEdit;
class QPaintEvent;
class QPalette;
class QScrollBar;
class QStyle;
class QTimer;
class QToolBar;

namespace Fooyin {
class ActionManager;
class Application;
class ClassicCoverArt;
class ClassicElidedLabel;
class CoverProvider;
class CoverRepository;
class GuiStyleProvider;
class LibraryTreeController;
class LibraryTreeView;
class LibraryTreeWidget;
class PlayerController;
class PlaylistController;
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
    QStyle* m_roundedStyle{nullptr};
    bool m_scrollbarsVisible{false};
    bool m_finalised{false};
};

/*!
 * The mockup's library sidebar: fooyin's own library tree, with its header and
 * grouping selector turned off, sitting in the playlist's card. Selecting,
 * expanding and double-clicking behave exactly as in the full library tree.
 *
 * Layout name: ClassicLibrarySidebar
 */
class ClassicLibrarySidebar : public FyWidget
{
    Q_OBJECT

public:
    ClassicLibrarySidebar(ActionManager* actionManager, PlaylistController* playlistController,
                          TrackSelectionController* selection, LibraryTreeController* controller, Application* core,
                          CoverRepository* coverRepository, GuiStyleProvider* styleProvider, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void applyTreePalette(const QPalette& palette);

    Application* m_core;
    LibraryTreeWidget* m_tree;
    LibraryTreeView* m_view;
};

/*!
 * Applies the mockup's title bar to fooyin's menu toolbar: the rounded brand
 * mark and wordmark on the left, fooyin's own menu bar centred between two
 * expanding spacers, and the search / layout-editing / settings buttons on the
 * right. The menu bar stays the toolbar's own item, so its widget action keeps
 * ownership of it.
 */
void applyClassicTitleBar(QToolBar* toolbar, QAction* menuAction, ActionManager* actionManager);
} // namespace Fooyin
