import { Gamepad2, Heart, Play, ShieldCheck, Trash2, X } from 'lucide-react';
import type { GameItem } from '../data/games';
import { CrtPreviewScreen, MiniScreenThumb } from './CartridgeArt';
import { TRANSLATIONS, type Language } from '../i18n';

interface DetailPanelContentProps {
  lang: Language;
  game: GameItem;
  isFavorite: boolean;
  scanlines: boolean;
  gamepadConnected: boolean;
  onToggleFavorite: () => void;
  onLaunch: () => void;
  onOpenSettings: () => void;
  onDeleteGame?: () => void;
  onCloseMobile?: () => void;
}

function DetailPanelContent({
  lang,
  game,
  isFavorite,
  scanlines,
  gamepadConnected,
  onToggleFavorite,
  onLaunch,
  onOpenSettings,
  onDeleteGame,
  onCloseMobile,
}: DetailPanelContentProps) {
  const t = TRANSLATIONS[lang];
  const subtitle = lang === 'en' ? game.englishSubtitle : game.arabicSubtitle;
  const description = lang === 'en' ? game.descriptionEn : game.descriptionAr;
  const isMobileSheet = Boolean(onCloseMobile);

  if (isMobileSheet) {
    return (
      <div className="flex flex-col gap-3">
        {/* Drag handle */}
        <div
          className="mx-auto -mt-1 h-1 w-10 rounded-full bg-[var(--border-strong)]/60"
          aria-hidden="true"
        />

        {/* Sheet header row */}
        <div className="flex items-center justify-between">
          <h2 className="text-sm font-bold text-[var(--text-primary)]">{t.detailMobileTitle}</h2>
          <div className="flex items-center gap-1.5">
            {game.isUserImported && onDeleteGame && (
              <button
                type="button"
                onClick={onDeleteGame}
                aria-label={t.removeFromLib}
                title={t.removeFromLib}
                className="flex h-8 w-8 items-center justify-center rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-elevated)] text-[var(--text-secondary)] hover:border-red-500/40 hover:bg-red-500/10 hover:text-red-400 transition-colors"
              >
                <Trash2 className="h-4 w-4" strokeWidth={1.75} />
              </button>
            )}
            <button
              type="button"
              onClick={onCloseMobile}
              aria-label={t.closeAria}
              className="flex h-8 w-8 items-center justify-center rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-elevated)] text-[var(--text-secondary)]"
            >
              <X className="h-4 w-4" strokeWidth={1.75} />
            </button>
          </div>
        </div>

        {/* Compact cartridge header (no CRT TV on mobile) */}
        <div className="flex items-center gap-3">
          <MiniScreenThumb game={game} scanlines={scanlines} onClick={onLaunch} />

          <div className="flex-1 min-w-0 space-y-1">
            <div className="flex items-center justify-between gap-2">
              <h3 className="font-pixel text-base font-bold text-[var(--text-primary)] leading-snug break-words">
                <bdi dir="ltr">{game.title}</bdi>
              </h3>
              <button
                type="button"
                onClick={onToggleFavorite}
                aria-label={isFavorite ? t.removeFavAria : t.addFavAria}
                className={`flex h-8 w-8 shrink-0 items-center justify-center rounded-lg border transition-colors ${
                  isFavorite
                    ? 'border-[var(--accent)] bg-[var(--accent-soft)] text-[var(--accent)]'
                    : 'border-[var(--border-subtle)] bg-[var(--bg-elevated)] text-[var(--text-secondary)] hover:text-[var(--text-primary)]'
                }`}
              >
                <Heart
                  className="h-4 w-4"
                  strokeWidth={1.75}
                  fill={isFavorite ? 'currentColor' : 'none'}
                />
              </button>
            </div>
            <div className="flex items-center gap-2 flex-wrap">
              <span className="inline-flex shrink-0 items-center gap-1 rounded-full border border-[var(--status-ok-border)] bg-[var(--status-ok-bg)] px-2 py-0.5 text-[10px] font-semibold text-[var(--status-ok)]">
                <span className="h-1.5 w-1.5 rounded-full bg-[var(--status-ok)]" aria-hidden="true" />
                {t.readyBadge}
              </span>
              <span className="text-xs font-medium text-[var(--text-secondary)] truncate">
                {subtitle}
              </span>
            </div>
          </div>
        </div>

        {/* Primary actions immediately visible above the fold */}
        <div className="flex items-center gap-2 pt-0.5">
          <button
            type="button"
            onClick={onLaunch}
            className="arcade-btn flex flex-1 items-center justify-center gap-2 rounded-xl bg-[var(--accent)] px-4 h-11 text-sm font-bold text-[#fff8ea]"
          >
            <Play className="h-4 w-4 fill-current" strokeWidth={2} />
            <span>{t.playBtn}</span>
          </button>
          <button
            type="button"
            onClick={onOpenSettings}
            title={gamepadConnected ? t.gamepadSettingsConnectedTitle : t.gamepadSettingsTitle}
            aria-label={t.gamepadSettingsTitle}
            className={`flex h-11 w-11 shrink-0 items-center justify-center rounded-xl border transition-colors ${
              gamepadConnected
                ? 'border-[var(--status-ok-border)] bg-[var(--status-ok-bg)] text-[var(--status-ok)]'
                : 'border-[var(--border-subtle)] bg-[var(--bg-elevated)] text-[var(--text-secondary)] hover:text-[var(--text-primary)]'
            }`}
          >
            <Gamepad2 className="h-5 w-5" strokeWidth={1.75} />
          </button>
        </div>

        {/* Compact 2x2 retro specs table */}
        <dl className="grid grid-cols-2 overflow-hidden rounded-xl border border-[var(--border-subtle)] bg-[var(--bg-canvas)] text-[11px] tabular-nums">
          <div className="border-b border-e border-[var(--border-subtle)] px-2.5 py-2">
            <dt className="text-[10px] text-[var(--text-muted)]">{t.specSystem}</dt>
            <dd className="mt-0.5 font-display font-semibold text-[var(--text-primary)] truncate">
              <bdi dir="ltr">
                {game.system === 'nes'
                  ? 'NES / Famicom'
                  : game.system === 'gba'
                    ? 'Game Boy Advance'
                    : 'Atari 2600'}
              </bdi>
            </dd>
          </div>
          <div className="border-b border-[var(--border-subtle)] px-2.5 py-2">
            <dt className="text-[10px] text-[var(--text-muted)]">{t.specSize}</dt>
            <dd className="mt-0.5 font-display font-semibold text-[var(--text-primary)] truncate">
              <bdi dir="ltr">{game.fileSize}</bdi>
            </dd>
          </div>
          <div className="border-e border-[var(--border-subtle)] px-2.5 py-2">
            <dt className="text-[10px] text-[var(--text-muted)]">{t.specChip}</dt>
            <dd className="mt-0.5 font-display font-semibold text-[var(--text-primary)] truncate">
              <bdi dir="ltr">
                {game.mapper ||
                  (game.system === 'nes'
                    ? 'Standard'
                    : game.system === 'gba'
                      ? 'GBA ROM'
                      : 'ROM')}
              </bdi>
            </dd>
          </div>
          <div className="px-2.5 py-2">
            <dt className="text-[10px] text-[var(--text-muted)]">{t.specFileName}</dt>
            <dd
              title={game.fileName}
              className="mt-0.5 font-display font-semibold text-[var(--text-primary)] break-all leading-snug"
            >
              <bdi dir="ltr">{game.fileName}</bdi>
            </dd>
          </div>
        </dl>

        {/* Concise local storage note */}
        <div className="flex items-center justify-center gap-1.5 text-[11px] text-[var(--text-muted)] pt-0.5">
          <ShieldCheck className="h-3.5 w-3.5 shrink-0" strokeWidth={1.75} />
          <span>{t.mobileLocalNote}</span>
        </div>
      </div>
    );
  }

  return (
    <div className="flex flex-col gap-4">
      {/* Vintage 1980s CRT Television Preview (click to play) */}
      <CrtPreviewScreen game={game} scanlines={scanlines} onClick={onLaunch} />

      {/* Title, ready indicator & favorite */}
      <div className="flex items-start justify-between gap-2.5">
        <div className="min-w-0">
          <div className="flex flex-wrap items-center gap-2">
            <h2 className="font-pixel text-base sm:text-lg font-bold text-[var(--text-primary)] leading-snug break-words">
              <bdi dir="ltr">{game.title}</bdi>
            </h2>
            <span className="inline-flex shrink-0 items-center gap-1 rounded-full border border-[var(--status-ok-border)] bg-[var(--status-ok-bg)] px-2 py-0.5 text-[10px] font-semibold text-[var(--status-ok)]">
              <span className="h-1.5 w-1.5 rounded-full bg-[var(--status-ok)]" aria-hidden="true" />
              {t.readyBadge}
            </span>
          </div>
          <p className="mt-1 text-xs font-medium text-[var(--text-secondary)]">
            {subtitle}
          </p>
        </div>

        <button
          type="button"
          onClick={onToggleFavorite}
          aria-label={isFavorite ? t.removeFavAria : t.addFavAria}
          className={`flex h-9 w-9 shrink-0 items-center justify-center rounded-lg border transition-colors ${
            isFavorite
              ? 'border-[var(--accent)] bg-[var(--accent-soft)] text-[var(--accent)]'
              : 'border-[var(--border-subtle)] bg-[var(--bg-elevated)] text-[var(--text-secondary)] hover:text-[var(--text-primary)]'
          }`}
        >
          <Heart className="h-4 w-4" strokeWidth={1.75} fill={isFavorite ? 'currentColor' : 'none'} />
        </button>
      </div>

      {/* Crisp 2-column hairline retro specs table */}
      <dl className="grid grid-cols-2 overflow-hidden rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-canvas)] text-[11px] tabular-nums">
        <div className="border-b border-e border-[var(--border-subtle)] px-3 py-2">
          <dt className="text-[10px] text-[var(--text-muted)]">{t.specSystem}</dt>
          <dd className="mt-0.5 font-display font-semibold text-[var(--text-primary)] truncate">
            <bdi dir="ltr">
              {game.system === 'nes'
                ? 'NES / Famicom'
                : game.system === 'gba'
                  ? 'Game Boy Advance'
                  : 'Atari 2600'}
            </bdi>
          </dd>
        </div>
        <div className="border-b border-[var(--border-subtle)] px-3 py-2">
          <dt className="text-[10px] text-[var(--text-muted)]">{t.specSize}</dt>
          <dd className="mt-0.5 font-display font-semibold text-[var(--text-primary)] truncate">
            <bdi dir="ltr">{game.fileSize}</bdi>
          </dd>
        </div>
        <div className="border-e border-[var(--border-subtle)] px-3 py-2">
          <dt className="text-[10px] text-[var(--text-muted)]">{t.specChip}</dt>
          <dd className="mt-0.5 font-display font-semibold text-[var(--text-primary)] truncate">
            <bdi dir="ltr">
              {game.mapper ||
                (game.system === 'nes'
                  ? 'Standard'
                  : game.system === 'gba'
                    ? 'GBA ROM'
                    : 'ROM')}
            </bdi>
          </dd>
        </div>
        <div className="px-3 py-2">
          <dt className="text-[10px] text-[var(--text-muted)]">{t.specFileName}</dt>
          <dd
            title={game.fileName}
            className="mt-0.5 font-display font-semibold text-[var(--text-primary)] break-all leading-snug"
          >
            <bdi dir="ltr">{game.fileName}</bdi>
          </dd>
        </div>
      </dl>

      {/* Description */}
      <p className="text-[12.5px] leading-relaxed text-[var(--text-secondary)]">
        {description}
      </p>

      {/* Primary actions */}
      <div className="flex items-center gap-2 pt-0.5">
        <button
          type="button"
          onClick={onLaunch}
          className="arcade-btn flex flex-1 items-center justify-center gap-2 rounded-lg bg-[var(--accent)] px-4 py-3 text-sm font-bold text-[#fff8ea]"
        >
          <Play className="h-4 w-4 fill-current" strokeWidth={2} />
          <span>{t.playBtn}</span>
        </button>
        <button
          type="button"
          onClick={onOpenSettings}
          title={gamepadConnected ? t.gamepadSettingsConnectedTitle : t.gamepadSettingsTitle}
          aria-label={t.gamepadSettingsTitle}
          className={`flex h-11 w-11 shrink-0 items-center justify-center rounded-lg border transition-colors ${
            gamepadConnected
              ? 'border-[var(--status-ok-border)] bg-[var(--status-ok-bg)] text-[var(--status-ok)]'
              : 'border-[var(--border-subtle)] bg-[var(--bg-elevated)] text-[var(--text-secondary)] hover:text-[var(--text-primary)]'
          }`}
        >
          <Gamepad2 className="h-5 w-5" strokeWidth={1.75} />
        </button>
      </div>

      {game.isUserImported && onDeleteGame && (
        <button
          type="button"
          onClick={onDeleteGame}
          className="flex w-full items-center justify-center gap-1.5 rounded-lg border border-[var(--border-subtle)] bg-transparent px-3 py-2 text-xs font-medium text-[var(--text-muted)] hover:border-red-500/40 hover:bg-red-500/10 hover:text-red-400 transition-colors"
        >
          <Trash2 className="h-3.5 w-3.5" strokeWidth={1.75} />
          <span>{t.removeFromLib}</span>
        </button>
      )}
    </div>
  );
}

export function DetailPanel({
  lang,
  game,
  isFavorite,
  scanlines,
  gamepadConnected,
  onToggleFavorite,
  onLaunch,
  onOpenSettings,
  onDeleteGame,
  mobileOpen,
  onCloseMobile,
}: {
  lang: Language;
  game: GameItem | null;
  isFavorite: boolean;
  scanlines: boolean;
  gamepadConnected: boolean;
  onToggleFavorite: () => void;
  onLaunch: () => void;
  onOpenSettings: () => void;
  onDeleteGame?: () => void;
  mobileOpen: boolean;
  onCloseMobile: () => void;
}) {
  const t = TRANSLATIONS[lang];

  if (!game) {
    return (
      <aside className="hidden lg:flex w-80 shrink-0 flex-col items-center justify-center border-s border-[var(--border-subtle)] bg-[var(--bg-surface)] p-6 text-center">
        <p className="text-sm text-[var(--text-muted)]">{t.selectPrompt}</p>
      </aside>
    );
  }

  return (
    <>
      {/* Desktop Inspector Rail */}
      <aside className="hidden lg:flex w-80 xl:w-[348px] shrink-0 flex-col overflow-y-auto border-s border-[var(--border-subtle)] bg-[var(--bg-surface)] p-5">
        <DetailPanelContent
          lang={lang}
          game={game}
          isFavorite={isFavorite}
          scanlines={scanlines}
          gamepadConnected={gamepadConnected}
          onToggleFavorite={onToggleFavorite}
          onLaunch={onLaunch}
          onOpenSettings={onOpenSettings}
          onDeleteGame={onDeleteGame}
        />
      </aside>

      {/* Mobile Drawer */}
      {mobileOpen && (
        <div
          className="fixed inset-0 z-40 flex items-end bg-black/60 lg:hidden"
          onClick={onCloseMobile}
        >
          <div
            className="w-full max-h-[88vh] overflow-y-auto rounded-t-[24px] border-t border-[var(--border-subtle)] bg-[var(--bg-surface)] p-4 pt-3 safe-pb"
            onClick={(e) => e.stopPropagation()}
          >
            <DetailPanelContent
              lang={lang}
              game={game}
              isFavorite={isFavorite}
              scanlines={scanlines}
              gamepadConnected={gamepadConnected}
              onToggleFavorite={onToggleFavorite}
              onLaunch={onLaunch}
              onOpenSettings={onOpenSettings}
              onDeleteGame={onDeleteGame}
              onCloseMobile={onCloseMobile}
            />
          </div>
        </div>
      )}
    </>
  );
}
