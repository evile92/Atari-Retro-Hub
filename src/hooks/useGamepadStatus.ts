import { useEffect, useState } from 'react';

export interface GamepadStatus {
  connected: boolean;
  name: string | null;
  count: number;
  pressedButtons: number[];
}

function readGamepads(): GamepadStatus {
  if (typeof navigator === 'undefined' || typeof navigator.getGamepads !== 'function') {
    return { connected: false, name: null, count: 0, pressedButtons: [] };
  }
  const pads = Array.from(navigator.getGamepads()).filter(
    (pad): pad is Gamepad => pad !== null && pad.connected
  );
  if (pads.length === 0) {
    return { connected: false, name: null, count: 0, pressedButtons: [] };
  }
  const primary = pads[0];
  const pressedButtons: number[] = [];
  primary.buttons.forEach((btn, idx) => {
    if (btn.pressed) pressedButtons.push(idx);
  });
  return {
    connected: true,
    name: primary.id || 'Gamepad Controller',
    count: pads.length,
    pressedButtons,
  };
}

export function useGamepadStatus(pollButtons = false): GamepadStatus {
  const [status, setStatus] = useState<GamepadStatus>(() => readGamepads());

  useEffect(() => {
    const sync = () => setStatus(readGamepads());

    window.addEventListener('gamepadconnected', sync);
    window.addEventListener('gamepaddisconnected', sync);

    let rafId = 0;
    const poll = () => {
      const next = readGamepads();
      setStatus((prev) => {
        const sameButtons =
          prev.pressedButtons.length === next.pressedButtons.length &&
          prev.pressedButtons.every((val, i) => val === next.pressedButtons[i]);
        if (
          prev.connected === next.connected &&
          prev.count === next.count &&
          prev.name === next.name &&
          sameButtons
        ) {
          return prev;
        }
        return next;
      });
      rafId = window.requestAnimationFrame(poll);
    };

    if (pollButtons) {
      rafId = window.requestAnimationFrame(poll);
    }

    return () => {
      window.removeEventListener('gamepadconnected', sync);
      window.removeEventListener('gamepaddisconnected', sync);
      if (rafId) window.cancelAnimationFrame(rafId);
    };
  }, [pollButtons]);

  return status;
}
