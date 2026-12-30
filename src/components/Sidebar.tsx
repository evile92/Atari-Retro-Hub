import React from 'react';
import {
  Clock,
  Cpu,
  Gamepad2,
  Heart,
  Layers,
  LayoutGrid,
  Plus,
  Settings,
} from 'lucide-react';
import type { TopNavTab } from './TopBar';
import { TRANSLATIONS, type Language } from '../i18n';

export type CategoryFilter =
  | 'all'
  | 'multicart'
  | 'nes'
  | 'atari2600'
  | 'gba'
  | 'favorites'
  | 'recent';

export interface CategoryCounts {
  all: number;
  multicart: number;
  nes: number;
  atari2600: number;
  gba: number;
  favorites: number;
  recent: number;
}

interface SidebarProps {
  lang: Language;
  activeCategory: CategoryFilter;
  onSelectCategory: (cat: CategoryFilter) => void;
  counts: CategoryCounts;
  onOpenImport: () => void;
}

function getCategoryItems(lang: Language) {
  const t = TRANSLATIONS[lang];
  const primary: {
    id: CategoryFilter;
    label: string;
    icon: React.ComponentType<{ className?: string; strokeWidth?: number }>;
  }[] = [
    { id: 'all', label: t.catAll, icon: LayoutGrid },
    { id: 'multicart', label: t.catMulticart, icon: Layers },
    { id: 'nes', label: t.catNes, icon: Gamepad2 },
    { id: 'gba', label: t.catGba, icon: Gamepad2 },
    { id: 'atari2600', label: t.catAtari2600, icon: Cpu },
  ];

  const secondary: typeof primary = [
    { id: 'favorites', label: t.catFavorites, icon: Heart },
    { id: 'recent', label: t.catRecent, icon: Clock },
  ];

  return { primary, secondary };
}

export function Sidebar({
  lang,
  activeCategory,
  onSelectCategory,
  counts,
  onOpenImport,
}: SidebarProps) {
  const t = TRANSLATIONS[lang];
  const { primary, secondary } = getCategoryItems(lang);

  const renderItem = (item: (typeof primary)[number]) => {
    const Icon = item.icon;
    const isActive = activeCategory === item.id;
    return (
      <button
        key={item.id}
        type="button"
        onClick={() => onSelectCategory(item.id)}
        className={`flex w-full items-center justify-between gap-2 rounded-lg px-3 py-2.5 text-sm font-semibold transition-colors ${
          isActive
            ? 'bg-[var(--accent)] text-[#fff8ea] border border-[var(--arcade-lip)]'
            : 'border border-transparent text-[var(--text-secondary)] hover:bg-[var(--bg-hover)] hover:text-[var(--text-primary)]'
        }`}
      >
        <span className="flex items-center gap-2.5 min-w-0">
          <Icon className="h-4 w-4 shrink-0" strokeWidth={1.75} />
          <span className="truncate">{item.label}</span>
        </span>
        <span
          className={`tabular-nums text-xs px-1.5 py-0.5 rounded-md ${
            isActive
              ? 'bg-white/20 text-white'
              : 'bg-[var(--bg-elevated)] text-[var(--text-muted)]'
          }`}
        >
          {counts[item.id]}
        </span>
      </button>
    );
  };

  return (
    <aside className="hidden lg:flex w-60 shrink-0 flex-col border-e border-[var(--border-subtle)] bg-[var(--bg-surface)] p-3.5">
      <div className="space-y-1">{primary.map(renderItem)}</div>

      <div className="my-3.5 border-t border-[var(--border-subtle)]" />

      <div className="space-y-1">{secondary.map(renderItem)}</div>

      <div className="mt-auto pt-4">
        <button
          type="button"
          onClick={onOpenImport}
          className="flex w-full items-center justify-center gap-2 rounded-lg border border-dashed border-[var(--border-strong)] bg-[var(--bg-elevated)] px-3 py-2.5 text-sm font-medium text-[var(--text-primary)] hover:border-[var(--accent)] hover:bg-[var(--accent-soft)] transition-colors"
        >
          <Plus className="h-4 w-4 shrink-0" strokeWidth={2} />
          <span>{t.importGamesBtn}</span>
        </button>
        <p className="mt-2 text-center text-[11px] text-[var(--text-muted)]">
          {t.supportedFormatsPrefix} <bdi dir="ltr">.nes</bdi>، <bdi dir="ltr">.a26</bdi>،{' '}
          <bdi dir="ltr">.gba</bdi> {t.supportedFormatsAnd} <bdi dir="ltr">.zip</bdi>
        </p>
      </div>
    </aside>
  );
}

export function MobileCategoryChips({
  lang,
  activeCategory,
  onSelectCategory,
  counts,
}: {
  lang: Language;
  activeCategory: CategoryFilter;
  onSelectCategory: (cat: CategoryFilter) => void;
  counts: CategoryCounts;
}) {
  const { primary, secondary } = getCategoryItems(lang);
  const allItems = [...primary, ...secondary];
  return (
    <div className="relative lg:hidden">
      <div className="flex items-center gap-2 overflow-x-auto pb-1 pe-6 no-scrollbar">
        {allItems.map((item) => {
          const active = activeCategory === item.id;
          return (
            <button
              key={item.id}
              type="button"
              onClick={() => onSelectCategory(item.id)}
              className={`flex shrink-0 items-center gap-1.5 rounded-full border px-3 py-1.5 text-xs font-medium transition-colors whitespace-nowrap ${
                active
                  ? 'border-[var(--accent)] bg-[var(--accent)] text-white'
                  : 'border-[var(--border-subtle)] bg-[var(--bg-surface)] text-[var(--text-secondary)]'
              }`}
            >
              <span>{item.label}</span>
              <span className={`tabular-nums ${active ? 'text-white/85' : 'text-[var(--text-muted)]'}`}>
                {counts[item.id]}
              </span>
            </button>
          );
        })}
      </div>
      <div
        aria-hidden="true"
        className="pointer-events-none absolute inset-y-0 end-0 w-7 ltr:bg-gradient-to-l rtl:bg-gradient-to-r from-[var(--bg-canvas)] to-transparent"
      />
    </div>
  );
}

export function MobileBottomNav({
  lang,
  activeTab,
  onTabChange,
  onOpenImport,
}: {
  lang: Language;
  activeTab: TopNavTab;
  onTabChange: (tab: TopNavTab) => void;
  onOpenImport: () => void;
}) {
  const t = TRANSLATIONS[lang];
  const btnCls = (active: boolean) =>
    `flex flex-1 flex-col items-center justify-center gap-1 py-2 text-[11px] font-medium transition-colors ${
      active ? 'text-[var(--accent)]' : 'text-[var(--text-muted)]'
    }`;

  return (
    <nav
      className="fixed inset-x-0 bottom-0 z-30 flex md:hidden border-t border-[var(--border-subtle)] bg-[var(--bg-surface)] safe-pb"
      aria-label={t.bottomNavAria}
    >
      <button
        type="button"
        onClick={() => onTabChange('games')}
        className={btnCls(activeTab === 'games' || activeTab === 'home')}
      >
        <Gamepad2 className="h-5 w-5" strokeWidth={1.75} />
        <span>{t.navGames}</span>
      </button>
      <button
        type="button"
        onClick={() => onTabChange('favorites')}
        className={btnCls(activeTab === 'favorites')}
      >
        <Heart className="h-5 w-5" strokeWidth={1.75} />
        <span>{t.navFavorites}</span>
      </button>
      <button type="button" onClick={onOpenImport} className={btnCls(false)}>
        <Plus className="h-5 w-5" strokeWidth={1.75} />
        <span>{t.navAdd}</span>
      </button>
      <button
        type="button"
        onClick={() => onTabChange('settings')}
        className={btnCls(activeTab === 'settings')}
      >
        <Settings className="h-5 w-5" strokeWidth={1.75} />
        <span>{t.navSettings}</span>
      </button>
    </nav>
  );
}
