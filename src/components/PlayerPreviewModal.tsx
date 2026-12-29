import { useEffect, useRef, useState } from 'react';
import {
  AlertTriangle,
  FolderPlus,
  Gamepad2,
  Loader2,
  Maximize2,
  Minimize2,
  RotateCcw,
  Settings,
  X,
} from 'lucide-react';
import type { GameItem } from '../data/games';
import { CrtPreviewScreen } from './CartridgeArt';
import { getRomBlob } from '../utils/romStorage';
import { TRANSLATIONS, type Language } from '../i18n';

interface PlayerPreviewModalProps {
  lang: Language;
  game: GameItem | null;
  scanlines: boolean;
  gamepadConnected: boolean;
  onClose: () => void;
  onOpenSettings: () => void;
  onOpenImport: () => void;
}

export function PlayerPreviewModal({
  lang,
  game,
  scanlines,
  gamepadConnected,
  onClose,
  onOpenSettings,
  onOpenImport,
}: PlayerPreviewModalProps) {
  const t = TRANSLATIONS[lang];
  const containerRef = useRef<HTMLDivElement>(null);
  const iframeRef = useRef<HTMLIFrameElement>(null);
  const [resolvedUrl, setResolvedUrl] = useState<string | null>(null);
  const [loadingRom, setLoadingRom] = useState(false);
  const [romError, setRomError] = useState<string | null>(null);
  const [reloadKey, setReloadKey] = useState(0);
  const [isFullscreen, setIsFullscreen] = useState(false);

  const isPlayable = Boolean(game?.romUrl || game?.isUserImported);

  useEffect(() => {
    if (!game) {
      setResolvedUrl(null);
      setLoadingRom(false);
      setRomError(null);
      return;
    }

    let cancelled = false;
    let blobUrlToRevoke: string | null = null;

    setRomError(null);
    setReloadKey(0);

    if (game.romUrl) {
      setResolvedUrl(game.romUrl);
      setLoadingRom(false);
    } else if (game.isUserImported) {
      setResolvedUrl(null);
      setLoadingRom(true);
      getRomBlob(game.id)
        .then((blob) => {
          if (cancelled) return;
          if (!blob) {
            setRomError(TRANSLATIONS[lang].playerMissingRom);
            setLoadingRom(false);
            return;
          }
          blobUrlToRevoke = URL.createObjectURL(blob);
          setResolvedUrl(blobUrlToRevoke);
          setLoadingRom(false);
        })
        .catch(() => {
          if (cancelled) return;
          setRomError(TRANSLATIONS[lang].playerReadError);
          setLoadingRom(false);
        });
    } else {
      setResolvedUrl(null);
      setLoadingRom(false);
    }

    return () => {
      cancelled = true;
      if (blobUrlToRevoke) {
        URL.revokeObjectURL(blobUrlToRevoke);
      }
    };
  }, [game, lang]);

  useEffect(() => {
    if (!game) return;
    const onKey = (e: KeyboardEvent) => {
      if (e.key === 'Escape' && !document.fullscreenElement) {
        onClose();
      }
    };
    const onFsChange = () => {
      setIsFullscreen(Boolean(document.fullscreenElement));
    };
    window.addEventListener('keydown', onKey);
    document.addEventListener('fullscreenchange', onFsChange);
    return () => {
      window.removeEventListener('keydown', onKey);
      document.removeEventListener('fullscreenchange', onFsChange);
    };
  }, [game, onClose]);

  if (!game) return null;

  const emulatorSrc = resolvedUrl
    ? `/emulator.html?url=${encodeURIComponent(resolvedUrl)}&core=${encodeURIComponent(
        game.system
      )}&name=${encodeURIComponent(game.title)}&scanlines=${scanlines ? '1' : '0'}&lang=${lang}`
    : null;

  const toggleFullscreen = () => {
    if (!document.fullscreenElement) {
      const target = containerRef.current || document.documentElement;
      target.requestFullscreen?.().catch(() => {});
    } else {
      document.exitFullscreen?.().catch(() => {});
    }
  };

  return (
    <div
      ref={containerRef}
      className="fixed inset-0 z-50 flex flex-col bg-[#0e0c0a] text-[#f5ebd6]"
      role="dialog"
      aria-modal="true"
      aria-label={`${t.playerTitlePrefix} ${game.title}`}
    >
      {/* Top toolbar */}
      <div className="shrink-0 bg-[#181411]">
        <div className="flex flex-wrap items-center justify-between gap-2.5 px-3 sm:px-4 py-2.5">
          <div className="flex items-center gap-2.5 min-w-0">
            <button
              type="button"
              onClick={onClose}
              className="flex h-9 w-9 shrink-0 items-center justify-center rounded-lg border border-[#3a3027] bg-[#241e19] text-[#f5ebd6] hover:bg-[#302822] transition-colors"
              aria-label={t.playerCloseAria}
            >
              <X className="h-4 w-4" strokeWidth={2} />
            </button>
            <div className="min-w-0">
              <div className="font-pixel text-xs sm:text-sm font-bold text-[#f5ebd6] truncate">
                <bdi dir="ltr">{game.title}</bdi>
              </div>
              <div className="text-[11px] text-[#a6967f] truncate">
                <bdi dir="ltr">{game.fileName}</bdi>
                {' • '}
                <bdi dir="ltr">{game.system === 'nes' ? 'NES (FCEUmm)' : 'Atari 2600 (Stella)'}</bdi>
              </div>
            </div>
          </div>

          <div className="flex items-center gap-1.5 sm:gap-2">
            <span
              className={`hidden sm:inline-flex items-center gap-1.5 rounded-full border px-2.5 py-1 text-[11px] font-medium ${
                gamepadConnected
                  ? 'border-emerald-500/35 bg-emerald-500/10 text-emerald-300'
                  : 'border-[#3a3027] bg-[#241e19] text-[#a6967f]'
              }`}
            >
              <Gamepad2 className="h-3.5 w-3.5" strokeWidth={1.75} />
              {gamepadConnected ? t.playerPadConnected : t.playerPadFallback}
            </span>

            {isPlayable && emulatorSrc && (
              <button
                type="button"
                onClick={() => setReloadKey((k) => k + 1)}
                title={t.playerRestart}
                className="flex items-center gap-1.5 rounded-lg border border-[#3a3027] bg-[#241e19] px-2.5 py-1.5 text-xs text-[#f5ebd6] hover:bg-[#302822] transition-colors"
              >
                <RotateCcw className="h-3.5 w-3.5" strokeWidth={1.75} />
                <span className="hidden sm:inline">{t.playerRestart}</span>
              </button>
            )}

            <button
              type="button"
              onClick={() => {
                onClose();
                onOpenSettings();
              }}
              className="flex items-center gap-1.5 rounded-lg border border-[#3a3027] bg-[#241e19] px-2.5 py-1.5 text-xs text-[#f5ebd6] hover:bg-[#302822] transition-colors"
            >
              <Settings className="h-3.5 w-3.5" strokeWidth={1.75} />
              <span className="hidden sm:inline">{t.playerControls}</span>
            </button>

            <button
              type="button"
              onClick={toggleFullscreen}
              aria-label={isFullscreen ? t.playerExitFs : t.playerEnterFs}
              title={isFullscreen ? t.playerExitFs : t.playerEnterFs}
              className="flex h-8 w-8 items-center justify-center rounded-lg border border-[#3a3027] bg-[#241e19] text-[#f5ebd6] hover:bg-[#302822] transition-colors"
            >
              {isFullscreen ? (
                <Minimize2 className="h-3.5 w-3.5" strokeWidth={1.75} />
              ) : (
                <Maximize2 className="h-3.5 w-3.5" strokeWidth={1.75} />
              )}
            </button>
          </div>
        </div>
        <div className="retro-stripe" aria-hidden="true" />
      </div>

      {/* Main Stage */}
      {isPlayable ? (
        <div className="relative flex flex-1 min-h-0 flex-col bg-[#14110f]">
          {loadingRom && (
            <div className="flex flex-1 flex-col items-center justify-center gap-3 p-6 text-center">
              <Loader2 className="h-8 w-8 animate-spin text-[#e6a82e]" strokeWidth={2} />
              <p className="text-sm font-medium text-[#cbbca5]">{t.playerLoading}</p>
            </div>
          )}

          {romError && !loadingRom && (
            <div className="flex flex-1 items-center justify-center p-6">
              <div className="max-w-md rounded-xl border-2 border-[#3a3027] bg-[#1c1815] p-6 text-center space-y-3">
                <AlertTriangle className="mx-auto h-8 w-8 text-[#f59e0b]" strokeWidth={1.75} />
                <h3 className="text-base font-bold text-[#f5ebd6]">{t.playerCantLaunch}</h3>
                <p className="text-xs sm:text-sm leading-relaxed text-[#c5b69e]">{romError}</p>
                <div className="flex items-center justify-center gap-2 pt-2">
                  <button
                    type="button"
                    onClick={() => {
                      onClose();
                      onOpenImport();
                    }}
                    className="arcade-btn inline-flex items-center gap-1.5 rounded-lg bg-[#e54b27] px-4 py-2 text-xs font-bold text-[#fff8ea]"
                  >
                    <FolderPlus className="h-4 w-4" strokeWidth={1.75} />
                    {t.playerAddRomBtn}
                  </button>
                  <button
                    type="button"
                    onClick={onClose}
                    className="rounded-lg border border-[#3a3027] bg-[#241e19] px-4 py-2 text-xs font-semibold text-[#f5ebd6]"
                  >
                    {t.playerCloseBtn}
                  </button>
                </div>
              </div>
            </div>
          )}

          {emulatorSrc && !loadingRom && !romError && (
            <div
              className="relative flex-1 min-h-0 w-full"
              onClick={() => {
                iframeRef.current?.focus();
                iframeRef.current?.contentWindow?.focus();
              }}
            >
              <iframe
                key={reloadKey}
                ref={iframeRef}
                src={emulatorSrc}
                title={game.title}
                allow="autoplay; fullscreen; gamepad"
                allowFullScreen
                onLoad={() => {
                  iframeRef.current?.focus();
                  iframeRef.current?.contentWindow?.focus();
                }}
                className="h-full w-full border-0 block bg-[#14110f]"
              />
            </div>
          )}

          {/* Slim controls hint bar */}
          <div className="shrink-0 flex flex-wrap items-center justify-between gap-2 border-t border-[#2c241d] bg-[#181411] px-4 py-1.5 text-[11px] text-[#a6967f]">
            <span>{t.playerHintMain}</span>
            <span>{t.playerHintSub}</span>
          </div>
        </div>
      ) : (
        <div className="flex flex-1 items-center justify-center p-4 sm:p-8 overflow-auto">
          <div className="w-full max-w-2xl">
            <div className="relative overflow-hidden rounded-xl border-2 border-[#3a3027] bg-[#14100d] p-2 sm:p-3 retro-card-shadow">
              <CrtPreviewScreen game={game} scanlines={scanlines} className="border-[#3a3027]" />
              <div className="absolute inset-2 sm:inset-3 flex items-center justify-center rounded-lg bg-[#0e0b09]/80 p-5 text-center">
                <div className="max-w-md space-y-3">
                  <div className="mx-auto inline-flex items-center gap-2 rounded-full border border-[#e6a82e]/45 bg-[#e6a82e]/15 px-3 py-1 text-xs font-semibold text-[#f5c762]">
                    {t.playerPreviewBadge}
                  </div>
                  <h3 className="text-lg sm:text-xl font-bold text-[#f5ebd6]">
                    {t.playerPreviewTitle}
                  </h3>
                  <p className="text-xs sm:text-sm leading-relaxed text-[#cbbca5]">
                    {t.playerPreviewBody}
                  </p>
                  <div className="pt-2 flex flex-wrap items-center justify-center gap-2">
                    <button
                      type="button"
                      onClick={() => {
                        onClose();
                        onOpenImport();
                      }}
                      className="arcade-btn inline-flex items-center gap-2 rounded-lg bg-[#e54b27] px-5 py-2 text-xs sm:text-sm font-bold text-[#fff8ea]"
                    >
                      <FolderPlus className="h-4 w-4" strokeWidth={1.75} />
                      <span>{t.playerAddRomBtn}</span>
                    </button>
                    <button
                      type="button"
                      onClick={onClose}
                      className="rounded-lg border border-[#3a3027] bg-[#241e19] px-4 py-2 text-xs sm:text-sm font-semibold text-[#f5ebd6] hover:bg-[#302822]"
                    >
                      {t.playerBackBtn}
                    </button>
                  </div>
                </div>
              </div>
            </div>
          </div>
        </div>
      )}
    </div>
  );
}
