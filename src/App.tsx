import { useEffect, useMemo, useState } from 'react';
import { CheckCircle2, FolderPlus, Gamepad2, Heart, Layers, Play, SearchX } from 'lucide-react';
import { INITIAL_GAMES, normalizeUserGame, type GameItem } from './data/games';
import { useGamepadStatus } from './hooks/useGamepadStatus';
import { TopBar, type TopNavTab } from './components/TopBar';
import {
  MobileBottomNav,
  MobileCategoryChips,
  Sidebar,
  type CategoryCounts,
  type CategoryFilter,
} from './components/Sidebar';
import { GameCard } from './components/GameCard';
import { DetailPanel } from './components/DetailPanel';
import { ImportModal } from './components/ImportModal';
import { PlayerPreviewModal } from './components/PlayerPreviewModal';
import { SettingsView } from './components/SettingsView';
import { deleteRomBlob } from './utils/romStorage';
import { TRANSLATIONS, type Language } from './i18n';

function loadJson<T>(key: string, fallback: T): T {
  try {
    const raw = window.localStorage.getItem(key);
    return raw ? (JSON.parse(raw) as T) : fallback;
  } catch {
    return fallback;
  }
}

function getSystemTheme(): 'dark' | 'light' {
  if (typeof window !== 'undefined' && window.matchMedia) {
    return window.matchMedia('(prefers-color-scheme: dark)').matches ? 'dark' : 'light';
  }
  return 'dark';
}

function getSavedTheme(): 'dark' | 'light' | null {
  const saved = loadJson<'dark' | 'light' | null>('atari_hub_theme', null);
  return saved === 'dark' || saved === 'light' ? saved : null;
}

export default function App() {
  const [lang, setLang] = useState<Language>(() =>
    loadJson<Language>('atari_hub_lang', 'en')
  );
  const [userGames, setUserGames] = useState<GameItem[]>(() =>
    loadJson<GameItem[]>('atari_hub_user_games', []).map(normalizeUserGame)
  );
  const [favorites, setFavorites] = useState<string[]>(() =>
    loadJson<string[]>('atari_hub_favorites', [])
  );
  const [recentIds, setRecentIds] = useState<string[]>(() =>
    loadJson<string[]>('atari_hub_recent', [])
  );
  const [hasCustomTheme, setHasCustomTheme] = useState<boolean>(
    () => getSavedTheme() !== null
  );
  const [theme, setTheme] = useState<'dark' | 'light'>(
    () => getSavedTheme() ?? getSystemTheme()
  );
  const [scanlines, setScanlines] = useState<boolean>(() =>
    loadJson<boolean>('atari_hub_scanlines', true)
  );
  const [tvFrame, setTvFrame] = useState<boolean>(() =>
    loadJson<boolean>('atari_hub_tv_frame', true)
  );

  const [activeTab, setActiveTab] = useState<TopNavTab>('games');
  const [activeCategory, setActiveCategory] = useState<CategoryFilter>('all');
  const [searchQuery, setSearchQuery] = useState('');
  const [selectedId, setSelectedId] = useState<string>('');
  const [mobileDetailOpen, setMobileDetailOpen] = useState(false);
  const [importOpen, setImportOpen] = useState(false);
  const [playingGame, setPlayingGame] = useState<GameItem | null>(null);

  const gamepad = useGamepadStatus(false);
  const t = TRANSLATIONS[lang];

  useEffect(() => {
    const root = document.documentElement;
    root.lang = lang;
    root.dir = lang === 'ar' ? 'rtl' : 'ltr';
    document.title = TRANSLATIONS[lang].docTitle;
    try {
      window.localStorage.setItem('atari_hub_lang', JSON.stringify(lang));
    } catch {}
  }, [lang]);

  useEffect(() => {
    const root = document.documentElement;
    if (theme === 'dark') {
      root.classList.add('dark');
    } else {
      root.classList.remove('dark');
    }
    const meta = document.querySelector('meta[name="theme-color"]');
    if (meta) meta.setAttribute('content', theme === 'dark' ? '#14110f' : '#f2e8d5');
  }, [theme]);

  useEffect(() => {
    if (hasCustomTheme || !window.matchMedia) return;
    const mq = window.matchMedia('(prefers-color-scheme: dark)');
    const onChange = (e: MediaQueryListEvent) => {
      setTheme(e.matches ? 'dark' : 'light');
    };
    mq.addEventListener('change', onChange);
    return () => mq.removeEventListener('change', onChange);
  }, [hasCustomTheme]);

  const handleSetTheme = (nextTheme: 'dark' | 'light') => {
    setHasCustomTheme(true);
    setTheme(nextTheme);
    try {
      window.localStorage.setItem('atari_hub_theme', JSON.stringify(nextTheme));
    } catch {}
  };

  const handleToggleTheme = () => {
    handleSetTheme(theme === 'dark' ? 'light' : 'dark');
  };

  useEffect(() => {
    try {
      window.localStorage.setItem('atari_hub_favorites', JSON.stringify(favorites));
    } catch {}
  }, [favorites]);

  useEffect(() => {
    try {
      window.localStorage.setItem('atari_hub_recent', JSON.stringify(recentIds));
    } catch {}
  }, [recentIds]);

  useEffect(() => {
    try {
      window.localStorage.setItem('atari_hub_scanlines', JSON.stringify(scanlines));
    } catch {}
  }, [scanlines]);

  useEffect(() => {
    try {
      window.localStorage.setItem('atari_hub_tv_frame', JSON.stringify(tvFrame));
    } catch {}
  }, [tvFrame]);

  useEffect(() => {
    try {
      window.localStorage.setItem('atari_hub_user_games', JSON.stringify(userGames));
    } catch {}
  }, [userGames]);

  const allLibraryGames = useMemo(() => {
    return [...INITIAL_GAMES, ...userGames];
  }, [userGames]);

  const counts = useMemo<CategoryCounts>(() => {
    const favSet = new Set(favorites);
    const recSet = new Set(recentIds);
    return {
      all: allLibraryGames.length,
      multicart: allLibraryGames.filter((g) => g.isMulticart).length,
      nes: allLibraryGames.filter((g) => g.system === 'nes').length,
      atari2600: allLibraryGames.filter((g) => g.system === 'atari2600').length,
      gba: allLibraryGames.filter((g) => g.system === 'gba').length,
      favorites: allLibraryGames.filter((g) => favSet.has(g.id)).length,
      recent: allLibraryGames.filter((g) => recSet.has(g.id)).length,
    };
  }, [allLibraryGames, favorites, recentIds]);

  const filteredGames = useMemo(() => {
    const q = searchQuery.trim().toLowerCase();
    const favSet = new Set(favorites);
    const recSet = new Set(recentIds);

    return allLibraryGames.filter((g) => {
      if (activeCategory === 'multicart' && !g.isMulticart) return false;
      if (activeCategory === 'nes' && g.system !== 'nes') return false;
      if (activeCategory === 'atari2600' && g.system !== 'atari2600') return false;
      if (activeCategory === 'gba' && g.system !== 'gba') return false;
      if (activeCategory === 'favorites' && !favSet.has(g.id)) return false;
      if (activeCategory === 'recent' && !recSet.has(g.id)) return false;

      if (q) {
        const hay = `${g.title} ${g.arabicSubtitle} ${g.englishSubtitle || ''} ${g.fileName} ${g.genreAr} ${g.genreEn || ''} ${g.publisher}`.toLowerCase();
        return hay.includes(q);
      }
      return true;
    });
  }, [allLibraryGames, activeCategory, favorites, recentIds, searchQuery]);

  const selectedGame = useMemo(() => {
    return (
      allLibraryGames.find((g) => g.id === selectedId) ||
      filteredGames[0] ||
      allLibraryGames[0] ||
      null
    );
  }, [allLibraryGames, filteredGames, selectedId]);

  const handleTabChange = (tab: TopNavTab) => {
    setActiveTab(tab);
    if (tab === 'favorites') {
      setActiveCategory('favorites');
    } else if (tab === 'games') {
      if (activeCategory === 'favorites') setActiveCategory('all');
    } else if (tab === 'home') {
      setActiveCategory('all');
    }
  };

  const handleSelectCategory = (cat: CategoryFilter) => {
    setActiveCategory(cat);
    if (cat === 'favorites') {
      setActiveTab('favorites');
    } else {
      setActiveTab('games');
    }
  };

  const handleToggleFavorite = (id: string) => {
    setFavorites((prev) =>
      prev.includes(id) ? prev.filter((item) => item !== id) : [...prev, id]
    );
  };

  const handleSelectGame = (game: GameItem) => {
    setSelectedId(game.id);
    if (window.innerWidth < 1024) {
      setMobileDetailOpen(true);
    }
  };

  const handleLaunchGame = (game: GameItem) => {
    setRecentIds((prev) => [game.id, ...prev.filter((id) => id !== game.id)].slice(0, 12));
    setMobileDetailOpen(false);
    setPlayingGame(game);
  };

  const handleImportGames = (newGames: GameItem[]) => {
    setUserGames((prev) => [...newGames, ...prev]);
    if (newGames[0]) {
      setSelectedId(newGames[0].id);
    }
  };

  const handleDeleteGame = (id: string) => {
    void deleteRomBlob(id);
    setUserGames((prev) => prev.filter((g) => g.id !== id));
    setFavorites((prev) => prev.filter((favId) => favId !== id));
    setRecentIds((prev) => prev.filter((recId) => recId !== id));
    setMobileDetailOpen(false);
    if (selectedId === id) {
      setSelectedId('');
    }
  };

  return (
    <div className="flex min-h-screen flex-col retro-canvas-bg text-[var(--text-primary)]">
      <div className={playingGame ? 'hidden' : 'flex min-h-screen flex-col'}>
      <TopBar
        lang={lang}
        onToggleLang={() => setLang((l) => (l === 'ar' ? 'en' : 'ar'))}
        activeTab={activeTab}
        onTabChange={handleTabChange}
        totalCount={counts.all}
        searchQuery={searchQuery}
        onSearchChange={(q) => {
          setSearchQuery(q);
          if (activeTab === 'settings' || activeTab === 'home') setActiveTab('games');
        }}
        theme={theme}
        onToggleTheme={handleToggleTheme}
      />

      <div className="flex flex-1 min-h-0">
        {/* Desktop Sidebar */}
        <Sidebar
          lang={lang}
          activeCategory={activeCategory}
          onSelectCategory={handleSelectCategory}
          counts={counts}
          onOpenImport={() => setImportOpen(true)}
        />

        {/* Main workspace */}
        <main className="flex-1 min-w-0 overflow-y-auto pb-20 md:pb-6">
          {activeTab === 'settings' ? (
            <SettingsView
              lang={lang}
              onSetLang={setLang}
              theme={theme}
              onSetTheme={handleSetTheme}
              scanlines={scanlines}
              onToggleScanlines={() => setScanlines((v) => !v)}
              tvFrame={tvFrame}
              onToggleTvFrame={() => setTvFrame((v) => !v)}
            />
          ) : (
            <div className="flex flex-col gap-3 sm:gap-4 p-3.5 sm:p-5">
              {/* Mobile compact single-row status bar */}
              <div className="flex sm:hidden items-center justify-between gap-2">
                <span className="inline-flex items-center gap-1.5 text-xs font-medium text-[var(--text-secondary)] min-w-0">
                  <CheckCircle2 className="h-3.5 w-3.5 text-[var(--status-ok)] shrink-0" strokeWidth={2} />
                  <span className="tabular-nums truncate">{t.mobileSavedCount(allLibraryGames.length)}</span>
                </span>

                <button
                  type="button"
                  onClick={() => setActiveTab('settings')}
                  className={`inline-flex shrink-0 items-center gap-1.5 rounded-full border px-2.5 py-1 text-xs font-medium transition-colors ${
                    gamepad.connected
                      ? 'border-[var(--status-ok-border)] bg-[var(--status-ok-bg)] text-[var(--status-ok)]'
                      : 'border-[var(--border-subtle)] bg-[var(--bg-surface)] text-[var(--text-secondary)]'
                  }`}
                >
                  <span
                    className={`h-2 w-2 rounded-full shrink-0 ${
                      gamepad.connected ? 'bg-[var(--status-ok)]' : 'bg-[var(--text-muted)]'
                    }`}
                    aria-hidden="true"
                  />
                  <Gamepad2 className="h-3.5 w-3.5 shrink-0" strokeWidth={1.75} />
                  <span>{gamepad.connected ? t.mobileGamepadConnected : t.mobileGamepadTouch}</span>
                </button>
              </div>

              {/* Desktop / tablet status bar */}
              <div className="hidden sm:flex flex-wrap items-center justify-between gap-2.5">
                <div className="flex flex-wrap items-center gap-2">
                  <button
                    type="button"
                    onClick={() => setActiveTab('settings')}
                    className={`inline-flex items-center gap-1.5 rounded-full border px-3 py-1 text-xs font-medium transition-colors ${
                      gamepad.connected
                        ? 'border-[var(--status-ok-border)] bg-[var(--status-ok-bg)] text-[var(--status-ok)]'
                        : 'border-[var(--border-subtle)] bg-[var(--bg-surface)] text-[var(--text-secondary)] hover:border-[var(--border-strong)]'
                    }`}
                  >
                    <Gamepad2 className="h-3.5 w-3.5 shrink-0" strokeWidth={1.75} />
                    <span>{gamepad.connected ? t.gamepadConnected : t.gamepadDisconnected}</span>
                  </button>

                  <span className="inline-flex items-center gap-1.5 rounded-full border border-[var(--border-subtle)] bg-[var(--bg-surface)] px-3 py-1 text-xs font-medium text-[var(--text-secondary)]">
                    <CheckCircle2 className="h-3.5 w-3.5 text-[var(--status-ok)] shrink-0" strokeWidth={1.75} />
                    <span className="tabular-nums">{t.dedupBadge(allLibraryGames.length)}</span>
                  </span>
                </div>
              </div>

              {/* Optional Home hero strip */}
              {activeTab === 'home' && (
                <section className="rounded-xl border-2 border-[var(--border-subtle)] bg-[var(--bg-surface)] p-4 sm:p-5 retro-card-shadow">
                  <div className="flex flex-col sm:flex-row sm:items-center justify-between gap-4">
                    <div className="space-y-1">
                      <div className="inline-flex items-center gap-1.5 text-xs font-semibold text-[var(--accent-gold)]">
                        <Layers className="h-3.5 w-3.5" strokeWidth={2} />
                        {t.homeEyebrow}
                      </div>
                      <h1 className="text-lg sm:text-xl font-bold text-[var(--text-primary)]">
                        {t.homeHeading}
                      </h1>
                      <p className="text-xs sm:text-sm text-[var(--text-secondary)]">
                        {t.homeBodyPrefix} <bdi dir="ltr">IndexedDB</bdi> {t.homeBodySuffix}
                      </p>
                    </div>
                    {selectedGame && (
                      <button
                        type="button"
                        onClick={() => handleLaunchGame(selectedGame)}
                        className="arcade-btn inline-flex shrink-0 items-center justify-center gap-2 rounded-lg bg-[var(--accent)] px-5 py-2.5 text-sm font-bold text-[#fff8ea]"
                      >
                        <Play className="h-4 w-4 fill-current" strokeWidth={2} />
                        <span>
                          {t.homeLaunch} <bdi dir="ltr">{selectedGame.title}</bdi>
                        </span>
                      </button>
                    )}
                  </div>
                </section>
              )}

              {/* Mobile category chips */}
              <MobileCategoryChips
                lang={lang}
                activeCategory={activeCategory}
                onSelectCategory={handleSelectCategory}
                counts={counts}
              />

              {/* Game Grid / Empty Shelf Onboarding */}
              {allLibraryGames.length === 0 ? (
                <div className="flex flex-col items-center justify-center rounded-2xl border-2 border-dashed border-[var(--border-strong)] bg-[var(--bg-surface)] px-6 py-16 text-center retro-card-shadow">
                  <div className="flex h-14 w-14 items-center justify-center rounded-2xl border-2 border-[var(--accent-gold)] bg-[var(--accent-gold-soft)] text-[var(--accent-gold)]">
                    <FolderPlus className="h-7 w-7" strokeWidth={1.75} />
                  </div>
                  <h2 className="mt-4 text-lg sm:text-xl font-bold text-[var(--text-primary)]">
                    {t.emptyLibTitle}
                  </h2>
                  <p className="mt-2 max-w-md text-xs sm:text-sm leading-relaxed text-[var(--text-secondary)]">
                    {t.emptyLibBody}
                  </p>
                  <button
                    type="button"
                    onClick={() => setImportOpen(true)}
                    className="arcade-btn mt-5 inline-flex items-center gap-2 rounded-lg bg-[var(--accent)] px-6 py-3 text-sm font-bold text-[#fff8ea]"
                  >
                    <FolderPlus className="h-4 w-4" strokeWidth={2} />
                    <span>{t.emptyLibCta}</span>
                  </button>
                  <p className="mt-3 text-[11px] text-[var(--text-muted)]">{t.emptyLibNote}</p>
                </div>
              ) : filteredGames.length === 0 ? (
                <div className="flex flex-col items-center justify-center rounded-2xl border border-dashed border-[var(--border-strong)] bg-[var(--bg-surface)] px-6 py-16 text-center">
                  {activeCategory === 'favorites' ? (
                    <Heart className="h-9 w-9 text-[var(--text-muted)]" strokeWidth={1.5} />
                  ) : (
                    <SearchX className="h-9 w-9 text-[var(--text-muted)]" strokeWidth={1.5} />
                  )}
                  <h3 className="mt-3 text-base font-bold text-[var(--text-primary)]">
                    {t.emptyTitle}
                  </h3>
                  <p className="mt-1 text-xs text-[var(--text-secondary)]">{t.emptyBody}</p>
                  <button
                    type="button"
                    onClick={() => {
                      setSearchQuery('');
                      setActiveCategory('all');
                      setActiveTab('games');
                    }}
                    className="mt-4 rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-elevated)] px-4 py-2 text-xs font-semibold text-[var(--text-primary)] hover:bg-[var(--bg-hover)]"
                  >
                    {t.showAllBtn}
                  </button>
                </div>
              ) : (
                <div
                  className={`grid gap-6 sm:gap-7 pt-2 ${
                    filteredGames.length <= 3
                      ? 'grid-cols-1 sm:grid-cols-2 md:grid-cols-3'
                      : 'grid-cols-1 sm:grid-cols-2 md:grid-cols-3 xl:grid-cols-4'
                  }`}
                >
                  {filteredGames.map((game) => (
                    <GameCard
                      key={game.id}
                      lang={lang}
                      game={game}
                      selected={selectedGame?.id === game.id}
                      isFavorite={favorites.includes(game.id)}
                      onSelect={() => handleSelectGame(game)}
                      onToggleFavorite={(e) => {
                        e.stopPropagation();
                        handleToggleFavorite(game.id);
                      }}
                    />
                  ))}
                </div>
              )}
            </div>
          )}
        </main>

        {/* Detail Panel (hidden on settings tab) */}
        {activeTab !== 'settings' && (
          <DetailPanel
            lang={lang}
            game={selectedGame}
            isFavorite={selectedGame ? favorites.includes(selectedGame.id) : false}
            scanlines={scanlines}
            gamepadConnected={gamepad.connected}
            onToggleFavorite={() => selectedGame && handleToggleFavorite(selectedGame.id)}
            onLaunch={() => selectedGame && handleLaunchGame(selectedGame)}
            onOpenSettings={() => setActiveTab('settings')}
            onDeleteGame={
              selectedGame?.isUserImported
                ? () => handleDeleteGame(selectedGame.id)
                : undefined
            }
            mobileOpen={mobileDetailOpen}
            onCloseMobile={() => setMobileDetailOpen(false)}
          />
        )}
      </div>

      {/* Mobile Bottom Nav */}
      <MobileBottomNav
        lang={lang}
        activeTab={activeTab}
        onTabChange={handleTabChange}
        onOpenImport={() => setImportOpen(true)}
      />
      </div>

      {/* Import Modal */}
      <ImportModal
        lang={lang}
        open={importOpen}
        existingFileNames={allLibraryGames.map((g) => g.fileName)}
        onClose={() => setImportOpen(false)}
        onImportGames={handleImportGames}
      />

      {/* Player Modal */}
      <PlayerPreviewModal
        lang={lang}
        onSetLang={setLang}
        theme={theme}
        onSetTheme={handleSetTheme}
        game={playingGame}
        scanlines={scanlines}
        onToggleScanlines={() => setScanlines((v) => !v)}
        tvFrame={tvFrame}
        onToggleTvFrame={() => setTvFrame((v) => !v)}
        gamepadConnected={gamepad.connected}
        onClose={() => setPlayingGame(null)}
        onOpenImport={() => setImportOpen(true)}
      />
    </div>
  );
}
