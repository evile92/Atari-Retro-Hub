import { useCallback, useEffect, useMemo, useRef, useState } from 'react';
import {
  AlertTriangle,
  FolderPlus,
  Gamepad2,
  Loader2,
  Maximize2,
  Menu,
  Minimize2,
  Palette,
  Play,
  RotateCcw,
  Settings,
  Tv,
  X,
} from 'lucide-react';
import type { GameItem } from '../data/games';
import { CrtPreviewScreen } from './CartridgeArt';
import { getRomBlob } from '../utils/romStorage';
import { TRANSLATIONS, type Language } from '../i18n';
import { SettingsView } from './SettingsView';
import {
  HandheldActionCluster,
  HandheldDPad,
  HandheldMetaButtons,
  HandheldShoulderButton,
  HandheldSlateMetaButton,
  type HandheldShellTheme,
} from './MobileHandheldControls';

interface PlayerPreviewModalProps {
  lang: Language;
  onSetLang: (lang: Language) => void;
  theme: 'dark' | 'light';
  onSetTheme: (theme: 'dark' | 'light') => void;
  game: GameItem | null;
  scanlines: boolean;
  onToggleScanlines: () => void;
  tvFrame: boolean;
  onToggleTvFrame: () => void;
  gamepadConnected: boolean;
  onClose: () => void;
  onOpenImport: () => void;
}

export function PlayerPreviewModal({
  lang,
  onSetLang,
  theme,
  onSetTheme,
  game,
  scanlines,
  onToggleScanlines,
  tvFrame,
  onToggleTvFrame,
  gamepadConnected,
  onClose,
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
  const [mobileFsActive, setMobileFsActive] = useState(false);
  const [settingsOpen, setSettingsOpen] = useState(false);
  const wasSettingsOpenRef = useRef(false);
  const langRef = useRef(lang);
  langRef.current = lang;
  const scanlinesRef = useRef(scanlines);
  scanlinesRef.current = scanlines;
  const nativeFsSucceededRef = useRef(false);
  const [shellTheme, setShellTheme] = useState<HandheldShellTheme>(() => {
    try {
      const saved = window.localStorage.getItem('atari_hub_handheld_theme');
      if (saved === 'charcoal' || saved === 'slate') return saved;
      return 'classic';
    } catch {
      return 'classic';
    }
  });
  const [viewport, setViewport] = useState<{ w: number; h: number; isCoarse: boolean }>(() => {
    if (typeof window === 'undefined') {
      return { w: 1024, h: 768, isCoarse: false };
    }
    return {
      w: window.innerWidth,
      h: window.innerHeight,
      isCoarse: window.matchMedia?.('(pointer: coarse)').matches ?? false,
    };
  });
  const [stageNode, setStageNode] = useState<HTMLDivElement | null>(null);
  const [stageSize, setStageSize] = useState<{ width: number; height: number }>({
    width: 0,
    height: 0,
  });

  const isPlayable = Boolean(game?.romUrl || game?.isUserImported);
  const useMobileHandheld =
    viewport.w < 768 || (viewport.isCoarse && Math.min(viewport.w, viewport.h) < 620);
  const isNativeLandscape = useMobileHandheld && viewport.w > viewport.h;
  const isCssRotatedLandscape = useMobileHandheld && mobileFsActive && viewport.h >= viewport.w;
  const isHandheldLandscape = isNativeLandscape || isCssRotatedLandscape;

  const sendEmulatorMessage = useCallback((msg: Record<string, unknown>) => {
    try {
      iframeRef.current?.contentWindow?.postMessage(msg, window.location.origin);
    } catch {
      // Ignore postMessage failures before iframe is ready
    }
  }, []);

  const handleHandheldInput = useCallback(
    (key: number, pressed: boolean) => {
      sendEmulatorMessage({ type: 'ejs-input', key, pressed });
    },
    [sendEmulatorMessage]
  );

  const toggleShellTheme = useCallback(() => {
    setShellTheme((prev) => {
      const next: HandheldShellTheme =
        prev === 'classic' ? 'charcoal' : prev === 'charcoal' ? 'slate' : 'classic';
      try {
        window.localStorage.setItem('atari_hub_handheld_theme', next);
      } catch {
        // Ignore storage quota errors
      }
      return next;
    });
  }, []);

  useEffect(() => {
    const updateViewport = () => {
      setViewport({
        w: window.innerWidth,
        h: window.innerHeight,
        isCoarse: window.matchMedia?.('(pointer: coarse)').matches ?? false,
      });
    };
    updateViewport();
    const mq = window.matchMedia?.('(pointer: coarse)');
    window.addEventListener('resize', updateViewport);
    window.addEventListener('orientationchange', updateViewport);
    mq?.addEventListener?.('change', updateViewport);
    return () => {
      window.removeEventListener('resize', updateViewport);
      window.removeEventListener('orientationchange', updateViewport);
      mq?.removeEventListener?.('change', updateViewport);
    };
  }, []);

  useEffect(() => {
    if (!game) {
      setMobileFsActive(false);
      setSettingsOpen(false);
      wasSettingsOpenRef.current = false;
      nativeFsSucceededRef.current = false;
      sendEmulatorMessage({ type: 'ejs-release-all' });
    }
  }, [game, sendEmulatorMessage]);

  useEffect(() => {
    if (!game) return;
    sendEmulatorMessage({ type: 'ejs-handheld-mode', enabled: useMobileHandheld });
  }, [game, useMobileHandheld, sendEmulatorMessage]);

  useEffect(() => {
    if (!game) return;
    sendEmulatorMessage({ type: 'ejs-scanlines', enabled: scanlines });
  }, [game, scanlines, sendEmulatorMessage]);

  useEffect(() => {
    if (!game) {
      wasSettingsOpenRef.current = false;
      return;
    }
    if (settingsOpen) {
      wasSettingsOpenRef.current = true;
      sendEmulatorMessage({ type: 'ejs-release-all' });
      sendEmulatorMessage({ type: 'ejs-pause', paused: true });
    } else if (wasSettingsOpenRef.current) {
      wasSettingsOpenRef.current = false;
      sendEmulatorMessage({ type: 'ejs-pause', paused: false });
      if (!useMobileHandheld) {
        iframeRef.current?.focus();
        iframeRef.current?.contentWindow?.focus();
      }
    }
  }, [settingsOpen, game, useMobileHandheld, sendEmulatorMessage]);

  useEffect(() => {
    if (!game) return;
    const onMessage = (event: MessageEvent) => {
      if (event.origin !== window.location.origin) return;
      if (event.data && event.data.type === 'ejs-started') {
        sendEmulatorMessage({ type: 'ejs-handheld-mode', enabled: useMobileHandheld });
        sendEmulatorMessage({ type: 'ejs-scanlines', enabled: scanlinesRef.current });
      }
    };
    const onReleaseAll = () => {
      sendEmulatorMessage({ type: 'ejs-release-all' });
    };
    const onVisibility = () => {
      if (document.hidden) onReleaseAll();
    };
    window.addEventListener('message', onMessage);
    window.addEventListener('blur', onReleaseAll);
    document.addEventListener('visibilitychange', onVisibility);
    return () => {
      window.removeEventListener('message', onMessage);
      window.removeEventListener('blur', onReleaseAll);
      document.removeEventListener('visibilitychange', onVisibility);
    };
  }, [game, useMobileHandheld, sendEmulatorMessage]);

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
            setRomError(TRANSLATIONS[langRef.current].playerMissingRom);
            setLoadingRom(false);
            return;
          }
          blobUrlToRevoke = URL.createObjectURL(blob);
          setResolvedUrl(blobUrlToRevoke);
          setLoadingRom(false);
        })
        .catch(() => {
          if (cancelled) return;
          setRomError(TRANSLATIONS[langRef.current].playerReadError);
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
  }, [game]);

  useEffect(() => {
    if (!game) return;
    const onKey = (e: KeyboardEvent) => {
      if (e.key === 'Escape') {
        if (settingsOpen) {
          e.preventDefault();
          setSettingsOpen(false);
          return;
        }
        if (!document.fullscreenElement) {
          if (mobileFsActive) {
            setMobileFsActive(false);
            try {
              (screen.orientation as { unlock?: () => void } | undefined)?.unlock?.();
            } catch {}
            return;
          }
          onClose();
        }
      }
    };
    const onFsChange = () => {
      const active = Boolean(document.fullscreenElement);
      setIsFullscreen(active);
      if (!active && nativeFsSucceededRef.current) {
        nativeFsSucceededRef.current = false;
        setMobileFsActive(false);
        try {
          (screen.orientation as { unlock?: () => void } | undefined)?.unlock?.();
        } catch {}
      }
    };
    window.addEventListener('keydown', onKey);
    document.addEventListener('fullscreenchange', onFsChange);
    return () => {
      window.removeEventListener('keydown', onKey);
      document.removeEventListener('fullscreenchange', onFsChange);
    };
  }, [game, onClose, mobileFsActive, settingsOpen]);

  const emulatorSrc = useMemo(() => {
    if (!resolvedUrl || !game) return null;
    return `/emulator.html?url=${encodeURIComponent(resolvedUrl)}&core=${encodeURIComponent(
      game.system
    )}&name=${encodeURIComponent(game.title)}&scanlines=${scanlinesRef.current ? '1' : '0'}&lang=${langRef.current}`;
  }, [resolvedUrl, game?.system, game?.title]);

  if (!game) return null;

  // Compute exact pixel dimensions for the curved CRT screen bay so the woodgrain
  // cabinet wraps tightly around the console's native aspect ratio with zero overflow.
  const useDesktopTvFrame = !useMobileHandheld && tvFrame && stageSize.width >= 768 && stageSize.height > 0;
  const aspectRatio = game.system === 'gba' ? 3 / 2 : 4 / 3;
  let screenStyle: { width: number; height: number } | undefined;
  if (useDesktopTvFrame) {
    const availH = Math.max(220, stageSize.height - 140);
    const availW = Math.max(300, stageSize.width - 236);
    const screenH = Math.floor(Math.min(availH, availW / aspectRatio));
    const screenW = Math.floor(screenH * aspectRatio);
    screenStyle = { width: screenW, height: screenH };
  }

  const isCharcoalShell = shellTheme === 'charcoal';
  const isSlateShell = shellTheme === 'slate';
  const showLandscapeShell = useMobileHandheld && isHandheldLandscape;
  const showPortraitShell = useMobileHandheld && !isHandheldLandscape;
  const fsActive = isFullscreen || mobileFsActive;
  const shellThemeLabel = isSlateShell
    ? t.playerShellSlate
    : isCharcoalShell
      ? t.playerShellCharcoal
      : t.playerShellClassic;
  const platformBadgeLabel =
    game.system === 'nes' ? 'NES' : game.system === 'gba' ? 'GBA' : 'ATARI 2600';

  const toggleFullscreen = () => {
    const orientationApi = screen.orientation as
      | { lock?: (orientation: string) => Promise<void>; unlock?: () => void }
      | undefined;

    if (!fsActive) {
      if (useMobileHandheld) {
        setMobileFsActive(true);
      }
      const target = containerRef.current || document.documentElement;
      if (typeof target.requestFullscreen === 'function') {
        target
          .requestFullscreen()
          .then(() => {
            nativeFsSucceededRef.current = true;
            if (useMobileHandheld) {
              orientationApi?.lock?.('landscape')?.catch(() => {});
            }
          })
          .catch(() => {
            nativeFsSucceededRef.current = false;
            if (useMobileHandheld) {
              orientationApi?.lock?.('landscape')?.catch(() => {});
            }
          });
      } else if (useMobileHandheld) {
        orientationApi?.lock?.('landscape')?.catch(() => {});
      }
    } else {
      setMobileFsActive(false);
      nativeFsSucceededRef.current = false;
      if (document.fullscreenElement) {
        document.exitFullscreen?.().catch(() => {});
      }
      try {
        orientationApi?.unlock?.();
      } catch {}
    }
  };

  const handheldShellStyle: React.CSSProperties | undefined = useMobileHandheld
    ? isSlateShell
      ? {
          background: 'linear-gradient(180deg, #3b526e 0%, #314660 60%, #283b52 100%)',
        }
      : isCharcoalShell
        ? {
            background: 'linear-gradient(160deg, #25201c 0%, #1a1613 60%, #14110e 100%)',
            boxShadow: 'inset 0 2px 1px rgba(255,248,234,0.08), inset 0 -4px 8px rgba(0,0,0,0.45)',
          }
        : {
            background: 'linear-gradient(160deg, #d8d3c8 0%, #c4beb0 60%, #b3ac9d 100%)',
            boxShadow: 'inset 0 2px 1px rgba(255,255,255,0.65), inset 0 -4px 6px rgba(0,0,0,0.25)',
          }
    : undefined;

  const handheldBezelStyle: React.CSSProperties | undefined = useMobileHandheld
    ? isSlateShell
      ? showLandscapeShell
        ? {
            background: 'rgba(13, 22, 34, 0.55)',
            boxShadow: 'inset 0 2px 6px rgba(0,0,0,0.45)',
          }
        : undefined
      : isCharcoalShell
        ? {
            background: 'linear-gradient(180deg, #1b1714 0%, #110e0c 100%)',
            boxShadow: 'inset 0 2px 6px rgba(0,0,0,0.8)',
          }
        : {
            background: 'linear-gradient(180deg, #3c3a40 0%, #2a282e 100%)',
            boxShadow: 'inset 0 2px 5px rgba(0,0,0,0.65)',
          }
    : undefined;

  return (
    <div
      ref={containerRef}
      onContextMenu={(e) => e.preventDefault()}
      style={{
        userSelect: 'none',
        WebkitUserSelect: 'none',
        WebkitTouchCallout: 'none',
        touchAction: 'none',
      }}
      className="fixed inset-0 z-50 flex flex-col bg-[#0e0c0a] text-[#f5ebd6] overflow-hidden select-none touch-none"
      role="dialog"
      aria-modal="true"
      aria-label={`${t.playerTitlePrefix} ${game.title}`}
    >
      {/* Top toolbar (hidden on mobile handheld — Option A integrates a slim single-row header inside the Game Boy shell) */}
      <div className={`shrink-0 bg-[#181411] ${useMobileHandheld ? 'hidden' : ''}`}>
        <div className="flex flex-wrap items-center justify-between gap-2 px-3 sm:px-4 py-2">
          <div className="flex items-center gap-2 min-w-0">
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

            {isPlayable && emulatorSrc && useMobileHandheld && (
              <button
                type="button"
                onClick={toggleShellTheme}
                aria-label={t.playerShellToggleTitle}
                title={`${t.playerShellToggleTitle}: ${shellThemeLabel}`}
                className={`flex h-8 items-center gap-1.5 rounded-lg border px-2 text-[11px] font-semibold transition-colors ${
                  isSlateShell
                    ? 'border-white/25 bg-[#314660] text-[#dce7f3]'
                    : isCharcoalShell
                      ? 'border-[#e6a82e]/60 bg-[#e6a82e]/15 text-[#f5c762]'
                      : 'border-[#8c8679] bg-[#d8d3c8] text-[#2a282e]'
                }`}
              >
                <Palette className="h-3.5 w-3.5 shrink-0" strokeWidth={1.75} />
                <span className="hidden xs:inline">{shellThemeLabel}</span>
              </button>
            )}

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
              onClick={() => setSettingsOpen(true)}
              className="flex items-center gap-1.5 rounded-lg border border-[#3a3027] bg-[#241e19] px-2.5 py-1.5 text-xs text-[#f5ebd6] hover:bg-[#302822] transition-colors"
            >
              <Settings className="h-3.5 w-3.5" strokeWidth={1.75} />
              <span className="hidden sm:inline">{t.playerControls}</span>
            </button>

            <button
              type="button"
              onClick={toggleFullscreen}
              aria-label={fsActive ? t.playerExitFs : t.playerEnterFs}
              title={fsActive ? t.playerExitFs : t.playerEnterFs}
              className="flex h-8 w-8 items-center justify-center rounded-lg border border-[#3a3027] bg-[#241e19] text-[#f5ebd6] hover:bg-[#302822] transition-colors"
            >
              {fsActive ? (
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
                useDesktopTvFrame
                  ? 'p-5 lg:p-6 bg-[#0e0c0a]'
                  : showPortraitShell
                    ? isSlateShell
                      ? 'p-0 bg-[#1d2d42]'
                      : 'p-1.5 bg-[#0e0c0a]'
                    : 'p-0 bg-[#14110f]'
              }`}
              onClick={() => {
                if (useMobileHandheld) return;
                iframeRef.current?.focus();
                iframeRef.current?.contentWindow?.focus();
              }}
            >
              {/* Single stable wrapper across Desktop TV Frame, Mobile Portrait Game Boy, Night Blue Modern, and Mobile Landscape Handheld so toggling never unmounts/restarts the iframe */}
              <div
                className={
                  useDesktopTvFrame
                    ? 'inline-flex flex-col rounded-[20px] border-[5px] border-[#362012] p-3.5 pb-2.5'
                    : showLandscapeShell
                      ? `grid grid-cols-[minmax(148px,1fr)_minmax(0,2fr)_minmax(148px,1fr)] grid-rows-[auto_minmax(0,1fr)_auto] items-center gap-x-2 gap-y-1.5 px-3 py-2 ${
                          isCssRotatedLandscape ? 'z-[60] rounded-none' : 'h-full w-full rounded-none'
                        } ${isCharcoalShell || isSlateShell ? 'border-0' : 'border-2 border-[#8c8679]'}`
                      : showPortraitShell
                        ? isSlateShell
                          ? 'grid grid-cols-2 grid-rows-[minmax(108px,1fr)_auto_auto_minmax(156px,1.15fr)_auto] w-full h-full max-w-[460px] mx-auto rounded-none border-0 p-0 overflow-hidden'
                          : `grid grid-cols-2 grid-rows-[auto_auto_1fr_auto] w-full h-full max-w-[440px] rounded-t-[20px] rounded-bl-[20px] rounded-br-[44px] border-2 px-3 pt-2.5 pb-4 ${
                              isCharcoalShell ? 'border-[#3a3027]' : 'border-[#8c8679]'
                            }`
                        : 'flex flex-col h-full w-full'
                }
                style={
                  useDesktopTvFrame
                    ? {
                        background:
                          'repeating-linear-gradient(to bottom, #633c22 0px, #59341d 3px, #4e2d18 6px, #5f3920 9px)',
                        boxShadow:
                          'inset 0 2px 0 rgba(255,228,196,0.22), inset 0 -4px 0 rgba(20,10,4,0.5), 0 18px 40px rgba(0,0,0,0.65)',
                      }
                    : isCssRotatedLandscape
                      ? {
                          ...handheldShellStyle,
                          position: 'fixed',
                          top: '50%',
                          left: '50%',
                          width: '100dvh',
                          height: '100dvw',
                          transform: 'translate(-50%, -50%) rotate(90deg)',
                          transformOrigin: 'center center',
                        }
                      : handheldShellStyle
                }
              >
                {/* Landscape inline mini utility bar */}
                {showLandscapeShell && (
                  <div className="col-span-3 row-start-1 flex items-center justify-between gap-2 px-1">
                    <div className="flex items-center gap-2 min-w-0">
                      <span
                        className="h-2 w-2 shrink-0 rounded-full bg-[#e54b27]"
                        style={{ boxShadow: '0 0 6px #e54b27' }}
                      />
                      {isSlateShell ? (
                        <div className="flex items-center gap-2 min-w-0">
                          <span className="text-[11px] font-bold tracking-[0.18em] text-[#dce7f3] truncate">
                            ATARI RETRO HUB
                          </span>
                          <span className="rounded-full border border-white/20 bg-white/10 px-2 py-[1px] text-[10px] font-semibold tracking-[0.12em] text-[#dce7f3] shrink-0">
                            {platformBadgeLabel}
                          </span>
                        </div>
                      ) : (
                        <span
                          className={`font-pixel text-[10px] tracking-[0.14em] truncate ${
                            isCharcoalShell ? 'text-[#e6a82e]' : 'text-[#47433c]'
                          }`}
                        >
                          {game.title}
                        </span>
                      )}
                    </div>
                    <div className="flex items-center gap-1.5 shrink-0">
                      <button
                        type="button"
                        onClick={toggleShellTheme}
                        aria-label={t.playerShellToggleTitle}
                        title={`${t.playerShellToggleTitle}: ${shellThemeLabel}`}
                        className={`flex h-7 items-center gap-1 rounded-md border px-2 text-[10px] font-bold transition-colors ${
                          isSlateShell
                            ? 'border-white/20 bg-white/10 text-[#dce7f3]'
                            : isCharcoalShell
                              ? 'border-[#e6a82e]/60 bg-[#e6a82e]/15 text-[#f5c762]'
                              : 'border-[#8c8679] bg-[#2a282e] text-[#f5ebd6]'
                        }`}
                      >
                        <Palette className="h-3 w-3" strokeWidth={1.75} />
                      </button>
                      <button
                        type="button"
                        onClick={() => setReloadKey((k) => k + 1)}
                        aria-label={t.playerRestart}
                        title={t.playerRestart}
                        className={`flex h-7 w-7 items-center justify-center rounded-md border transition-colors ${
                          isSlateShell
                            ? 'border-white/15 bg-white/10 text-[#dce7f3]'
                            : isCharcoalShell
                              ? 'border-[#3a3027] bg-[#241e19] text-[#f5ebd6]'
                              : 'border-[#777166] bg-[#2a282e] text-[#f5ebd6]'
                        }`}
                      >
                        <RotateCcw className="h-3 w-3" strokeWidth={1.75} />
                      </button>
                      <button
                        type="button"
                        onClick={() => setSettingsOpen(true)}
                        aria-label={t.playerControls}
                        title={t.playerControls}
                        className={`flex h-7 w-7 items-center justify-center rounded-md border transition-colors ${
                          isSlateShell
                            ? 'border-white/15 bg-white/10 text-[#dce7f3]'
                            : isCharcoalShell
                              ? 'border-[#3a3027] bg-[#241e19] text-[#f5ebd6]'
                              : 'border-[#777166] bg-[#2a282e] text-[#f5ebd6]'
                        }`}
                      >
                        <Settings className="h-3 w-3" strokeWidth={1.75} />
                      </button>
                      <button
                        type="button"
                        onClick={() => {
                          if (fsActive) {
                            toggleFullscreen();
                          } else {
                            onClose();
                          }
                        }}
                        aria-label={fsActive ? t.playerExitFs : t.playerCloseAria}
                        className={`flex h-7 items-center gap-1 rounded-md px-2 text-[10px] font-bold ${
                          isSlateShell
                            ? 'border border-white/15 bg-white/10 text-[#dce7f3]'
                            : 'bg-[#e54b27] text-[#fff8ea]'
                        }`}
                      >
                        {fsActive ? (
                          <Minimize2 className="h-3 w-3" strokeWidth={2} />
                        ) : (
                          <X className="h-3 w-3" strokeWidth={2} />
                        )}
                      </button>
                    </div>
                  </div>
                )}

                {/* Night Blue (slate) Portrait Top Banner: platform name only + subtle corner controls */}
                {showPortraitShell && isSlateShell && (
                  <div
                    className="col-span-2 row-start-1 relative flex flex-col items-center justify-center overflow-hidden px-4 select-none"
                    style={{
                      background:
                        'radial-gradient(ellipse 85% 90% at 50% 10%, rgba(96, 138, 184, 0.38) 0%, rgba(28, 43, 64, 0) 68%), linear-gradient(160deg, #1d2d42 0%, #273c56 52%, #314864 100%)',
                    }}
                  >
                    {/* Subtle radial-masked 16px grid overlay */}
                    <div
                      aria-hidden="true"
                      className="pointer-events-none absolute inset-0"
                      style={{
                        backgroundImage:
                          'linear-gradient(to right, rgba(255,255,255,0.06) 1px, transparent 1px), linear-gradient(to bottom, rgba(255,255,255,0.06) 1px, transparent 1px)',
                        backgroundSize: '16px 16px',
                        maskImage: 'radial-gradient(ellipse 95% 95% at 50% 50%, #000 35%, transparent 100%)',
                        WebkitMaskImage: 'radial-gradient(ellipse 95% 95% at 50% 50%, #000 35%, transparent 100%)',
                      }}
                    />
                    {/* Bottom highlight seam */}
                    <div
                      aria-hidden="true"
                      className="pointer-events-none absolute bottom-0 inset-x-0 h-[2px]"
                      style={{
                        background:
                          'linear-gradient(90deg, transparent 0%, rgba(197,211,226,0.45) 50%, transparent 100%)',
                      }}
                    />

                    {/* Subtle top-left close button */}
                    <button
                      type="button"
                      onClick={onClose}
                      aria-label={t.playerCloseAria}
                      className="absolute top-2.5 left-3 z-20 flex h-7 w-7 items-center justify-center rounded-md border border-white/15 bg-white/10 text-[#dce7f3] hover:bg-white/15 transition-colors"
                    >
                      <X className="h-3.5 w-3.5" strokeWidth={2} />
                    </button>

                    {/* Subtle top-right action buttons */}
                    <div className="absolute top-2.5 right-3 z-20 flex items-center gap-1.5">
                      <button
                        type="button"
                        onClick={toggleShellTheme}
                        aria-label={t.playerShellToggleTitle}
                        title={`${t.playerShellToggleTitle}: ${shellThemeLabel}`}
                        className="flex h-7 w-7 items-center justify-center rounded-md border border-white/15 bg-white/10 text-[#dce7f3] hover:bg-white/15 transition-colors"
                      >
                        <Palette className="h-3.5 w-3.5" strokeWidth={1.75} />
                      </button>
                      <button
                        type="button"
                        onClick={() => setReloadKey((k) => k + 1)}
                        aria-label={t.playerRestart}
                        title={t.playerRestart}
                        className="flex h-7 w-7 items-center justify-center rounded-md border border-white/15 bg-white/10 text-[#dce7f3] hover:bg-white/15 transition-colors"
                      >
                        <RotateCcw className="h-3.5 w-3.5" strokeWidth={1.75} />
                      </button>
                      <button
                        type="button"
                        onClick={toggleFullscreen}
                        aria-label={fsActive ? t.playerExitFs : t.playerEnterFs}
                        title={fsActive ? t.playerExitFs : t.playerEnterFs}
                        className="flex h-7 w-7 items-center justify-center rounded-md border border-white/15 bg-white/10 text-[#dce7f3] hover:bg-white/15 transition-colors"
                      >
                        {fsActive ? (
                          <Minimize2 className="h-3.5 w-3.5" strokeWidth={2} />
                        ) : (
                          <Maximize2 className="h-3.5 w-3.5" strokeWidth={2} />
                        )}
                      </button>
                    </div>

                    {/* Centered geometric emblem + platform wordmark + platform badge */}
                    <div className="relative z-10 flex flex-col items-center gap-2 pt-3 text-center">
                      <svg width="28" height="16" viewBox="0 0 26 16" fill="none" aria-hidden="true" className="opacity-95">
                        <rect x="2" y="1" width="22" height="3" rx="1.5" fill="#e54b27" />
                        <rect x="5" y="6.5" width="16" height="3" rx="1.5" fill="#e6a82e" />
                        <rect x="8" y="12" width="10" height="3" rx="1.5" fill="#c5d3e2" />
                      </svg>
                      <span
                        className="text-sm font-bold tracking-[0.22em] text-[#f1f5f9] leading-none whitespace-nowrap"
                        style={{ textShadow: '0 1px 10px rgba(0,0,0,0.42)' }}
                      >
                        ATARI RETRO HUB
                      </span>
                      <span className="rounded-full border border-white/20 bg-white/10 px-2.5 py-[2px] text-[10px] font-semibold tracking-[0.14em] text-[#dce7f3] leading-snug">
                        {platformBadgeLabel}
                      </span>
                    </div>
                  </div>
                )}

                {/* Integrated single-row header for Portrait Game Boy (Option A) */}
                {showPortraitShell && !isSlateShell && (
                  <div className="col-span-2 row-start-1 flex items-center justify-between gap-2 pb-2 px-0.5 select-none">
                    <div className="flex items-center gap-1.5 min-w-0">
                      <button
                        type="button"
                        onClick={onClose}
                        aria-label={t.playerCloseAria}
                        className={`flex h-7 w-7 shrink-0 items-center justify-center rounded-md border transition-colors ${
                          isCharcoalShell
                            ? 'border-[#3a3027] bg-[#241e19] text-[#f5ebd6]'
                            : 'border-[#777166] bg-[#2a282e] text-[#f5ebd6]'
                        }`}
                      >
                        <X className="h-3.5 w-3.5" strokeWidth={2} />
                      </button>
                      <span
                        className={`font-pixel text-[11px] font-bold tracking-wide truncate ${
                          isCharcoalShell ? 'text-[#f5ebd6]' : 'text-[#2a282e]'
                        }`}
                      >
                        <bdi dir="ltr">{game.title}</bdi>
                      </span>
                    </div>

                    <div className="flex items-center gap-1 flex-nowrap shrink-0">
                      <button
                        type="button"
                        onClick={toggleShellTheme}
                        aria-label={t.playerShellToggleTitle}
                        title={t.playerShellToggleTitle}
                        className={`flex h-7 w-7 items-center justify-center rounded-md border transition-colors ${
                          isCharcoalShell
                            ? 'border-[#e6a82e]/60 bg-[#e6a82e]/15 text-[#f5c762]'
                            : 'border-[#777166] bg-[#2a282e] text-[#f5ebd6]'
                        }`}
                      >
                        <Palette className="h-3.5 w-3.5" strokeWidth={1.75} />
                      </button>
                      <button
                        type="button"
                        onClick={() => setReloadKey((k) => k + 1)}
                        aria-label={t.playerRestart}
                        title={t.playerRestart}
                        className={`flex h-7 w-7 items-center justify-center rounded-md border transition-colors ${
                          isCharcoalShell
                            ? 'border-[#3a3027] bg-[#241e19] text-[#f5ebd6]'
                            : 'border-[#777166] bg-[#2a282e] text-[#f5ebd6]'
                        }`}
                      >
                        <RotateCcw className="h-3.5 w-3.5" strokeWidth={1.75} />
                      </button>
                      <button
                        type="button"
                        onClick={() => setSettingsOpen(true)}
                        aria-label={t.playerControls}
                        title={t.playerControls}
                        className={`flex h-7 w-7 items-center justify-center rounded-md border transition-colors ${
                          isCharcoalShell
                            ? 'border-[#3a3027] bg-[#241e19] text-[#f5ebd6]'
                            : 'border-[#777166] bg-[#2a282e] text-[#f5ebd6]'
                        }`}
                      >
                        <Settings className="h-3.5 w-3.5" strokeWidth={1.75} />
                      </button>
                      <button
                        type="button"
                        onClick={toggleFullscreen}
                        aria-label={fsActive ? t.playerExitFs : t.playerEnterFs}
                        title={fsActive ? t.playerExitFs : t.playerEnterFs}
                        className="flex h-7 w-7 items-center justify-center rounded-md bg-[#e54b27] text-[#fff8ea]"
                      >
                        {fsActive ? (
                          <Minimize2 className="h-3.5 w-3.5" strokeWidth={2} />
                        ) : (
                          <Maximize2 className="h-3.5 w-3.5" strokeWidth={2} />
                        )}
                      </button>
                    </div>
                  </div>
                )}

                {/* Screen Bezel / Front TV face — always stays mounted with the single iframe inside */}
                <div
                  className={
                    useDesktopTvFrame
                      ? 'flex items-stretch gap-3.5 rounded-[12px] border-[3px] border-[#2a1a10] bg-[#1e1814] p-2.5'
                      : showLandscapeShell
                        ? 'col-start-2 row-start-2 flex h-full w-full min-h-0 flex-col items-center justify-center rounded-[12px] p-2'
                        : showPortraitShell
                          ? isSlateShell
                            ? 'col-span-2 row-start-2 flex flex-col p-0 rounded-none'
                            : 'col-span-2 row-start-2 flex flex-col rounded-t-[12px] rounded-bl-[12px] rounded-br-[28px] p-2.5 pt-2'
                          : 'flex flex-1 min-h-0 h-full w-full items-stretch'
                  }
                  style={handheldBezelStyle}
                >
                  {/* Handheld top bezel status strip */}
                  {useMobileHandheld && !showLandscapeShell && !isSlateShell && (
                    <div className="mb-1.5 flex items-center justify-between px-1 select-none">
                      <div className="flex items-center gap-1.5">
                        <span
                          className="h-2 w-2 rounded-full bg-[#e54b27]"
                          style={{ boxShadow: '0 0 6px rgba(229,75,39,0.9)' }}
                        />
                        <span
                          className={`text-[8px] font-bold tracking-[0.16em] ${
                            isCharcoalShell ? 'text-[#c5b69e]' : 'text-[#a5a0ac]'
                          }`}
                        >
                          BATTERY
                        </span>
                      </div>
                      <div className="retro-stripe !h-[3px] w-20 rounded-full" aria-hidden="true" />
                    </div>
                  )}

                  {/* Live Game Screen Bay */}
                  <div
                    className={
                      useDesktopTvFrame
                        ? 'relative shrink-0 overflow-hidden rounded-[14px] border-[3px] border-[#120e0b] bg-[#14110f] ring-1 ring-[#3a3027]'
                        : showLandscapeShell
                          ? 'relative h-full max-h-full max-w-full overflow-hidden rounded-[6px] border-2 border-[#120e0b] bg-[#14110f]'
                          : showPortraitShell
                            ? isSlateShell
                              ? 'relative w-full overflow-hidden rounded-none border-y border-black/40 bg-[#0b121c]'
                              : 'relative w-full overflow-hidden rounded-[6px] border-2 border-[#120e0b] bg-[#14110f]'
                            : 'relative flex-1 h-full w-full overflow-hidden bg-[#14110f]'
                    }
                    style={
                      useDesktopTvFrame
                        ? screenStyle
                        : showPortraitShell || showLandscapeShell
                          ? { aspectRatio: game.system === 'gba' ? '3 / 2' : '4 / 3' }
                          : undefined
                    }
                  >
                    <iframe
                      key={reloadKey}
                      ref={iframeRef}
                      src={emulatorSrc}
                      title={game.title}
                      allow="autoplay; fullscreen; gamepad"
                      allowFullScreen
                      onLoad={() => {
                        sendEmulatorMessage({ type: 'ejs-handheld-mode', enabled: useMobileHandheld });
                        sendEmulatorMessage({ type: 'ejs-scanlines', enabled: scanlinesRef.current });
                        if (!useMobileHandheld) {
                          iframeRef.current?.focus();
                          iframeRef.current?.contentWindow?.focus();
                        }
                      }}
                      className="h-full w-full border-0 block bg-[#14110f]"
                    />
                  </div>

                  {/* Handheld bezel brand caption (portrait classic/charcoal only) */}
                  {showPortraitShell && !isSlateShell && (
                    <div
                      aria-hidden="true"
                      className={`mt-1.5 text-center font-pixel text-[10px] tracking-[0.22em] select-none ${
                        isCharcoalShell ? 'text-[#e6a82e]/90' : 'text-[#a5a0ac]'
                      }`}
                    >
                      RETRO BOY
                    </div>
                  )}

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

                {/* Mobile Handheld Controls: LEFT = D-Pad, RIGHT = A/B, CENTER = Select/Start */}
                {useMobileHandheld && showPortraitShell && isSlateShell && (
                  <>
                    {/* Row 3: Select / optional GBA L + optional GBA R / Start */}
                    <div className="col-span-2 row-start-3 flex items-center justify-between px-4 pt-3 pb-1">
                      <div className="flex items-center gap-2.5">
                        <HandheldSlateMetaButton kind="select" onButtonChange={handleHandheldInput} />
                        {game.system === 'gba' && (
                          <HandheldShoulderButton
                            side="L"
                            theme="slate"
                            onButtonChange={handleHandheldInput}
                          />
                        )}
                      </div>
                      <div className="flex items-center gap-2.5">
                        {game.system === 'gba' && (
                          <HandheldShoulderButton
                            side="R"
                            theme="slate"
                            onButtonChange={handleHandheldInput}
                          />
                        )}
                        <HandheldSlateMetaButton kind="start" onButtonChange={handleHandheldInput} />
                      </div>
                    </div>

                    {/* Row 4: Main circular D-Pad & Action pads */}
                    <div className="col-start-1 row-start-4 flex items-center justify-center ps-2">
                      <HandheldDPad
                        theme="slate"
                        onButtonChange={handleHandheldInput}
                      />
                    </div>

                    <div className="col-start-2 row-start-4 flex items-center justify-center pe-2">
                      <HandheldActionCluster
                        system={game.system}
                        theme="slate"
                        onButtonChange={handleHandheldInput}
                      />
                    </div>

                    {/* Row 5: Bottom-right circular Menu button */}
                    <div className="col-span-2 row-start-5 flex justify-end px-4 pb-3.5 pt-0.5">
                      <button
                        type="button"
                        onClick={() => setSettingsOpen(true)}
                        aria-label={t.playerControls}
                        title={t.playerControls}
                        className="flex h-9 w-9 items-center justify-center rounded-full cursor-pointer transition-transform active:scale-95"
                        style={{
                          backgroundColor: '#b8c7d8',
                          color: '#1c2a3b',
                          border: '1px solid rgba(255,255,255,0.35)',
                          boxShadow: '0 2px 5px rgba(9,17,29,0.3), inset 0 1px 0 rgba(255,255,255,0.5)',
                        }}
                      >
                        <Menu className="h-4 w-4" strokeWidth={2} />
                      </button>
                    </div>
                  </>
                )}

                {useMobileHandheld && !(showPortraitShell && isSlateShell) && (
                  <>
                    <div
                      className={
                        showLandscapeShell
                          ? 'col-start-1 row-start-2 row-span-2 flex flex-col items-center justify-center gap-3'
                          : 'col-start-1 row-start-3 flex flex-col items-start justify-center gap-3 ps-2'
                      }
                    >
                      {game.system === 'gba' && (
                        <HandheldShoulderButton
                          side="L"
                          theme={shellTheme}
                          landscape={showLandscapeShell}
                          onButtonChange={handleHandheldInput}
                        />
                      )}
                      <HandheldDPad
                        theme={shellTheme}
                        landscape={showLandscapeShell}
                        cssRotated={isCssRotatedLandscape}
                        onButtonChange={handleHandheldInput}
                      />
                    </div>

                    <div
                      className={
                        showLandscapeShell
                          ? 'col-start-3 row-start-2 row-span-2 flex flex-col items-center justify-center gap-3'
                          : 'col-start-2 row-start-3 flex flex-col items-end justify-center gap-3 pe-2'
                      }
                    >
                      {game.system === 'gba' && (
                        <HandheldShoulderButton
                          side="R"
                          theme={shellTheme}
                          landscape={showLandscapeShell}
                          onButtonChange={handleHandheldInput}
                        />
                      )}
                      <HandheldActionCluster
                        system={game.system}
                        theme={shellTheme}
                        landscape={showLandscapeShell}
                        onButtonChange={handleHandheldInput}
                      />
                    </div>

                    <div
                      className={
                        showLandscapeShell
                          ? 'col-start-2 row-start-3 flex items-center justify-center pt-1 pb-0.5'
                          : 'col-span-2 row-start-4 flex items-end justify-between px-2 pt-2'
                      }
                    >
                      {showPortraitShell && <div className="w-10" aria-hidden="true" />}
                      <HandheldMetaButtons
                        theme={shellTheme}
                        tilted={showPortraitShell}
                        landscape={showLandscapeShell}
                        onButtonChange={handleHandheldInput}
                      />
                      {showPortraitShell && (
                        <div className="flex gap-1.5 -rotate-[25deg] pb-1" aria-hidden="true">
                          {[0, 1, 2, 3].map((slot) => (
                            <span
                              key={slot}
                              className={`w-1.5 h-6 rounded-full ${
                                isCharcoalShell ? 'bg-[#0e0b09]' : 'bg-[#7c776b]'
                              }`}
                              style={{ boxShadow: 'inset 0 1px 2px rgba(0,0,0,0.45)' }}
                            />
                          ))}
                        </div>
                      )}
                    </div>
                  </>
                )}

                {/* Lower Woodgrain Brand Strip (Desktop TV Frame only) */}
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

          {/* Slim controls hint bar — hidden completely on mobile handheld */}
          {!useMobileHandheld && (
            <div className="hidden md:flex shrink-0 flex-wrap items-center justify-between gap-2 border-t border-[#2c241d] bg-[#181411] px-4 py-1.5 text-[11px] text-[#a6967f]">
              <span>{t.playerHintMain}</span>
              <span>{t.playerHintSub}</span>
            </div>
          )}
        </div>
      ) : (
        <div className="flex flex-1 items-center justify-center p-4 sm:p-8 overflow-auto">
          <div className="w-full max-w-2xl">
            <div className="relative overflow-hidden rounded-xl border-2 border-[#3a3027] bg-[#14100d] p-2 sm:p-3 retro-card-shadow">
              <div className="hidden sm:block">
                <CrtPreviewScreen game={game} scanlines={scanlines} className="border-[#3a3027]" />
              </div>
              <div className="flex items-center justify-center rounded-lg bg-[#0e0b09]/80 p-5 text-center sm:absolute sm:inset-3">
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

      {/* In-game Floating Settings & Controls Modal */}
      {settingsOpen && (
        <div
          dir={lang === 'ar' ? 'rtl' : 'ltr'}
          onClick={() => setSettingsOpen(false)}
          className={
            isCssRotatedLandscape
              ? 'z-[80] flex items-center justify-center bg-black/70 p-2.5'
              : showPortraitShell
                ? 'fixed inset-0 z-[80] flex items-end justify-center bg-black/70'
                : showLandscapeShell
                  ? 'fixed inset-0 z-[80] flex items-center justify-center bg-black/70 p-2.5'
                  : 'fixed inset-0 z-[80] flex items-center justify-center bg-black/70 p-4'
          }
          style={
            isCssRotatedLandscape
              ? {
                  position: 'fixed',
                  top: '50%',
                  left: '50%',
                  width: '100dvh',
                  height: '100dvw',
                  transform: 'translate(-50%, -50%) rotate(90deg)',
                  transformOrigin: 'center center',
                }
              : undefined
          }
        >
          <div
            role="dialog"
            aria-modal="true"
            aria-label={t.settingsTitle}
            onClick={(e) => e.stopPropagation()}
            className={`flex flex-col overflow-hidden bg-[var(--bg-canvas)] text-[var(--text-primary)] border-[var(--border-subtle)] shadow-2xl ${
              showPortraitShell
                ? 'w-full max-w-lg max-h-[86dvh] rounded-t-[24px] border-t'
                : showLandscapeShell
                  ? 'w-full max-w-lg max-h-[92%] rounded-2xl border'
                  : 'w-full max-w-xl max-h-[85vh] rounded-2xl border'
            }`}
          >
            {showPortraitShell && (
              <div
                className="mx-auto mt-2.5 h-1 w-10 shrink-0 rounded-full bg-[var(--border-strong)]/60"
                aria-hidden="true"
              />
            )}

            {/* Sticky Header */}
            <div className="shrink-0 flex items-center justify-between gap-2 border-b border-[var(--border-subtle)] bg-[var(--bg-surface)] px-4 py-3">
              <div className="flex items-center gap-2 min-w-0">
                <Settings className="h-4 w-4 shrink-0 text-[var(--accent)]" strokeWidth={1.75} />
                <h2 className="text-sm sm:text-base font-bold text-[var(--text-primary)] truncate">
                  {t.settingsTitle}
                </h2>
                {isPlayable && (
                  <span className="inline-flex shrink-0 items-center rounded-full border border-[var(--accent-gold)]/40 bg-[var(--accent-gold-soft)] px-2 py-0.5 text-[10px] font-semibold text-[var(--accent-gold)]">
                    {t.playerPausedBadge}
                  </span>
                )}
              </div>
              <button
                type="button"
                onClick={() => setSettingsOpen(false)}
                aria-label={t.closeAria}
                className="flex h-8 w-8 shrink-0 items-center justify-center rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-elevated)] text-[var(--text-secondary)] hover:text-[var(--text-primary)] transition-colors"
              >
                <X className="h-4 w-4" strokeWidth={1.75} />
              </button>
            </div>

            {/* Scrollable Body */}
            <div
              className="flex-1 min-h-0 overflow-y-auto overscroll-contain"
              style={{ touchAction: 'pan-y' }}
            >
              <SettingsView
                compact
                lang={lang}
                onSetLang={onSetLang}
                theme={theme}
                onSetTheme={onSetTheme}
                scanlines={scanlines}
                onToggleScanlines={onToggleScanlines}
                tvFrame={tvFrame}
                onToggleTvFrame={onToggleTvFrame}
              />
            </div>

            {/* Sticky Footer */}
            <div className="shrink-0 flex items-center justify-end border-t border-[var(--border-subtle)] bg-[var(--bg-surface)] px-4 py-2.5 safe-pb">
              <button
                type="button"
                onClick={() => setSettingsOpen(false)}
                className="arcade-btn inline-flex w-full sm:w-auto items-center justify-center gap-2 rounded-lg bg-[var(--accent)] px-4 py-2 text-xs sm:text-sm font-bold text-[#fff8ea]"
              >
                <Play className="h-4 w-4 fill-current" strokeWidth={2} />
                <span>{t.playerResumeBtn}</span>
              </button>
            </div>
          </div>
        </div>
      )}
    </div>
  );
}
