import { useEffect, useRef, useState } from 'react';
import type { PointerEvent as ReactPointerEvent } from 'react';

export type HandheldShellTheme = 'classic' | 'charcoal';

export interface HandheldInputHandlers {
  onButtonChange: (key: number, pressed: boolean) => void;
}

type SystemType = 'nes' | 'atari2600' | 'gba';

interface DPadState {
  up: boolean;
  down: boolean;
  left: boolean;
  right: boolean;
}

const DPAD_KEYS = {
  up: 4,
  down: 5,
  left: 6,
  right: 7,
} as const;

const META_KEYS = {
  select: 2,
  start: 3,
} as const;

const ACTION_KEYS = {
  b: 0,
  a: 8,
  l: 10,
  r: 11,
} as const;

function vibrateTap() {
  try {
    navigator.vibrate?.(6);
  } catch {
    // Ignore unsupported vibration APIs
  }
}

const NO_CALLOUT_STYLE = {
  touchAction: 'none' as const,
  WebkitUserSelect: 'none' as const,
  WebkitTouchCallout: 'none' as const,
};

interface HandheldDPadProps extends HandheldInputHandlers {
  theme: HandheldShellTheme;
  compact?: boolean;
  cssRotated?: boolean;
}

export function HandheldDPad({
  theme,
  compact = false,
  cssRotated = false,
  onButtonChange,
}: HandheldDPadProps) {
  const padRef = useRef<HTMLDivElement>(null);
  const pointerIdRef = useRef<number | null>(null);
  const stateRef = useRef<DPadState>({ up: false, down: false, left: false, right: false });
  const [pressed, setPressed] = useState<DPadState>({
    up: false,
    down: false,
    left: false,
    right: false,
  });

  const callbackRef = useRef(onButtonChange);
  callbackRef.current = onButtonChange;

  const applyState = (next: DPadState) => {
    const prev = stateRef.current;
    let changed = false;
    let newlyPressed = false;
    for (const dir of ['up', 'down', 'left', 'right'] as const) {
      if (prev[dir] !== next[dir]) {
        changed = true;
        if (next[dir]) newlyPressed = true;
        callbackRef.current(DPAD_KEYS[dir], next[dir]);
      }
    }
    if (changed) {
      stateRef.current = next;
      setPressed(next);
      if (newlyPressed) vibrateTap();
    }
  };

  const releaseAll = () => {
    pointerIdRef.current = null;
    applyState({ up: false, down: false, left: false, right: false });
  };

  useEffect(() => {
    return () => {
      const prev = stateRef.current;
      for (const dir of ['up', 'down', 'left', 'right'] as const) {
        if (prev[dir]) {
          callbackRef.current(DPAD_KEYS[dir], false);
        }
      }
    };
  }, []);

  const updateFromPointer = (clientX: number, clientY: number) => {
    const el = padRef.current;
    if (!el) return;
    const rect = el.getBoundingClientRect();
    const cx = rect.left + rect.width / 2;
    const cy = rect.top + rect.height / 2;
    const radius = Math.max(1, Math.min(rect.width, rect.height) / 2);

    const rawDx = clientX - cx;
    const rawDy = clientY - cy;
    // When parent container is CSS-rotated 90deg clockwise, map viewport delta to local cross axes.
    const localDx = cssRotated ? rawDy : rawDx;
    const localDy = cssRotated ? -rawDx : rawDy;

    const dist = Math.hypot(localDx, localDy);
    if (dist < radius * 0.18) {
      applyState({ up: false, down: false, left: false, right: false });
      return;
    }

    const threshold = radius * 0.34;
    const next: DPadState = {
      left: localDx < -threshold,
      right: localDx > threshold,
      up: localDy < -threshold,
      down: localDy > threshold,
    };

    // Guarantee at least the dominant axis engages outside the deadzone.
    if (!next.left && !next.right && !next.up && !next.down) {
      if (Math.abs(localDx) >= Math.abs(localDy)) {
        next.left = localDx < 0;
        next.right = localDx > 0;
      } else {
        next.up = localDy < 0;
        next.down = localDy > 0;
      }
    }

    applyState(next);
  };

  const handlePointerDown = (e: ReactPointerEvent<HTMLDivElement>) => {
    if (pointerIdRef.current !== null) return;
    e.preventDefault();
    e.stopPropagation();
    pointerIdRef.current = e.pointerId;
    try {
      e.currentTarget.setPointerCapture(e.pointerId);
    } catch {
      // Ignore capture errors on synthetic events
    }
    updateFromPointer(e.clientX, e.clientY);
  };

  const handlePointerMove = (e: ReactPointerEvent<HTMLDivElement>) => {
    if (pointerIdRef.current !== e.pointerId) return;
    e.preventDefault();
    e.stopPropagation();
    updateFromPointer(e.clientX, e.clientY);
  };

  const handlePointerEnd = (e: ReactPointerEvent<HTMLDivElement>) => {
    if (pointerIdRef.current !== e.pointerId) return;
    e.preventDefault();
    e.stopPropagation();
    releaseAll();
  };

  const isCharcoal = theme === 'charcoal';
  const sizeClass = compact ? 'w-[104px] h-[104px]' : 'w-[128px] h-[128px]';
  const barThick = compact ? '34px' : '42px';
  const barBorder = isCharcoal ? 'border border-[#3a3027]' : 'border border-[#151417]';
  const barBg = isCharcoal ? '#151210' : '#232226';
  const barShadow = isCharcoal
    ? '0 4px 0 #090706, inset 0 1px 0 rgba(255,248,234,0.12)'
    : '0 4px 0 #111013, inset 0 1px 0 rgba(255,255,255,0.16)';

  const arrowColor = (active: boolean) => {
    if (isCharcoal) {
      return active ? 'text-[#f5c762] scale-110' : 'text-[#e6a82e]/80';
    }
    return active ? 'text-[#f5ebd6] scale-110' : 'text-[#7a7882]';
  };

  const armGlow = (active: boolean) => {
    if (!active) return 'transparent';
    return isCharcoal ? 'rgba(230, 168, 46, 0.22)' : 'rgba(255, 255, 255, 0.14)';
  };

  return (
    <div
      ref={padRef}
      role="group"
      aria-label="D-Pad"
      onPointerDown={handlePointerDown}
      onPointerMove={handlePointerMove}
      onPointerUp={handlePointerEnd}
      onPointerCancel={handlePointerEnd}
      onLostPointerCapture={handlePointerEnd}
      onContextMenu={(e) => e.preventDefault()}
      style={NO_CALLOUT_STYLE}
      className={`relative ${sizeClass} shrink-0 select-none cursor-pointer touch-none`}
    >
      {/* Vertical bar */}
      <div
        className={`absolute left-1/2 top-0 h-full -translate-x-1/2 rounded-[7px] ${barBorder}`}
        style={{ width: barThick, backgroundColor: barBg, boxShadow: barShadow }}
      />
      {/* Horizontal bar */}
      <div
        className={`absolute top-1/2 left-0 w-full -translate-y-1/2 rounded-[7px] ${barBorder}`}
        style={{ height: barThick, backgroundColor: barBg, boxShadow: barShadow }}
      />
      {/* Bridge mask to hide internal border seam */}
      <div
        className="pointer-events-none absolute left-1/2 top-1/2 -translate-x-1/2 -translate-y-1/2"
        style={{
          width: `calc(${barThick} - 2px)`,
          height: `calc(${barThick} - 2px)`,
          backgroundColor: barBg,
        }}
      />

      {/* Directional highlights */}
      <div
        className="pointer-events-none absolute left-1/2 top-[2px] -translate-x-1/2 rounded-t-[6px] transition-colors duration-75"
        style={{ width: barThick, height: '33%', backgroundColor: armGlow(pressed.up) }}
      />
      <div
        className="pointer-events-none absolute left-1/2 bottom-[2px] -translate-x-1/2 rounded-b-[6px] transition-colors duration-75"
        style={{ width: barThick, height: '33%', backgroundColor: armGlow(pressed.down) }}
      />
      <div
        className="pointer-events-none absolute top-1/2 left-[2px] -translate-y-1/2 rounded-l-[6px] transition-colors duration-75"
        style={{ height: barThick, width: '33%', backgroundColor: armGlow(pressed.left) }}
      />
      <div
        className="pointer-events-none absolute top-1/2 right-[2px] -translate-y-1/2 rounded-r-[6px] transition-colors duration-75"
        style={{ height: barThick, width: '33%', backgroundColor: armGlow(pressed.right) }}
      />

      {/* Center pivot dimple */}
      <div
        className="pointer-events-none absolute left-1/2 top-1/2 -translate-x-1/2 -translate-y-1/2 rounded-full"
        style={{
          width: compact ? '22px' : '26px',
          height: compact ? '22px' : '26px',
          background: isCharcoal
            ? 'radial-gradient(circle at 35% 35%, #231d18 0%, #0d0a08 85%)'
            : 'radial-gradient(circle at 35% 35%, #2e2d33 0%, #141316 85%)',
          boxShadow: 'inset 0 2px 4px rgba(0,0,0,0.75)',
        }}
      />

      {/* Directional arrows */}
      <span
        aria-hidden="true"
        className={`pointer-events-none absolute top-2 left-1/2 -translate-x-1/2 text-[11px] leading-none transition-transform duration-75 ${arrowColor(
          pressed.up
        )}`}
      >
        ▲
      </span>
      <span
        aria-hidden="true"
        className={`pointer-events-none absolute bottom-2 left-1/2 -translate-x-1/2 text-[11px] leading-none transition-transform duration-75 ${arrowColor(
          pressed.down
        )}`}
      >
        ▼
      </span>
      <span
        aria-hidden="true"
        className={`pointer-events-none absolute left-2 top-1/2 -translate-y-1/2 text-[11px] leading-none transition-transform duration-75 ${arrowColor(
          pressed.left
        )}`}
      >
        ◀
      </span>
      <span
        aria-hidden="true"
        className={`pointer-events-none absolute right-2 top-1/2 -translate-y-1/2 text-[11px] leading-none transition-transform duration-75 ${arrowColor(
          pressed.right
        )}`}
      >
        ▶
      </span>
    </div>
  );
}

interface TactileButtonProps extends HandheldInputHandlers {
  inputKey: number;
  label: string;
  subLabel?: string;
  className: string;
  pressedClassName?: string;
  style?: React.CSSProperties;
  pressedStyle?: React.CSSProperties;
  labelClassName?: string;
  ariaLabel: string;
}

function TactileButton({
  inputKey,
  label,
  subLabel,
  className,
  style,
  pressedStyle,
  labelClassName,
  ariaLabel,
  onButtonChange,
}: TactileButtonProps) {
  const activePointerRef = useRef<number | null>(null);
  const pressedRef = useRef(false);
  const [pressed, setPressed] = useState(false);

  const callbackRef = useRef(onButtonChange);
  callbackRef.current = onButtonChange;

  const setDown = (down: boolean) => {
    if (pressedRef.current === down) return;
    pressedRef.current = down;
    setPressed(down);
    callbackRef.current(inputKey, down);
    if (down) vibrateTap();
  };

  useEffect(() => {
    return () => {
      if (pressedRef.current) {
        callbackRef.current(inputKey, false);
      }
    };
  }, [inputKey]);

  const handleDown = (e: ReactPointerEvent<HTMLButtonElement>) => {
    if (activePointerRef.current !== null) return;
    e.preventDefault();
    e.stopPropagation();
    activePointerRef.current = e.pointerId;
    try {
      e.currentTarget.setPointerCapture(e.pointerId);
    } catch {
      // Ignore synthetic capture failures
    }
    setDown(true);
  };

  const handleEnd = (e: ReactPointerEvent<HTMLButtonElement>) => {
    if (activePointerRef.current !== e.pointerId) return;
    e.preventDefault();
    e.stopPropagation();
    activePointerRef.current = null;
    setDown(false);
  };

  return (
    <div className="flex flex-col items-center gap-1 select-none">
      <button
        type="button"
        aria-label={ariaLabel}
        aria-pressed={pressed}
        onPointerDown={handleDown}
        onPointerUp={handleEnd}
        onPointerCancel={handleEnd}
        onLostPointerCapture={handleEnd}
        onContextMenu={(e) => e.preventDefault()}
        className={`select-none touch-none cursor-pointer transition-transform duration-75 ${className} ${
          pressed ? 'translate-y-[2px] scale-[0.96]' : ''
        }`}
        style={{
          ...NO_CALLOUT_STYLE,
          ...style,
          ...(pressed ? pressedStyle : undefined),
        }}
      >
        {label}
      </button>
      {subLabel && (
        <span
          aria-hidden="true"
          className={`text-[10px] font-bold tracking-[0.12em] uppercase ${labelClassName || ''}`}
        >
          {subLabel}
        </span>
      )}
    </div>
  );
}

interface HandheldShoulderButtonProps extends HandheldInputHandlers {
  side: 'L' | 'R';
  theme: HandheldShellTheme;
  compact?: boolean;
}

export function HandheldShoulderButton({
  side,
  theme,
  compact = false,
  onButtonChange,
}: HandheldShoulderButtonProps) {
  const isCharcoal = theme === 'charcoal';
  const inputKey = side === 'L' ? ACTION_KEYS.l : ACTION_KEYS.r;

  return (
    <TactileButton
      inputKey={inputKey}
      label={side}
      ariaLabel={`Shoulder ${side}`}
      onButtonChange={onButtonChange}
      className={`${
        compact ? 'h-6 w-14 text-[11px]' : 'h-7 w-16 text-xs'
      } rounded-full font-bold tracking-wider flex items-center justify-center ${
        isCharcoal
          ? 'border border-[#3a3027] text-[#e6a82e]'
          : 'border border-[#777166] text-[#f5ebd6]'
      }`}
      style={{
        background: isCharcoal
          ? 'linear-gradient(180deg, #2d2620 0%, #1c1713 100%)'
          : 'linear-gradient(180deg, #625f66 0%, #444248 100%)',
        boxShadow: isCharcoal
          ? '0 3px 0 #0d0a08, inset 0 1px 0 rgba(255,248,234,0.14)'
          : '0 3px 0 #262529, inset 0 1px 0 rgba(255,255,255,0.2)',
      }}
      pressedStyle={{
        boxShadow: isCharcoal ? '0 1px 0 #0d0a08' : '0 1px 0 #262529',
      }}
    />
  );
}

interface HandheldActionClusterProps extends HandheldInputHandlers {
  system: SystemType;
  theme: HandheldShellTheme;
  compact?: boolean;
}

export function HandheldActionCluster({
  system,
  theme,
  compact = false,
  onButtonChange,
}: HandheldActionClusterProps) {
  const isCharcoal = theme === 'charcoal';
  const labelColor = isCharcoal ? 'text-[#e6a82e]' : 'text-[#3b3760]';

  const roundStyle = isCharcoal
    ? {
        background: 'radial-gradient(circle at 35% 30%, #f25e3b 0%, #e54b27 55%, #b83416 100%)',
        boxShadow: '0 4px 0 #8f260e, inset 0 2px 2px rgba(255,248,234,0.3)',
      }
    : {
        background: 'radial-gradient(circle at 35% 30%, #c72d58 0%, #8e1738 72%, #680f27 100%)',
        boxShadow: '0 4px 0 #4a0a1c, inset 0 2px 2px rgba(255,255,255,0.32)',
      };

  const roundPressedStyle = isCharcoal
    ? { boxShadow: '0 1px 0 #8f260e, inset 0 2px 4px rgba(0,0,0,0.28)' }
    : { boxShadow: '0 1px 0 #4a0a1c, inset 0 2px 4px rgba(0,0,0,0.32)' };

  if (system === 'atari2600') {
    const fireSize = compact ? 'w-[62px] h-[62px] text-xs' : 'w-[74px] h-[74px] text-sm';
    return (
      <div className="flex items-center justify-center">
        <TactileButton
          inputKey={ACTION_KEYS.b}
          label="FIRE"
          subLabel="ACTION"
          ariaLabel="Fire Button"
          onButtonChange={onButtonChange}
          className={`${fireSize} rounded-full font-extrabold tracking-wider text-[#fff8ea] flex items-center justify-center`}
          style={roundStyle}
          pressedStyle={roundPressedStyle}
          labelClassName={labelColor}
        />
      </div>
    );
  }

  const btnSize = compact ? 'w-[48px] h-[48px] text-sm' : 'w-[56px] h-[56px] text-base';

  return (
    <div
      className={`flex items-center ${compact ? 'gap-2.5' : 'gap-3.5'} -rotate-[18deg] select-none`}
    >
      <div className={compact ? 'mt-5' : 'mt-7'}>
        <TactileButton
          inputKey={ACTION_KEYS.b}
          label="B"
          subLabel="B"
          ariaLabel="Button B"
          onButtonChange={onButtonChange}
          className={`${btnSize} rounded-full font-extrabold text-[#fff8ea] flex items-center justify-center`}
          style={roundStyle}
          pressedStyle={roundPressedStyle}
          labelClassName={labelColor}
        />
      </div>
      <div className={compact ? '-mt-5' : '-mt-7'}>
        <TactileButton
          inputKey={ACTION_KEYS.a}
          label="A"
          subLabel="A"
          ariaLabel="Button A"
          onButtonChange={onButtonChange}
          className={`${btnSize} rounded-full font-extrabold text-[#fff8ea] flex items-center justify-center`}
          style={roundStyle}
          pressedStyle={roundPressedStyle}
          labelClassName={labelColor}
        />
      </div>
    </div>
  );
}

interface HandheldMetaButtonsProps extends HandheldInputHandlers {
  theme: HandheldShellTheme;
  tilted?: boolean;
  compact?: boolean;
}

export function HandheldMetaButtons({
  theme,
  tilted = false,
  compact = false,
  onButtonChange,
}: HandheldMetaButtonsProps) {
  const isCharcoal = theme === 'charcoal';
  const labelColor = isCharcoal ? 'text-[#e6a82e]' : 'text-[#3b3760]';

  const pillClass = `${
    compact ? 'w-11 h-3.5' : 'w-12 h-4'
  } rounded-full flex items-center justify-center ${
    isCharcoal ? 'border border-[#3a3027]' : ''
  }`;

  const pillStyle = isCharcoal
    ? {
        background: 'linear-gradient(180deg, #2c251f 0%, #1d1814 100%)',
        boxShadow: '0 2px 0 #0d0a08, inset 0 1px 0 rgba(255,248,234,0.14)',
      }
    : {
        background: 'linear-gradient(180deg, #625f66 0%, #444248 100%)',
        boxShadow: '0 2px 0 #262529, inset 0 1px 0 rgba(255,255,255,0.22)',
      };

  const pillPressedStyle = isCharcoal
    ? { boxShadow: '0 1px 0 #0d0a08' }
    : { boxShadow: '0 1px 0 #262529' };

  return (
    <div className={`flex items-center justify-center ${compact ? 'gap-4' : 'gap-6'} select-none`}>
      <div className={tilted ? '-rotate-[16deg]' : ''}>
        <TactileButton
          inputKey={META_KEYS.select}
          label=""
          subLabel="SELECT"
          ariaLabel="Select"
          onButtonChange={onButtonChange}
          className={pillClass}
          style={pillStyle}
          pressedStyle={pillPressedStyle}
          labelClassName={labelColor}
        />
      </div>
      <div className={tilted ? '-rotate-[16deg]' : ''}>
        <TactileButton
          inputKey={META_KEYS.start}
          label=""
          subLabel="START"
          ariaLabel="Start"
          onButtonChange={onButtonChange}
          className={pillClass}
          style={pillStyle}
          pressedStyle={pillPressedStyle}
          labelClassName={labelColor}
        />
      </div>
    </div>
  );
}
