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

const NO_CALLOUT_STYLE = {
  touchAction: 'none' as const,
  userSelect: 'none' as const,
  WebkitUserSelect: 'none' as const,
  WebkitTouchCallout: 'none' as const,
};

interface HandheldDPadProps extends HandheldInputHandlers {
  theme: HandheldShellTheme;
  landscape?: boolean;
  cssRotated?: boolean;
}

export function HandheldDPad({
  theme,
  landscape = false,
  cssRotated = false,
  onButtonChange,
}: HandheldDPadProps) {
  const crossRef = useRef<HTMLDivElement>(null);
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
    // Dispatch emulator inputs synchronously before triggering React visual state update.
    for (const dir of ['up', 'down', 'left', 'right'] as const) {
      if (prev[dir] !== next[dir]) {
        changed = true;
        callbackRef.current(DPAD_KEYS[dir], next[dir]);
      }
    }
    if (changed) {
      stateRef.current = next;
      setPressed(next);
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
    const el = crossRef.current;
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
    if (dist < radius * 0.11) {
      applyState({ up: false, down: false, left: false, right: false });
      return;
    }

    const threshold = radius * 0.30;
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
  const sizeClass = landscape ? 'w-[148px] h-[148px]' : 'w-[136px] h-[136px]';
  const barThick = landscape ? '50px' : '46px';
  const pivotSize = landscape ? '30px' : '28px';
  const barBorder = isCharcoal ? 'border border-[#3a3027]' : 'border border-[#151417]';
  const barBg = isCharcoal ? '#151210' : '#232226';
  const barShadow = isCharcoal
    ? '0 4px 0 #090706, inset 0 1px 0 rgba(255,248,234,0.12)'
    : '0 4px 0 #111013, inset 0 1px 0 rgba(255,255,255,0.16)';

  const arrowColor = (active: boolean) => {
    if (isCharcoal) {
      return active ? 'text-[#f5c762] scale-115' : 'text-[#e6a82e]/85';
    }
    return active ? 'text-[#f5ebd6] scale-115' : 'text-[#7a7882]';
  };

  const armGlow = (active: boolean) => {
    if (!active) return 'transparent';
    return isCharcoal ? 'rgba(230, 168, 46, 0.25)' : 'rgba(255, 255, 255, 0.16)';
  };

  return (
    <div
      role="group"
      aria-label="D-Pad"
      onPointerDown={handlePointerDown}
      onPointerMove={handlePointerMove}
      onPointerUp={handlePointerEnd}
      onPointerCancel={handlePointerEnd}
      onLostPointerCapture={handlePointerEnd}
      onContextMenu={(e) => e.preventDefault()}
      style={NO_CALLOUT_STYLE}
      className="p-4 -m-4 shrink-0 select-none cursor-pointer touch-none"
    >
      <div ref={crossRef} className={`relative ${sizeClass} pointer-events-none select-none`}>
        {/* Vertical bar */}
        <div
          className={`absolute left-1/2 top-0 h-full -translate-x-1/2 rounded-[8px] ${barBorder}`}
          style={{ width: barThick, backgroundColor: barBg, boxShadow: barShadow }}
        />
        {/* Horizontal bar */}
        <div
          className={`absolute top-1/2 left-0 w-full -translate-y-1/2 rounded-[8px] ${barBorder}`}
          style={{ height: barThick, backgroundColor: barBg, boxShadow: barShadow }}
        />
        {/* Bridge mask to hide internal border seam */}
        <div
          className="absolute left-1/2 top-1/2 -translate-x-1/2 -translate-y-1/2"
          style={{
            width: `calc(${barThick} - 2px)`,
            height: `calc(${barThick} - 2px)`,
            backgroundColor: barBg,
          }}
        />

        {/* Directional highlights */}
        <div
          className="absolute left-1/2 top-[2px] -translate-x-1/2 rounded-t-[7px] transition-colors duration-75"
          style={{ width: barThick, height: '33%', backgroundColor: armGlow(pressed.up) }}
        />
        <div
          className="absolute left-1/2 bottom-[2px] -translate-x-1/2 rounded-b-[7px] transition-colors duration-75"
          style={{ width: barThick, height: '33%', backgroundColor: armGlow(pressed.down) }}
        />
        <div
          className="absolute top-1/2 left-[2px] -translate-y-1/2 rounded-l-[7px] transition-colors duration-75"
          style={{ height: barThick, width: '33%', backgroundColor: armGlow(pressed.left) }}
        />
        <div
          className="absolute top-1/2 right-[2px] -translate-y-1/2 rounded-r-[7px] transition-colors duration-75"
          style={{ height: barThick, width: '33%', backgroundColor: armGlow(pressed.right) }}
        />

        {/* Center pivot dimple */}
        <div
          className="absolute left-1/2 top-1/2 -translate-x-1/2 -translate-y-1/2 rounded-full"
          style={{
            width: pivotSize,
            height: pivotSize,
            background: isCharcoal
              ? 'radial-gradient(circle at 35% 35%, #231d18 0%, #0d0a08 85%)'
              : 'radial-gradient(circle at 35% 35%, #2e2d33 0%, #141316 85%)',
            boxShadow: 'inset 0 2px 4px rgba(0,0,0,0.75)',
          }}
        />

        {/* Directional arrows */}
        <span
          aria-hidden="true"
          className={`absolute top-2.5 left-1/2 -translate-x-1/2 text-xs leading-none transition-transform duration-75 ${arrowColor(
            pressed.up
          )}`}
        >
          ▲
        </span>
        <span
          aria-hidden="true"
          className={`absolute bottom-2.5 left-1/2 -translate-x-1/2 text-xs leading-none transition-transform duration-75 ${arrowColor(
            pressed.down
          )}`}
        >
          ▼
        </span>
        <span
          aria-hidden="true"
          className={`absolute left-2.5 top-1/2 -translate-y-1/2 text-xs leading-none transition-transform duration-75 ${arrowColor(
            pressed.left
          )}`}
        >
          ◀
        </span>
        <span
          aria-hidden="true"
          className={`absolute right-2.5 top-1/2 -translate-y-1/2 text-xs leading-none transition-transform duration-75 ${arrowColor(
            pressed.right
          )}`}
        >
          ▶
        </span>
      </div>
    </div>
  );
}

interface TactileButtonProps extends HandheldInputHandlers {
  inputKey: number;
  label: string;
  subLabel?: string;
  className: string;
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
    // Dispatch emulator input synchronously before React visual update.
    callbackRef.current(inputKey, down);
    setPressed(down);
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
  landscape?: boolean;
}

export function HandheldShoulderButton({
  side,
  theme,
  landscape = false,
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
        landscape ? 'h-8 w-20 text-xs' : 'h-7 w-16 text-xs'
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
  landscape?: boolean;
}

export function HandheldActionCluster({
  system,
  theme,
  landscape = false,
  onButtonChange,
}: HandheldActionClusterProps) {
  const bRef = useRef<HTMLDivElement>(null);
  const aRef = useRef<HTMLDivElement>(null);
  const pointersRef = useRef<Map<number, { x: number; y: number }>>(new Map());
  const stateRef = useRef<{ b: boolean; a: boolean }>({ b: false, a: false });
  const [pressed, setPressed] = useState<{ b: boolean; a: boolean }>({ b: false, a: false });

  const callbackRef = useRef(onButtonChange);
  callbackRef.current = onButtonChange;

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

  const applyClusterState = (nextB: boolean, nextA: boolean) => {
    const prev = stateRef.current;
    let changed = false;
    // Dispatch emulator inputs synchronously before React visual state update.
    if (prev.b !== nextB) {
      changed = true;
      callbackRef.current(ACTION_KEYS.b, nextB);
    }
    if (prev.a !== nextA) {
      changed = true;
      callbackRef.current(ACTION_KEYS.a, nextA);
    }
    if (changed) {
      stateRef.current = { b: nextB, a: nextA };
      setPressed({ b: nextB, a: nextA });
    }
  };

  const evaluatePointers = () => {
    const pointers = pointersRef.current;
    if (pointers.size === 0) {
      applyClusterState(false, false);
      return;
    }

    const bRect = bRef.current?.getBoundingClientRect();
    const aRect = aRef.current?.getBoundingClientRect();
    if (!bRect || !aRect) return;

    const bCx = bRect.left + bRect.width / 2;
    const bCy = bRect.top + bRect.height / 2;
    const bRadius = (Math.max(bRect.width, bRect.height) / 2) * 1.38;

    const aCx = aRect.left + aRect.width / 2;
    const aCy = aRect.top + aRect.height / 2;
    const aRadius = (Math.max(aRect.width, aRect.height) / 2) * 1.38;

    let hitB = false;
    let hitA = false;

    for (const pt of pointers.values()) {
      if (Math.hypot(pt.x - bCx, pt.y - bCy) <= bRadius) hitB = true;
      if (Math.hypot(pt.x - aCx, pt.y - aCy) <= aRadius) hitA = true;
    }

    applyClusterState(hitB, hitA);
  };

  useEffect(() => {
    return () => {
      const prev = stateRef.current;
      if (prev.b) callbackRef.current(ACTION_KEYS.b, false);
      if (prev.a) callbackRef.current(ACTION_KEYS.a, false);
    };
  }, []);

  if (system === 'atari2600') {
    const fireSize = landscape ? 'w-[84px] h-[84px] text-sm' : 'w-[78px] h-[78px] text-sm';
    return (
      <div className="flex items-center justify-center p-2 -m-2">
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

  const handleClusterDown = (e: ReactPointerEvent<HTMLDivElement>) => {
    e.preventDefault();
    e.stopPropagation();
    pointersRef.current.set(e.pointerId, { x: e.clientX, y: e.clientY });
    try {
      e.currentTarget.setPointerCapture(e.pointerId);
    } catch {
      // Ignore synthetic capture failures
    }
    evaluatePointers();
  };

  const handleClusterMove = (e: ReactPointerEvent<HTMLDivElement>) => {
    if (!pointersRef.current.has(e.pointerId)) return;
    e.preventDefault();
    e.stopPropagation();
    pointersRef.current.set(e.pointerId, { x: e.clientX, y: e.clientY });
    evaluatePointers();
  };

  const handleClusterEnd = (e: ReactPointerEvent<HTMLDivElement>) => {
    if (!pointersRef.current.has(e.pointerId)) return;
    e.preventDefault();
    e.stopPropagation();
    pointersRef.current.delete(e.pointerId);
    evaluatePointers();
  };

  const btnSize = landscape ? 'w-[66px] h-[66px] text-lg' : 'w-[60px] h-[60px] text-base';

  return (
    <div
      role="group"
      aria-label="Action Buttons"
      onPointerDown={handleClusterDown}
      onPointerMove={handleClusterMove}
      onPointerUp={handleClusterEnd}
      onPointerCancel={handleClusterEnd}
      onLostPointerCapture={handleClusterEnd}
      onContextMenu={(e) => e.preventDefault()}
      style={NO_CALLOUT_STYLE}
      className={`p-4 -m-4 shrink-0 select-none cursor-pointer touch-none`}
    >
      <div
        className={`flex items-center ${landscape ? 'gap-3.5' : 'gap-3'} -rotate-[18deg] pointer-events-none select-none`}
      >
        <div className={landscape ? 'mt-7' : 'mt-6 flex flex-col items-center gap-1'}>
          <div className="flex flex-col items-center gap-1">
            <div
              ref={bRef}
              aria-label="Button B"
              className={`${btnSize} rounded-full font-extrabold text-[#fff8ea] flex items-center justify-center transition-transform duration-75 ${
                pressed.b ? 'translate-y-[2px] scale-[0.95]' : ''
              }`}
              style={{
                ...roundStyle,
                ...(pressed.b ? roundPressedStyle : undefined),
              }}
            >
              B
            </div>
            <span
              aria-hidden="true"
              className={`text-[10px] font-bold tracking-[0.12em] uppercase ${labelColor}`}
            >
              B
            </span>
          </div>
        </div>

        <div className={landscape ? '-mt-7' : '-mt-6 flex flex-col items-center gap-1'}>
          <div className="flex flex-col items-center gap-1">
            <div
              ref={aRef}
              aria-label="Button A"
              className={`${btnSize} rounded-full font-extrabold text-[#fff8ea] flex items-center justify-center transition-transform duration-75 ${
                pressed.a ? 'translate-y-[2px] scale-[0.95]' : ''
              }`}
              style={{
                ...roundStyle,
                ...(pressed.a ? roundPressedStyle : undefined),
              }}
            >
              A
            </div>
            <span
              aria-hidden="true"
              className={`text-[10px] font-bold tracking-[0.12em] uppercase ${labelColor}`}
            >
              A
            </span>
          </div>
        </div>
      </div>
    </div>
  );
}

interface HandheldMetaButtonsProps extends HandheldInputHandlers {
  theme: HandheldShellTheme;
  tilted?: boolean;
  landscape?: boolean;
}

export function HandheldMetaButtons({
  theme,
  tilted = false,
  landscape = false,
  onButtonChange,
}: HandheldMetaButtonsProps) {
  const isCharcoal = theme === 'charcoal';
  const labelColor = isCharcoal ? 'text-[#e6a82e]' : 'text-[#3b3760]';

  const pillClass = `${
    landscape ? 'w-14 h-4' : 'w-12 h-4'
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
    <div className={`flex items-center justify-center ${landscape ? 'gap-6' : 'gap-6'} select-none`}>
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
