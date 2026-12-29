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
  Tv,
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
  tvFrame: boolean;
  onToggleTvFrame: () => void;
  gamepadConnected: boolean;
  onClose: () => void;
  onOpenSettings: () => void;
  onOpenImport: () => void;
}

export function PlayerPreviewModal({
  lang,
  game,
  scanlines,
  tvFrame,
  onToggleTvFrame,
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
  const [stageNode, setStageNode] = useState<HTMLDivElement | null>(null);
  const [stageSize, setStageSize] = useState<{ width: number; height: number }>({
    width: 0,
    height: 0,
  });

  const isPlayable = Boolean(game?.romUrl || game?.isUserImported);

  useEffect(() => {
    if (!stageNode) return;
    const measure = () => {
      const rect = stageNode.getBoundingClientRect();
      setStageSize((prev) =>
        Math.abs(prev.width - rect.width) < 1 && Math.abs(prev.height - rect.height) < 1
          ? prev
          : { width: rect.width, height: rect.height }
      );
    };
    measure();
    if (typeof ResizeObserver === 'function') {
      const ro = new ResizeObserver(measure);
      ro.observe(stageNode);
      return () => ro.disconnect();
    }
    window.addEventListener('resize', measure);
    return () => window.removeEventListener('resize', measure);
  }, [stageNode]);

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

  // Compute exact pixel dimensions for the curved CRT screen bay so the woodgrain
  // cabinet wraps tightly around the console's native aspect ratio with zero overflow.
  const useDesktopTvFrame = tvFrame && stageSize.width >= 768 && stageSize.height > 0;
  const aspectRatio = game.system === 'gba' ? 3 / 2 : 4 / 3;
  let screenStyle: { width: number; height: number } | undefined;
  if (useDesktopTvFrame) {
    const availH = Math.max(220, stageSize.height - 140);
    const availW = Math.max(300, stageSize.width - 236);
    const screenH = Math.floor(Math.min(availH, availW / aspectRatio));
    const screenW = Math.floor(screenH * aspectRatio);
    screenStyle = { width: screenW, height: screenH };
  }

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
                <bdi dir="ltr">
                  {game.system === 'nes'
                    ? 'NES (FCEUmm)'
                    : game.system === 'gba'
                      ? 'GBA (mGBA)'
                      : 'Atari 2600 (Stella)'}
                </bdi>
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
              <>
                <button
                  type="button"
                  onClick={onToggleTvFrame}
                  aria-pressed={tvFrame}
                  title={tvFrame ? t.playerTvFrameHide : t.playerTvFrameShow}
                  className={`hidden md:flex items-center gap-1.5 rounded-lg border px-2.5 py-1.5 text-xs font-medium transition-colors ${
                    tvFrame
                      ? 'border-[#e6a82e]/60 bg-[#e6a82e]/15 text-[#f5c762]'
                      : 'border-[#3a3027] bg-[#241e19] text-[#f5ebd6] hover:bg-[#302822]'
                  }`}
                >
                  <Tv className="h-3.5 w-3.5" strokeWidth={1.75} />
                  <span>{t.playerTvFrame}</span>
                </button>
                <button
                  type="button"
                  onClick={() => setReloadKey((k) => k + 1)}
                  title={t.playerRestart}
                  className="flex items-center gap-1.5 rounded-lg border border-[#3a3027] bg-[#241e19] px-2.5 py-1.5 text-xs text-[#f5ebd6] hover:bg-[#302822] transition-colors"
                >
                  <RotateCcw className="h-3.5 w-3.5" strokeWidth={1.75} />
                  <span className="hidden sm:inline">{t.playerRestart}</span>
                </button>
              </>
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
              ref={setStageNode}
              dir="ltr"
              className={`relative flex flex-1 min-h-0 w-full items-center justify-center overflow-hidden ${
                useDesktopTvFrame ? 'p-5 lg:p-6 bg-[#0e0c0a]' : 'p-0 bg-[#14110f]'
              }`}
              onClick={() => {
                iframeRef.current?.focus();
                iframeRef.current?.contentWindow?.focus();
              }}
            >
              {/* Woodgrain 1980s CRT TV Cabinet wrapper — DOM node stays stable so toggling never restarts the game */}
              <div
                className={`flex flex-col ${
                  useDesktopTvFrame
                    ? 'inline-flex rounded-[20px] border-[5px] border-[#362012] p-3.5 pb-2.5'
                    : 'h-full w-full'
                }`}
                style={
                  useDesktopTvFrame
                    ? {
                        background:
                          'repeating-linear-gradient(to bottom, #633c22 0px, #59341d 3px, #4e2d18 6px, #5f3920 9px)',
                        boxShadow:
                          'inset 0 2px 0 rgba(255,228,196,0.22), inset 0 -4px 0 rgba(20,10,4,0.5), 0 18px 40px rgba(0,0,0,0.65)',
                      }
                    : undefined
                }
              >
                {/* Front TV face (screen bay + optional side control panel) */}
                <div
                  className={`flex items-stretch ${
                    useDesktopTvFrame
                      ? 'gap-3.5 rounded-[12px] border-[3px] border-[#2a1a10] bg-[#1e1814] p-2.5'
                      : 'flex-1 min-h-0 h-full w-full'
                  }`}
                >
                  {/* Live Game Screen Bay */}
                  <div
                    className={`relative overflow-hidden bg-[#14110f] ${
                      useDesktopTvFrame
                        ? 'shrink-0 rounded-[14px] border-[3px] border-[#120e0b] ring-1 ring-[#3a3027]'
                        : 'flex-1 h-full w-full'
                    }`}
                    style={screenStyle}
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

                  {/* Classic Right-Side CRT Control Panel (desktop only when TV Frame is ON) */}
                  {useDesktopTvFrame && (
                    <aside
                      aria-hidden="true"
                      className="pointer-events-none flex w-24 shrink-0 flex-col items-center justify-between rounded-[8px] border border-[#3a3027] bg-gradient-to-b from-[#2f2720] to-[#1e1915] py-5 px-2 select-none"
                    >
                      {/* VHF & UHF rotary tuning dials */}
                      <div className="flex flex-col items-center gap-5">
                        <div className="flex flex-col items-center">
                          <div
                            className="relative h-12 w-12 rounded-full border-[3px] border-[#120e0b] bg-[#3f352d]"
                            style={{
                              boxShadow:
                                'inset 0 2px 0 rgba(255,248,234,0.2), 0 3px 6px rgba(0,0,0,0.65)',
                            }}
                          >
                            <div className="absolute top-1.5 left-1/2 h-4 w-[3px] -translate-x-1/2 -rotate-30 rounded-full bg-[#e6a82e]" />
                          </div>
                          <span className="mt-1.5 font-pixel text-[8px] tracking-widest text-[#b7a68e]">
                            VHF
                          </span>
                        </div>

                        <div className="flex flex-col items-center">
                          <div
                            className="relative h-10 w-10 rounded-full border-[3px] border-[#120e0b] bg-[#3a3129]"
                            style={{
                              boxShadow:
                                'inset 0 2px 0 rgba(255,248,234,0.18), 0 3px 6px rgba(0,0,0,0.65)',
                            }}
                          >
                            <div className="absolute top-1.5 left-1/2 h-3 w-[2.5px] -translate-x-1/2 rotate-45 rounded-full bg-[#d6c7b2]" />
                          </div>
                          <span className="mt-1.5 font-pixel text-[8px] tracking-widest text-[#9c8c76]">
                            UHF
                          </span>
                        </div>
                      </div>

                      {/* Channel readout */}
                      <div className="rounded border border-[#120e0b] bg-[#0e0b09] px-2.5 py-1 font-pixel text-[10px] text-[#e6a82e]">
                        CH03
                      </div>

                      {/* Recessed speaker grille vents */}
                      <div className="flex w-full flex-col gap-1.5 px-1.5">
                        {[0, 1, 2, 3, 4, 5, 6].map((slot) => (
                          <div
                            key={slot}
                            className="h-[3px] w-full rounded-full bg-[#0e0b09]"
                            style={{ boxShadow: '0 0.5px 0 rgba(255,248,234,0.08)' }}
                          />
                        ))}
                      </div>

                      {/* Glowing power LED */}
                      <div className="flex flex-col items-center gap-1.5">
                        <span
                          className="h-3 w-3 rounded-full bg-[#e54b27]"
                          style={{ boxShadow: '0 0 10px rgba(229,75,39,0.9)' }}
                        />
                        <span className="font-pixel text-[7.5px] tracking-wider text-[#b7a68e]">
                          POWER
                        </span>
                      </div>
                    </aside>
                  )}
                </div>

                {/* Lower Woodgrain Brand Strip */}
                {useDesktopTvFrame && (
                  <div
                    aria-hidden="true"
                    className="pointer-events-none flex items-center justify-between px-3 pt-2 select-none"
                  >
                    <span className="font-pixel text-[9px] tracking-[0.2em] text-[#e6c79c]/80">
                      RETROVISION 80
                    </span>
                    <div className="h-[3px] w-24 rounded-full bg-gradient-to-r from-[#e54b27] via-[#e6a82e] to-[#c2591a]" />
                  </div>
                )}
              </div>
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
