import { useState } from 'react';
import { Languages, Moon, Search, Sun, X } from 'lucide-react';
import { TRANSLATIONS, type Language } from '../i18n';

export type TopNavTab = 'home' | 'games' | 'favorites' | 'settings';

interface TopBarProps {
  lang: Language;
  onToggleLang: () => void;
  activeTab: TopNavTab;
  onTabChange: (tab: TopNavTab) => void;
  totalCount: number;
  searchQuery: string;
  onSearchChange: (q: string) => void;
  theme: 'dark' | 'light';
  onToggleTheme: () => void;
}

export function TopBar({
  lang,
  onToggleLang,
  activeTab,
  onTabChange,
  totalCount,
  searchQuery,
  onSearchChange,
  theme,
  onToggleTheme,
}: TopBarProps) {
  const [mobileSearchOpen, setMobileSearchOpen] = useState(false);
  const t = TRANSLATIONS[lang];

  const navItems: { id: TopNavTab; label: string; badge?: number }[] = [
    { id: 'home', label: t.navHome },
    { id: 'games', label: t.navGames, badge: totalCount },
    { id: 'favorites', label: t.navFavorites },
    { id: 'settings', label: t.navSettings },
  ];

  return (
    <header className="sticky top-0 z-30 bg-[var(--bg-surface)]">
      <div className="flex h-14 sm:h-16 items-center justify-between gap-2 sm:gap-3 px-3 sm:px-4 lg:px-5">
        {/* Brand */}
        <button
          type="button"
          onClick={() => onTabChange('games')}
          className="flex shrink-0 items-center gap-2 sm:gap-2.5 min-w-0 text-start focus:outline-none focus-visible:ring-2 focus-visible:ring-[var(--accent-gold)] rounded-lg"
        >
          <img
            src="/logo.png"
            alt="Atari Retro Hub"
            className="h-8 w-8 sm:h-9 sm:w-9 shrink-0 object-contain"
          />
          <div className="leading-tight min-w-0">
            <div className="font-pixel text-[11px] sm:text-[13px] font-bold text-[var(--text-primary)] whitespace-nowrap">
              <bdi dir="ltr">ATARI RETRO HUB</bdi>
            </div>
            <div className="hidden sm:block text-[11px] font-medium text-[var(--accent-gold)] whitespace-nowrap">
              {t.brandSubtitle}
            </div>
          </div>
        </button>

        {/* Desktop navigation */}
        <nav className="hidden md:flex items-center gap-1" aria-label={t.navAria}>
          {navItems.map((item) => {
            const active = activeTab === item.id;
            return (
              <button
                key={item.id}
                type="button"
                onClick={() => onTabChange(item.id)}
                className={`relative flex items-center gap-1.5 rounded-lg border px-3 py-1.5 text-sm font-semibold transition-colors whitespace-nowrap ${
                  active
                    ? 'border-[var(--border-strong)] text-[var(--text-primary)] bg-[var(--bg-elevated)]'
                    : 'border-transparent text-[var(--text-secondary)] hover:text-[var(--text-primary)] hover:bg-[var(--bg-hover)]'
                }`}
              >
                <span>{item.label}</span>
                {typeof item.badge === 'number' && (
                  <span className="tabular-nums text-xs text-[var(--accent-gold)]">
                    ({item.badge})
                  </span>
                )}
                {active && (
                  <span className="absolute inset-x-2.5 -bottom-[1px] h-[2px] rounded-full bg-[var(--accent-gold)]" />
                )}
              </button>
            );
          })}
        </nav>

        {/* Search + language toggle + theme toggle */}
        <div className="flex items-center gap-1.5 sm:gap-2 shrink-0">
          {/* Desktop search */}
          <div className="relative hidden sm:block w-48 lg:w-60">
            <Search
              className="pointer-events-none absolute top-1/2 start-3 h-4 w-4 -translate-y-1/2 text-[var(--text-muted)]"
              strokeWidth={1.75}
            />
            <input
              type="search"
              value={searchQuery}
              onChange={(e) => onSearchChange(e.target.value)}
              placeholder={t.searchPlaceholder}
              aria-label={t.searchAria}
              className="h-9 w-full rounded-lg border border-[var(--border-strong)] bg-[var(--bg-canvas)] ps-9 pe-8 text-sm text-[var(--text-primary)] placeholder:text-[var(--text-muted)] focus:border-[var(--accent-gold)] focus:outline-none transition-colors"
            />
            {searchQuery && (
              <button
                type="button"
                onClick={() => onSearchChange('')}
                aria-label={t.clearSearch}
                className="absolute top-1/2 end-2 -translate-y-1/2 rounded p-0.5 text-[var(--text-muted)] hover:text-[var(--text-primary)]"
              >
                <X className="h-3.5 w-3.5" strokeWidth={2} />
              </button>
            )}
          </div>

          {/* Mobile search button */}
          <button
            type="button"
            onClick={() => setMobileSearchOpen((v) => !v)}
            aria-label={t.openSearch}
            className="flex sm:hidden h-8 w-8 items-center justify-center rounded-lg border border-[var(--border-strong)] bg-[var(--bg-elevated)] text-[var(--text-secondary)] hover:text-[var(--text-primary)] transition-colors"
          >
            {mobileSearchOpen ? (
              <X className="h-4 w-4" strokeWidth={1.75} />
            ) : (
              <Search className="h-4 w-4" strokeWidth={1.75} />
            )}
          </button>

          {/* Language toggle button */}
          <button
            type="button"
            onClick={onToggleLang}
            title={t.langToggleTitle}
            aria-label={t.langToggleTitle}
            className="flex h-8 sm:h-9 min-w-8 shrink-0 items-center justify-center gap-1.5 rounded-lg border border-[var(--border-strong)] bg-[var(--bg-elevated)] px-2 sm:px-2.5 text-xs font-bold text-[var(--text-primary)] hover:border-[var(--accent-gold)] hover:bg-[var(--bg-hover)] transition-colors"
          >
            <Languages className="hidden sm:inline-block h-3.5 w-3.5 text-[var(--accent-gold)]" strokeWidth={1.75} />
            <span>{t.langToggleLabel}</span>
          </button>

          {/* Theme toggle */}
          <button
            type="button"
            onClick={onToggleTheme}
            aria-label={theme === 'dark' ? t.toLightAria : t.toDarkAria}
            title={theme === 'dark' ? t.toLightTitle : t.toDarkTitle}
            className="flex h-8 w-8 sm:h-9 sm:w-9 shrink-0 items-center justify-center rounded-lg border border-[var(--border-strong)] bg-[var(--bg-elevated)] text-[var(--accent-gold)] hover:bg-[var(--bg-hover)] transition-colors"
          >
            {theme === 'dark' ? (
              <Sun className="h-4 w-4" strokeWidth={1.75} />
            ) : (
              <Moon className="h-4 w-4" strokeWidth={1.75} />
            )}
          </button>
        </div>
      </div>

      {/* Expandable mobile search bar */}
      {mobileSearchOpen && (
        <div className="border-t border-[var(--border-subtle)] px-4 py-2.5 sm:hidden">
          <div className="relative">
            <Search
              className="pointer-events-none absolute top-1/2 start-3 h-4 w-4 -translate-y-1/2 text-[var(--text-muted)]"
              strokeWidth={1.75}
            />
            <input
              type="search"
              value={searchQuery}
              onChange={(e) => onSearchChange(e.target.value)}
              placeholder={t.searchPlaceholderMobile}
              autoFocus
              className="h-10 w-full rounded-lg border border-[var(--border-strong)] bg-[var(--bg-canvas)] ps-9 pe-9 text-sm text-[var(--text-primary)] placeholder:text-[var(--text-muted)] focus:border-[var(--accent-gold)] focus:outline-none"
            />
            {searchQuery && (
              <button
                type="button"
                onClick={() => onSearchChange('')}
                aria-label={t.clearSearch}
                className="absolute top-1/2 end-2.5 -translate-y-1/2 rounded p-0.5 text-[var(--text-muted)]"
              >
                <X className="h-4 w-4" />
              </button>
            )}
          </div>
        </div>
      )}

      {/* Signature 3-band Atari sunset stripe */}
      <div className="retro-stripe" aria-hidden="true" />
    </header>
  );
}
