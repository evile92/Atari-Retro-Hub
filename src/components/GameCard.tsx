import React from 'react';
import { Heart } from 'lucide-react';
import type { GameItem } from '../data/games';
import { CartridgeArt } from './CartridgeArt';
import { TRANSLATIONS, type Language } from '../i18n';

interface GameCardProps {
  lang: Language;
  game: GameItem;
  selected: boolean;
  isFavorite: boolean;
  onSelect: () => void;
  onToggleFavorite: (e: React.MouseEvent) => void;
}

export function GameCard({
  lang,
  game,
  selected,
  isFavorite,
  onSelect,
  onToggleFavorite,
}: GameCardProps) {
  const t = TRANSLATIONS[lang];
  const subtitle =
    lang === 'en'
      ? game.gameCountLabelEn || game.genreEn
      : game.gameCountLabel || game.genreAr;

  return (
    <div
      role="button"
      tabIndex={0}
      onClick={onSelect}
      onKeyDown={(e) => {
        if (e.key === 'Enter' || e.key === ' ') {
          e.preventDefault();
          onSelect();
        }
      }}
      className={`group relative flex flex-col items-center cursor-pointer focus:outline-none focus-visible:ring-2 focus-visible:ring-[var(--accent-gold)] rounded-xl p-1 transition-transform duration-200 ${
        selected ? '-translate-y-2' : 'hover:-translate-y-1.5'
      }`}
    >
      {/* Physical plastic cartridge sitting directly on the shelf */}
      <div className="relative w-full max-w-[230px]">
        {selected && (
          <div
            className="pointer-events-none absolute -inset-1.5 rounded-2xl border-2 border-[var(--accent-gold)] bg-[var(--accent-gold-soft)]"
            aria-hidden="true"
          />
        )}

        <CartridgeArt game={game} className="relative z-10" />

        {/* Favorite toggle tucked cleanly at top-end corner */}
        <button
          type="button"
          onClick={onToggleFavorite}
          aria-label={isFavorite ? t.removeFavAria : t.addFavAria}
          className={`absolute top-2.5 end-2.5 z-20 flex h-7 w-7 items-center justify-center rounded-full border transition-colors ${
            isFavorite
              ? 'border-[#fff8ea]/70 bg-[#e54b27] text-white'
              : 'border-white/25 bg-black/55 text-white/85 opacity-80 group-hover:opacity-100 hover:bg-black/80'
          }`}
        >
          <Heart className="h-3.5 w-3.5" strokeWidth={2} fill={isFavorite ? 'currentColor' : 'none'} />
        </button>
      </div>

      {/* Physical wooden/retro shelf ledge directly beneath the cartridge pins */}
      <div className="relative z-10 mt-1 w-full max-w-[230px]">
        <div
          className={`h-2 w-full rounded-t-sm border-b-2 transition-colors ${
            selected
              ? 'bg-[var(--accent-gold)] border-[var(--accent)]'
              : 'bg-[var(--border-strong)] border-[var(--border-subtle)]'
          }`}
          aria-hidden="true"
        />
        <div className="mt-2 flex items-start justify-between gap-2 px-1">
          <div className="min-w-0">
            <div
              title={game.title}
              className="font-pixel text-xs font-bold text-[var(--text-primary)] line-clamp-2 leading-snug break-words"
            >
              <bdi dir="ltr">{game.title}</bdi>
            </div>
            <div className="text-[11px] font-medium text-[var(--text-muted)] truncate">
              {subtitle}
            </div>
          </div>
          <span className="shrink-0 rounded border border-[var(--border-strong)] bg-[var(--bg-surface)] px-1.5 py-0.5 font-pixel text-[9px] font-bold text-[var(--accent-gold)]">
            <bdi dir="ltr">
              {game.system === 'nes' ? 'NES' : game.system === 'gba' ? 'GBA' : '2600'}
            </bdi>
          </span>
        </div>
      </div>
    </div>
  );
}
