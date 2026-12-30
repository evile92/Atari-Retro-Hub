import { Frame, Gamepad2, Info, Languages, Monitor, Moon, Sun, Tv } from 'lucide-react';
import { useGamepadStatus } from '../hooks/useGamepadStatus';
import { TRANSLATIONS, type Language } from '../i18n';

interface SettingsViewProps {
  lang: Language;
  onSetLang: (lang: Language) => void;
  theme: 'dark' | 'light';
  onSetTheme: (theme: 'dark' | 'light') => void;
  scanlines: boolean;
  onToggleScanlines: () => void;
  tvFrame: boolean;
  onToggleTvFrame: () => void;
  compact?: boolean;
}

const BUTTON_LABELS: Record<number, string> = {
  0: 'A / Cross',
  1: 'B / Circle',
  2: 'X / Square',
  3: 'Y / Triangle',
  8: 'Select',
  9: 'Start',
  12: 'D-Up',
  13: 'D-Down',
  14: 'D-Left',
  15: 'D-Right',
};

export function SettingsView({
  lang,
  onSetLang,
  theme,
  onSetTheme,
  scanlines,
  onToggleScanlines,
  tvFrame,
  onToggleTvFrame,
  compact = false,
}: SettingsViewProps) {
  const t = TRANSLATIONS[lang];
  const gamepad = useGamepadStatus(true);

  const getKnobTransform = (enabled: boolean) =>
    enabled
      ? lang === 'ar'
        ? '-translate-x-5'
        : 'translate-x-5'
      : lang === 'ar'
        ? '-translate-x-1'
        : 'translate-x-1';

  return (
    <div
      className={
        compact
          ? 'w-full space-y-3.5 p-3.5 sm:p-4'
          : 'mx-auto w-full max-w-3xl space-y-5 p-4 sm:p-6'
      }
    >
      {!compact && (
        <div>
          <h1 className="text-xl font-bold text-[var(--text-primary)]">{t.settingsTitle}</h1>
          <p className="mt-1 text-sm text-[var(--text-secondary)]">{t.settingsSubtitle}</p>
        </div>
      )}

      {/* Gamepad Live Diagnostics */}
      <section
        className={`rounded-xl border border-[var(--border-subtle)] bg-[var(--bg-surface)] ${
          compact ? 'p-3.5 sm:p-4' : 'p-5'
        }`}
      >
        <div className="flex flex-wrap items-center justify-between gap-3">
          <div className="flex items-center gap-2.5">
            <Gamepad2 className="h-5 w-5 text-[var(--accent)]" strokeWidth={1.75} />
            <h2 className="text-base font-bold text-[var(--text-primary)]">{t.gamepadHeading}</h2>
          </div>
          <span
            className={`inline-flex items-center gap-1.5 rounded-full border px-3 py-1 text-xs font-semibold ${
              gamepad.connected
                ? 'border-[var(--status-ok-border)] bg-[var(--status-ok-bg)] text-[var(--status-ok)]'
                : 'border-[var(--border-subtle)] bg-[var(--bg-elevated)] text-[var(--text-secondary)]'
            }`}
          >
            <span
              className={`h-2 w-2 rounded-full ${
                gamepad.connected ? 'bg-[var(--status-ok)]' : 'bg-[var(--text-muted)]'
              }`}
            />
            {gamepad.connected ? t.gamepadReady : t.gamepadNotConnected}
          </span>
        </div>

        <p className="mt-2.5 text-xs leading-relaxed text-[var(--text-secondary)]">
          {gamepad.connected ? (
            <>
              {t.gamepadDetectedPrefix}{' '}
              <bdi dir="ltr" className="font-semibold text-[var(--text-primary)]">
                {gamepad.name}
              </bdi>
              . {t.gamepadDetectedSuffix}
            </>
          ) : (
            t.gamepadConnectHint
          )}
        </p>

        {/* Mapping grid */}
        <div className="mt-4 grid grid-cols-2 sm:grid-cols-5 gap-2">
          {Object.entries(BUTTON_LABELS).map(([idxStr, label]) => {
            const idx = Number(idxStr);
            const active = gamepad.pressedButtons.includes(idx);
            return (
              <div
                key={idx}
                className={`rounded-lg border px-2.5 py-2 text-center text-xs font-display font-medium transition-colors ${
                  active
                    ? 'border-[var(--accent)] bg-[var(--accent)] text-white'
                    : 'border-[var(--border-subtle)] bg-[var(--bg-canvas)] text-[var(--text-secondary)]'
                }`}
              >
                <bdi dir="ltr">{label}</bdi>
              </div>
            );
          })}
        </div>

        {/* Wake-up tip note */}
        <div className="mt-3.5 flex items-start gap-2 rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-canvas)] px-3 py-2 text-[11.5px] leading-relaxed text-[var(--text-secondary)]">
          <Info className="mt-0.5 h-3.5 w-3.5 shrink-0 text-[var(--accent-gold)]" strokeWidth={1.75} />
          <span>{t.gamepadWakeTip}</span>
        </div>
      </section>

      {/* Display & language settings */}
      <section
        className={`rounded-xl border border-[var(--border-subtle)] bg-[var(--bg-surface)] space-y-4 ${
          compact ? 'p-3.5 sm:p-4' : 'p-5'
        }`}
      >
        <div className="flex items-center gap-2.5">
          <Monitor className="h-5 w-5 text-[var(--accent)]" strokeWidth={1.75} />
          <h2 className="text-base font-bold text-[var(--text-primary)]">{t.displayHeading}</h2>
        </div>

        {/* Language selector */}
        <div className="flex flex-wrap items-center justify-between gap-3 pt-1">
          <div className="flex items-start gap-2.5">
            <Languages className="mt-0.5 h-4 w-4 text-[var(--text-muted)]" strokeWidth={1.75} />
            <div>
              <div className="text-sm font-semibold text-[var(--text-primary)]">{t.langLabel}</div>
              <div className="text-xs text-[var(--text-muted)]">{t.langHint}</div>
            </div>
          </div>
          <div className="inline-flex rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-canvas)] p-1">
            <button
              type="button"
              onClick={() => onSetLang('ar')}
              className={`rounded-md px-3 py-1.5 text-xs font-semibold transition-colors ${
                lang === 'ar'
                  ? 'bg-[var(--bg-surface)] text-[var(--text-primary)] border border-[var(--border-subtle)]'
                  : 'text-[var(--text-muted)] hover:text-[var(--text-primary)]'
              }`}
            >
              العربية
            </button>
            <button
              type="button"
              onClick={() => onSetLang('en')}
              className={`rounded-md px-3 py-1.5 text-xs font-semibold transition-colors ${
                lang === 'en'
                  ? 'bg-[var(--bg-surface)] text-[var(--text-primary)] border border-[var(--border-subtle)]'
                  : 'text-[var(--text-muted)] hover:text-[var(--text-primary)]'
              }`}
            >
              English
            </button>
          </div>
        </div>

        <div className="border-t border-[var(--border-subtle)]" />

        {/* Theme selector */}
        <div className="flex flex-wrap items-center justify-between gap-3">
          <div>
            <div className="text-sm font-semibold text-[var(--text-primary)]">{t.themeLabel}</div>
            <div className="text-xs text-[var(--text-muted)]">{t.themeHint}</div>
          </div>
          <div className="inline-flex rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-canvas)] p-1">
            <button
              type="button"
              onClick={() => onSetTheme('dark')}
              className={`flex items-center gap-1.5 rounded-md px-3 py-1.5 text-xs font-semibold transition-colors ${
                theme === 'dark'
                  ? 'bg-[var(--bg-surface)] text-[var(--text-primary)] border border-[var(--border-subtle)]'
                  : 'text-[var(--text-muted)] hover:text-[var(--text-primary)]'
              }`}
            >
              <Moon className="h-3.5 w-3.5" strokeWidth={1.75} />
              {t.themeDark}
            </button>
            <button
              type="button"
              onClick={() => onSetTheme('light')}
              className={`flex items-center gap-1.5 rounded-md px-3 py-1.5 text-xs font-semibold transition-colors ${
                theme === 'light'
                  ? 'bg-[var(--bg-surface)] text-[var(--text-primary)] border border-[var(--border-subtle)]'
                  : 'text-[var(--text-muted)] hover:text-[var(--text-primary)]'
              }`}
            >
              <Sun className="h-3.5 w-3.5" strokeWidth={1.75} />
              {t.themeLight}
            </button>
          </div>
        </div>

        <div className="border-t border-[var(--border-subtle)]" />

        {/* CRT scanlines toggle */}
        <div className="flex items-center justify-between gap-3">
          <div className="flex items-start gap-2.5">
            <Tv className="mt-0.5 h-4 w-4 text-[var(--text-muted)]" strokeWidth={1.75} />
            <div>
              <div className="text-sm font-semibold text-[var(--text-primary)]">{t.crtLabel}</div>
              <div className="text-xs text-[var(--text-muted)]">{t.crtHint}</div>
            </div>
          </div>
          <button
            type="button"
            role="switch"
            aria-checked={scanlines}
            onClick={onToggleScanlines}
            className={`relative h-6 w-11 shrink-0 rounded-full border transition-colors ${
              scanlines
                ? 'border-[var(--accent)] bg-[var(--accent)]'
                : 'border-[var(--border-strong)] bg-[var(--bg-canvas)]'
            }`}
          >
            <span className={`block h-4 w-4 rounded-full bg-white transition-transform ${getKnobTransform(scanlines)}`} />
          </button>
        </div>

        <div className="border-t border-[var(--border-subtle)]" />

        {/* Retro TV frame toggle */}
        <div className="flex items-center justify-between gap-3">
          <div className="flex items-start gap-2.5">
            <Frame className="mt-0.5 h-4 w-4 text-[var(--text-muted)]" strokeWidth={1.75} />
            <div>
              <div className="text-sm font-semibold text-[var(--text-primary)]">{t.tvFrameLabel}</div>
              <div className="text-xs text-[var(--text-muted)]">{t.tvFrameHint}</div>
            </div>
          </div>
          <button
            type="button"
            role="switch"
            aria-checked={tvFrame}
            onClick={onToggleTvFrame}
            className={`relative h-6 w-11 shrink-0 rounded-full border transition-colors ${
              tvFrame
                ? 'border-[var(--accent)] bg-[var(--accent)]'
                : 'border-[var(--border-strong)] bg-[var(--bg-canvas)]'
            }`}
          >
            <span className={`block h-4 w-4 rounded-full bg-white transition-transform ${getKnobTransform(tvFrame)}`} />
          </button>
        </div>
      </section>
    </div>
  );
}
